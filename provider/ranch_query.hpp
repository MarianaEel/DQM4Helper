#pragma once
#include "../include/dqm4/ranch_wire.hpp"
#include <algorithm>
#include <cstring>
#include <string_view>

// Read-only game-thread snapshot of live save identity and AllMonsters individuals.
// Build-gated to Steam build 26482399 (TimeDateStamp 0x6aec8094, SizeOfImage 0x25b6b000).
// Never writes to game memory or save files.
namespace companion::ranch_query {
using Bytes = const unsigned char*;
using namespace dqm4::v1::ranch;

inline Bytes supported() {
    auto image = reinterpret_cast<Bytes>(GetModuleHandleW(nullptr));
    if(!image || GetModuleHandleW(L"DragonQuestMonsters4-Win64-Shipping.exe") != HMODULE(image)) return nullptr;
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    auto pe = reinterpret_cast<const IMAGE_NT_HEADERS64*>(image + dos->e_lfanew);
    if(pe->Signature != IMAGE_NT_SIGNATURE || pe->FileHeader.TimeDateStamp != 0x6aec8094 ||
       pe->OptionalHeader.SizeOfImage != 0x25b6b000) return nullptr;
    if(std::memcmp(image + 0x5bac920, "\x48\x8b\x05\x21\xdd\x44\x05\xc3", 8) ||
       std::memcmp(image + 0x5671d00, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\x01", 13)) return nullptr;
    return image;
}

inline bool validPtr(Bytes p) {
    auto v = reinterpret_cast<uintptr_t>(p);
    return v >= 0x10000ULL && v < 0x7FFFFFFFFFFFULL;
}

inline void copyUtf16ToUtf8(const wchar_t* src, int wlen, char* dst, size_t dstCap) {
    if(!dst || !dstCap) return;
    dst[0] = '\0';
    if(!src || wlen <= 0) return;
    int need = WideCharToMultiByte(CP_UTF8, 0, src, wlen, dst, int(dstCap) - 1, nullptr, nullptr);
    if(need > 0 && size_t(need) < dstCap) dst[need] = '\0';
    else dst[0] = '\0';
}

inline bool readFStringUtf8(Bytes addr, char* dst, size_t dstCap) {
    if(!validPtr(addr)) return false;
    auto data = *reinterpret_cast<const wchar_t* const*>(addr);
    int32_t num = *reinterpret_cast<const int32_t*>(addr + 8);
    int32_t cap = *reinterpret_cast<const int32_t*>(addr + 12);
    if(!validPtr(reinterpret_cast<Bytes>(data)) || num <= 1 || num > 256 || num > cap || cap > 512) return false;
    copyUtf16ToUtf8(data, num - 1, dst, dstCap);
    return dst[0] != '\0';
}

inline bool readStdStringUtf8(Bytes addr, char* dst, size_t dstCap) {
    if(!validPtr(addr) || !dst || !dstCap) return false;
    dst[0] = '\0';
    uint64_t len = *reinterpret_cast<const uint64_t*>(addr + 16);
    uint64_t cap = *reinterpret_cast<const uint64_t*>(addr + 24);
    if(len == 0 || len > 128 || cap < 15 || len > cap || cap > 512) return false;
    const char* src = cap <= 15 ? reinterpret_cast<const char*>(addr)
                                : *reinterpret_cast<const char* const*>(addr);
    if(!validPtr(reinterpret_cast<Bytes>(src))) return false;
    size_t copyLen = (std::min)(size_t(len), dstCap - 1);
    std::memcpy(dst, src, copyLen);
    dst[copyLen] = '\0';
    return true;
}

inline void extractSteamUser(const char* path, char* dst, size_t dstCap) {
    dst[0] = '\0';
    std::string_view sv(path);
    size_t pos = sv.find("Steam/");
    if(pos == std::string_view::npos) pos = sv.find("Steam\\");
    if(pos == std::string_view::npos) return;
    pos += 6;
    size_t end = pos;
    while(end < sv.size() && sv[end] >= '0' && sv[end] <= '9') ++end;
    size_t len = end - pos;
    if(len >= 10 && len < dstCap) {
        std::memcpy(dst, path + pos, len);
        dst[len] = '\0';
    }
}

inline uint32_t readSkillTableRaw(Bytes image, char outNames[maxSkills][48]) {
    uint32_t count = 0;
    __try {
        auto tbl = *reinterpret_cast<Bytes const*>(image + 0xABE25E0);
        if(!validPtr(tbl)) return 0;
        for(uint32_t idx = 0; idx < maxSkills; ++idx) {
            outNames[idx][0] = '\0';
            Bytes entry = tbl + 0x08 + size_t(idx) * 0x28;
            Bytes langArr = *reinterpret_cast<Bytes const*>(entry + 0x08);
            int32_t langNum = *reinterpret_cast<const int32_t*>(entry + 0x10);
            if(!validPtr(langArr) || langNum <= 7 || langNum > 32) break;
            char buf[48]{};
            if(readFStringUtf8(langArr + size_t(7) * 0xC0 + 0x38, buf, sizeof(buf))) {
                if(std::strcmp(buf, "None") != 0) std::memcpy(outNames[idx], buf, sizeof(buf));
            }
            count = idx + 1;
        }
    } __except(GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return count;
    }
    return count;
}

inline bool captureRaw(Bytes image, Frame& out, bool& fault) {
    using ExpToLevelFn = int32_t(__fastcall*)(const void*, uint32_t);
    auto expToLevel = reinterpret_cast<ExpToLevelFn>(image + 0x5671d00);
    __try {
        auto manager = *reinterpret_cast<Bytes const*>(image + 0xaffa648);
        if(!validPtr(manager)) return false;
        auto current = *reinterpret_cast<Bytes const*>(manager + 0x5c8);
        if(!validPtr(current)) return false;

        // 1. Save Identity
        out.save = {};
        auto sm = *reinterpret_cast<Bytes const*>(manager + 0x640);
        if(validPtr(sm)) readFStringUtf8(sm + 0x10, out.save.slotName, sizeof(out.save.slotName));
        auto bonus = *reinterpret_cast<Bytes const*>(manager + 0x650);
        if(validPtr(bonus)) {
            char bonusPath[256]{};
            if(readFStringUtf8(bonus + 0x08, bonusPath, sizeof(bonusPath)))
                extractSteamUser(bonusPath, out.save.steamUser, sizeof(out.save.steamUser));
        }
        readStdStringUtf8(current + 0x6E0, out.save.protagonist, sizeof(out.save.protagonist));
        double secs = *reinterpret_cast<const double*>(current + 0x6D8);
        if(secs >= 0.0 && secs < 1e9) out.save.playSeconds = uint32_t(secs);
        if(out.save.slotName[0] && out.save.protagonist[0]) {
            uint64_t h = fnv1a64(out.save.steamUser);
            h = fnv1a64("|", h);
            h = fnv1a64(out.save.slotName, h);
            h = fnv1a64("|", h);
            h = fnv1a64(out.save.protagonist, h);
            out.save.saveHash = h ? h : 1ULL;
            out.save.valid = 1;
        }

        // 2. Party & Reserve UIDs
        uint64_t mainIds[4]{}, benchIds[4]{};
        for(int i = 0; i < 4; ++i) {
            mainIds[i] = *reinterpret_cast<const uint64_t*>(current + 0x10 + i * 8);
            benchIds[i] = *reinterpret_cast<const uint64_t*>(current + 0x30 + i * 8);
        }

        // 3. Walk AllMonsters std::_Tree iteratively
        auto head = *reinterpret_cast<Bytes const*>(current + 0x00);
        uint64_t treeSize = *reinterpret_cast<const uint64_t*>(current + 0x08);
        if(!validPtr(head) || treeSize > maxUnits) return false;
        auto node = *reinterpret_cast<Bytes const*>(head + 0x08);
        out.count = 0;
        if(validPtr(node) && !*reinterpret_cast<const uint8_t*>(node + 0x19)) {
            // Find leftmost node
            int guard = 0;
            while(++guard < 2048) {
                auto left = *reinterpret_cast<Bytes const*>(node + 0x00);
                if(!validPtr(left) || *reinterpret_cast<const uint8_t*>(left + 0x19)) break;
                node = left;
            }
            int steps = 0;
            while(validPtr(node) && !*reinterpret_cast<const uint8_t*>(node + 0x19) &&
                  out.count < maxUnits && ++steps <= 2048) {
                uint64_t key = *reinterpret_cast<const uint64_t*>(node + 0x20);
                auto obj = *reinterpret_cast<Bytes const*>(node + 0x28);
                if(key > 0 && key <= 0xFFFFFFFFULL && validPtr(obj) &&
                   *reinterpret_cast<const uint64_t*>(obj + 0x70) == key) {
                    uint32_t kind = (*reinterpret_cast<const uint32_t*>(obj + 0x50)) ^
                                    (*reinterpret_cast<const uint32_t*>(obj + 0x54));
                    if(kind > 0 && kind < 619) {
                        Unit& u = out.units[out.count++];
                        u = {};
                        u.uid = uint32_t(key);
                        u.rawSpecies = kind;
                        u.party = 3;
                        for(int i = 0; i < 4; ++i) {
                            if(mainIds[i] == key) { u.party = 1; break; }
                            if(benchIds[i] == key) { u.party = 2; break; }
                        }
                        uint32_t rawSize = (*reinterpret_cast<const uint32_t*>(obj + 0x58)) ^
                                           (*reinterpret_cast<const uint32_t*>(obj + 0x5C));
                        u.size = rawSize == 0 ? 1 : rawSize == 1 ? 2 : 0;
                        uint32_t exp = (*reinterpret_cast<const uint32_t*>(obj + 0x38)) ^
                                       (*reinterpret_cast<const uint32_t*>(obj + 0x3C));
                        uint32_t plus = (*reinterpret_cast<const uint32_t*>(obj + 0xC0)) ^
                                        (*reinterpret_cast<const uint32_t*>(obj + 0xC4));
                        u.plus = plus <= 100 ? int16_t(plus) : -1;
                        int32_t lv = expToLevel(obj, exp);
                        if(lv < 1 || lv > 100) lv = *reinterpret_cast<const int32_t*>(obj + 0x64);
                        u.level = (lv >= 1 && lv <= 100) ? int16_t(lv) : -1;
                        uint32_t usp = *reinterpret_cast<const uint32_t*>(obj + 0xBC);
                        u.unspentSp = uint16_t((std::min)(usp, 9999u));
                        readStdStringUtf8(obj + 0x78, u.nickname, sizeof(u.nickname));
                        for(int s = 0; s < 3; ++s) {
                            int32_t sid = *reinterpret_cast<const int32_t*>(obj + 0x98 + s * 12);
                            int32_t ssp = *reinterpret_cast<const int32_t*>(obj + 0x9C + s * 12);
                            int32_t flg = *reinterpret_cast<const int32_t*>(obj + 0xA0 + s * 12);
                            if(flg != 0 && sid >= 0 && sid < int(maxSkills)) {
                                u.skillId[s] = int16_t(sid);
                                u.skillSp[s] = (ssp >= 0 && ssp <= 200) ? int16_t(ssp) : -1;
                            }
                        }
                    }
                }
                // In-order successor
                auto right = *reinterpret_cast<Bytes const*>(node + 0x10);
                if(validPtr(right) && !*reinterpret_cast<const uint8_t*>(right + 0x19)) {
                    node = right;
                    int lg = 0;
                    while(++lg < 2048) {
                        auto left = *reinterpret_cast<Bytes const*>(node + 0x00);
                        if(!validPtr(left) || *reinterpret_cast<const uint8_t*>(left + 0x19)) break;
                        node = left;
                    }
                } else {
                    auto parent = *reinterpret_cast<Bytes const*>(node + 0x08);
                    int pg = 0;
                    while(validPtr(parent) && !*reinterpret_cast<const uint8_t*>(parent + 0x19) &&
                          *reinterpret_cast<Bytes const*>(parent + 0x10) == node && ++pg < 2048) {
                        node = parent;
                        parent = *reinterpret_cast<Bytes const*>(parent + 0x08);
                    }
                    node = parent;
                }
            }
        }
        return true;
    } __except(GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        fault = true;
        return false;
    }
}

inline void publish(const dqm4::v1::Snapshot& stamp) {
    static const Bytes image = supported();
    static bool fault = false;
    static uint64_t lastTick = 0;
    static uint64_t lastSession = 0;
    if(!image || fault) return;
    const uint64_t now = GetTickCount64();
    if(stamp.session == lastSession && now - lastTick < 500) return;
    lastTick = now;
    lastSession = stamp.session;
    static Frame* frame = new Frame{};
    static bool skillsLoaded = false;
    if(!skillsLoaded) {
        frame->skillCount = readSkillTableRaw(image, frame->skillNames);
        if(frame->skillCount >= 300) skillsLoaded = true;
    }
    static Source source;
    if(captureRaw(image, *frame, fault)) source.send(stamp, *frame);
    else source.invalidate();
}
}
