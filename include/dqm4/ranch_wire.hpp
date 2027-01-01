#pragma once
#include "local.hpp"
#include <cstring>
#include <set>
#include <span>

namespace dqm4::v1::ranch {
constexpr uint32_t magic = 0x3152444D; // 'MDR1'
constexpr size_t maxUnits = 1024;
constexpr size_t maxSkills = 384;

struct SaveIdentity {
    uint64_t saveHash = 0;
    uint32_t playSeconds = 0;
    uint32_t valid = 0;
    char slotName[48]{};
    char protagonist[48]{};
    char steamUser[32]{};
};

struct Unit {
    uint32_t uid = 0;
    uint32_t rawSpecies = 0;
    uint8_t party = 0;      // 1=main, 2=bench, 3=paddock
    uint8_t size = 0;       // 0=unknown, 1=S, 2=L
    int16_t level = -1;     // -1=unknown, 1..100
    int16_t plus = -1;      // -1=unknown, 0..100
    uint16_t unspentSp = 0;
    int16_t skillId[3]{-1,-1,-1};
    int16_t skillSp[3]{-1,-1,-1};
    char nickname[48]{};
};

struct Frame {
    uint32_t tag = 0, bytes = 0, origin = 0, count = 0;
    uint64_t session = 0, sequence = 0, time = 0;
    // Formerly reserved. Four bits per member in frame order, separately for
    // main (low half) and bench (high half). Bit n means slot n. A repeated
    // UID can span multiple slots. Zero keeps old providers compatible.
    uint32_t skillCount = 0, positions = 0;
    SaveIdentity save{};
    char skillNames[maxSkills][48]{};
    Unit units[maxUnits]{};
};

struct PartyPositions {
    unsigned next[2]{};
    unsigned shift(unsigned party) {
        if(party<1 || party>2 || next[party-1]>=4)return 32;
        return 16*(party-1)+4*next[party-1]++;
    }
    unsigned read(const Frame& f,unsigned party) {
        const unsigned offset=shift(party);
        return offset<32?(f.positions>>offset)&15u:0;
    }
    void assign(Frame& f,Unit& u,const uint64_t (&mainIds)[4],const uint64_t (&benchIds)[4]) {
        unsigned main=0,bench=0;
        for(unsigned i=0;i<4;++i){
            if(mainIds[i]==u.uid)main|=1u<<i;
            if(benchIds[i]==u.uid)bench|=1u<<i;
        }
        u.party=main?1:bench?2:3;
        const unsigned offset=shift(u.party);
        if(offset<32 && !(main && bench))f.positions|=(main|bench)<<offset;
    }
};

#ifdef DQM4_ISOLATED_TEST
constexpr auto channel = L"Local\\DQM4.tests.ranch.1";
constexpr auto gate = L"Local\\DQM4.tests.ranch.lock";
#else
constexpr auto channel = L"Local\\DQM4.Companion.ranch.1";
constexpr auto gate = L"Local\\DQM4.Companion.ranch.lock";
#endif

inline uint64_t fnv1a64(std::string_view text, uint64_t seed = 14695981039346656037ULL) {
    uint64_t h = seed;
    for(unsigned char c : text){
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}

inline bool terminated(const char* buf, size_t n) {
    return std::memchr(buf, '\0', n) != nullptr;
}

inline bool identified(const SaveIdentity& save) {
    return save.valid == 1 && save.saveHash && save.slotName[0] && save.protagonist[0]
        && terminated(save.slotName, sizeof(save.slotName))
        && terminated(save.protagonist, sizeof(save.protagonist))
        && terminated(save.steamUser, sizeof(save.steamUser));
}

inline bool valid(const Frame& f, const Snapshot& s, uint64_t now) {
    if(!s.session || !s.sequence || f.tag != magic || f.bytes != sizeof(Frame)
       || f.count > maxUnits || f.skillCount > maxSkills || f.origin != uint32_t(s.origin)
       || f.session != s.session || now < f.time || now - f.time >= 5000) return false;
    if(!identified(f.save)) return false;
    for(uint32_t i = 0; i < f.skillCount; ++i)
        if(!terminated(f.skillNames[i], sizeof(f.skillNames[i]))) return false;
    std::set<uint32_t> uids;
    PartyPositions positions;
    unsigned occupied[2]{};
    for(uint32_t i = 0; i < f.count; ++i) {
        const auto& u = f.units[i];
        if(!u.uid || !uids.insert(u.uid).second || !u.rawSpecies || u.rawSpecies >= 10000) return false;
        if(u.party < 1 || u.party > 3 || u.size > 2) return false;
        if(auto mask=positions.read(f,u.party)){
            if(occupied[u.party-1]&mask)return false;
            occupied[u.party-1]|=mask;
        }
        if(u.level < -1 || u.level == 0 || u.level > 100 || u.plus < -1 || u.plus > 100) return false;
        if(!terminated(u.nickname, sizeof(u.nickname))) return false;
        for(int k = 0; k < 3; ++k) {
            if(u.skillId[k] < -1 || u.skillId[k] >= int(maxSkills)) return false;
            if(u.skillId[k] >= 0 && (u.skillSp[k] < -1 || u.skillSp[k] > 200)) return false;
        }
    }
    return true;
}

class Source {
    wire::Handle lock{CreateMutexW(nullptr, FALSE, gate)}, file{nullptr};
    void* dst = nullptr;
public:
    Source() {
        if(!lock.h) return;
        wire::Guard hold(lock.h);
        if(hold.result != WAIT_OBJECT_0 && hold.result != WAIT_ABANDONED) return;
        file.h = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Frame), channel);
        if(!file.h || GetLastError() == ERROR_ALREADY_EXISTS) return;
        dst = MapViewOfFile(file.h, FILE_MAP_WRITE, 0, 0, sizeof(Frame));
    }
    ~Source() { if(dst) UnmapViewOfFile(dst); }
    void invalidate() {
        if(!dst) return;
        wire::Guard hold(lock.h, 0);
        if(hold.result == WAIT_OBJECT_0 || hold.result == WAIT_ABANDONED)
            std::memset(dst, 0, sizeof(Frame));
    }
    bool send(const Snapshot& s, Frame& f) {
        if(!dst) return false;
        f.tag = magic;
        f.bytes = sizeof(Frame);
        f.origin = uint32_t(s.origin);
        f.session = s.session;
        f.sequence = s.sequence;
        f.time = GetTickCount64();
        if(!valid(f, s, f.time)) {
            invalidate(); // Do not let readers reuse the preceding save for another five seconds.
            return false;
        }
        wire::Guard hold(lock.h, 0);
        if(hold.result != WAIT_OBJECT_0 && hold.result != WAIT_ABANDONED) return false;
        std::memcpy(dst, &f, sizeof(Frame));
        return true;
    }
};

class Reader {
    uint64_t retry = 0;
public:
    bool read(const Snapshot& s, Frame& f) {
        if(GetTickCount64() < retry) return false;
        wire::Handle lock(OpenMutexW(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, gate));
        if(!lock.h) { retry = GetTickCount64() + 1000; return false; }
        wire::Guard hold(lock.h, 0);
        if(hold.result != WAIT_OBJECT_0) return false;
        wire::Handle file(OpenFileMappingW(FILE_MAP_READ, FALSE, channel));
        if(!file.h) return false;
        auto src = MapViewOfFile(file.h, FILE_MAP_READ, 0, 0, sizeof(Frame));
        if(!src) return false;
        std::memcpy(&f, src, sizeof(Frame));
        UnmapViewOfFile(src);
        return valid(f, s, GetTickCount64());
    }
};
}
