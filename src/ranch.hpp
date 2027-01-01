#pragma once
#include "pins.hpp"
#include "../include/dqm4/ranch_wire.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace hud {
using namespace dqm4::v1;

struct LearnedSkill {
    std::wstring name;
    int sp = -1; // -1 = unknown / unconfirmed, 0..200 = confirmed invested SP
    bool operator==(const LearnedSkill&) const = default;
};

struct Individual {
    uint32_t uid = 0;
    Species species = 0;
    int party = 0; // 0 = unknown, 1 = main party, 2 = bench, 3 = paddock
    int size = 0;  // 0 = unknown, 1 = S, 2 = L
    int level = -1; // -1 = unknown, 1..100
    int plus = -1;  // -1 = unknown, 0..100
    int unspentSp = -1; // -1 = unknown, >=0 = live unspent SP
    bool reserved = false;
    bool synced = false; // true = read from live game (or last live cache), false = manual entry
    std::wstring nickname;
    std::vector<LearnedSkill> skills; // up to 3 confirmed skill trees
    unsigned slotMask=0; // relative to the main / bench row, 0 = no position in this snapshot
    enum class Guard { standard, allow, lock };
    Guard guard=Guard::standard;
    // Derived from this save's pinned lineup, never written to ranch snapshots.
    // A zero destination protects the member even from succession routes.
    std::optional<Species> lineup;
    bool locked()const{return lineup.has_value() || reserved || guard==Guard::lock;}
    bool needsConsent()const{return !locked() && party==1 && guard==Guard::standard;}
    bool protectedParent()const{return locked() || needsConsent();}
    bool operator==(const Individual&) const = default;

    bool hasSkill(const std::wstring& talent) const {
        return std::any_of(skills.begin(), skills.end(), [&](const LearnedSkill& s){ return s.name == talent; });
    }
    int skillSp(const std::wstring& talent) const {
        for(const auto& s:skills)if(s.name==talent)return s.sp;
        return -1;
    }
    bool toggleSkill(const std::wstring& talent, int sp = -1) {
        if(talent.empty())return false;
        auto it=std::find_if(skills.begin(),skills.end(),[&](const LearnedSkill& s){ return s.name==talent; });
        if(it!=skills.end()){
            skills.erase(it);
            return true;
        }
        if(skills.size()>=3)return false;
        skills.push_back({talent, sp});
        return true;
    }
    static const wchar_t* partyLabel(int p) {
        static constexpr const wchar_t* labels[]={L"未填",L"出战",L"替补",L"牧场"};
        return unsigned(p)<4?labels[p]:labels[0];
    }
    static const wchar_t* sizeLabel(int s) {
        static constexpr const wchar_t* labels[]={L"未填",L"S",L"L"};
        return unsigned(s)<3?labels[s]:labels[0];
    }
};

// Slot preferences are local to a save. An old snapshot only identifies the
// members, not their order. Its overrides never substitute for a known slot.
struct PartyPolicy {
    static constexpr unsigned defaults=15;
    int slots=-1; // -1 preserves the original main-party confirmation prompt
    // TEAM1 treated every slot as explicit after the first edit. New files
    // keep the default advancement rule for untouched front-row cells.
    unsigned standard=0;
    unsigned automatic()const{return slots<0?defaults:standard;}
    void toggle(int cell){
        if(unsigned(cell)>=8)return;
        const auto bit=1u<<cell;
        standard=automatic()&~bit;
        slots=int(mask()^bit);
    }
    using Member=std::tuple<uint32_t,Species,int>;
    std::map<Member,bool> unplaced;
    bool operator==(const PartyPolicy&)const=default;
    unsigned mask()const{return slots<0?defaults:unsigned(slots);}
    static Member key(const Individual& u){return {u.uid,u.species,u.party};}
    Individual::Guard rule(const Individual& u)const{
        using G=Individual::Guard;
        if(u.party!=1 && u.party!=2)return G::standard;
        const unsigned row=(mask()>>(4*(u.party-1)))&15u;
        if(!u.slotMask){
            auto it=unplaced.find(key(u));
            if(it!=unplaced.end())return it->second?G::lock:G::allow;
            // No row ordering was recorded. A slot edit must not also edit a
            // member in the legacy list. Keep the normal main-team prompt.
            return G::standard;
        }
        const auto autoRow=u.party==1?automatic():0u;
        if(row&u.slotMask&~autoRow)return G::lock;
        return (autoRow&u.slotMask)?G::standard:G::allow;
    }
    bool load(const std::filesystem::path& file){
        *this={};
        std::error_code ec;
        if(!std::filesystem::exists(file,ec) && !ec)return true;
        slots=255; // fail closed on malformed or unreadable preferences
        std::ifstream in(file);
        PartyPolicy parsed;
        std::string tag;
        unsigned count=0;
        if(!(in>>tag>>parsed.slots>>count) || (tag!="TEAM1" && tag!="TEAM2") ||
           parsed.slots< -1 || parsed.slots>255 || count>8)return false;
        if(tag=="TEAM2" && (!(in>>parsed.standard) || parsed.standard>defaults ||
           (parsed.standard&~parsed.mask())))return false;
        for(unsigned i=0;i<count;++i){
            uint32_t uid;Species id;int row;bool lock;
            if(!(in>>uid>>id>>row>>lock) || !uid || !id || (row!=1 && row!=2) ||
               !parsed.unplaced.emplace(Member{uid,id,row},lock).second)return false;
        }
        if(!(in>>std::ws).eof() || in.bad())return false;
        *this=std::move(parsed);return true;
    }
    bool save(const std::filesystem::path& file)const{
        if(file.empty() || slots< -1 || slots>255 || unplaced.size()>8)return false;
        auto tmp=file;tmp+=L".tmp";
        std::ofstream out(tmp,std::ios::trunc);
        out<<"TEAM2 "<<slots<<' '<<unplaced.size()<<' '<<standard<<'\n';
        for(const auto& [who,lock]:unplaced){
            auto [uid,id,row]=who;
            out<<uid<<' '<<id<<' '<<row<<' '<<lock<<'\n';
        }
        out.close();
        return out && MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING);
    }
};

struct RanchProfile {
    static constexpr int maxSlots = 3; // 0 = unset/shared reserves only, 1..3 = manual isolated local profiles
    int activeSlot = 0;
    uint64_t autoSaveHash = 0; // non-zero when an auto-detected game save profile is active
    std::wstring autoLabel, autoSlotName, autoProtagonist;
    uint32_t autoPlaySeconds = 0;
    bool liveRanch = false; // true when units were populated from live game memory this session
    bool waitingForSave = false;

    std::map<Species,int> reserves;
    std::map<uint32_t,Species> reservedUnitKeys; // persisted per-UID reserve for live-synced units
    std::vector<Individual> units;
    std::map<std::pair<uint32_t,Species>,Species> lineupKeys;
    void applyLineup(Individual& u)const{
        auto it=lineupKeys.find({u.uid,u.species});
        if(u.synced && it!=lineupKeys.end())u.lineup=it->second;
        else u.lineup.reset();
    }
    PartyPolicy partyPolicy;
    bool partyPolicyError=false;
    uint32_t nextUid = 1;
    // Live plans use only the observed roster. Preserve offline notes when a
    // reserve is saved during play, without counting them as live inventory.
    std::vector<Individual> offlineNotes;
    uint32_t allocateUid(){
        while(!nextUid || findUnit(nextUid) || reservedUnitKeys.contains(nextUid))++nextUid;
        return nextUid++;
    }
    void mergeSnapshot(std::vector<Individual> observed){
        auto old=std::move(units);
        units=std::move(observed);
        // Old profiles may already contain a manual ID used by the game.
        // Keep every non-conflicting ID stable before reassigning collisions.
        std::vector<Individual> collisions;
        for(auto& u:old)if(!u.synced){
            if(findUnit(u.uid) || reservedUnitKeys.contains(u.uid))collisions.push_back(std::move(u));
            else units.push_back(std::move(u));
        }
        for(auto& u:collisions){
            u.uid=allocateUid();
            units.push_back(std::move(u));
        }
        applyReservedUnitKeys();
    }

    bool hasProfile() const { return autoSaveHash != 0 || activeSlot > 0; }
    std::filesystem::path partyPath(const std::filesystem::path& dir)const{
        if(!hasProfile() || waitingForSave || dir.empty())return {};
        return dir/(L"team-"+(autoSaveHash?hexHash(autoSaveHash):L"slot"+std::to_wstring(activeSlot))+L".txt");
    }
    Individual::Guard partyGuard(const Individual& u)const{
        return partyPolicyError && (u.party==1 || u.party==2)?Individual::Guard::lock:partyPolicy.rule(u);
    }
    void applyPartyPolicy(){
        for(auto& u:units){u.guard=partyGuard(u);applyLineup(u);}
    }

    static std::wstring hexHash(uint64_t h) {
        wchar_t buf[20]{};
        swprintf_s(buf, L"%016llx", static_cast<unsigned long long>(h));
        return buf;
    }
    static bool parseHexHash(const std::string& text, uint64_t& out) {
        if(text.size() != 16) return false;
        uint64_t v = 0;
        for(char c : text) {
            v <<= 4;
            if(c >= '0' && c <= '9') v |= uint64_t(c - '0');
            else if(c >= 'a' && c <= 'f') v |= uint64_t(c - 'a' + 10);
            else if(c >= 'A' && c <= 'F') v |= uint64_t(c - 'A' + 10);
            else return false;
        }
        if(!v) return false;
        out = v;
        return true;
    }
    static std::wstring slotLabel(int slot) {
        if(slot>=1 && slot<=maxSlots)return L"档案 "+std::to_wstring(slot);
        return L"未选档案";
    }
    std::wstring activeLabel() const {
        if(waitingForSave)return L"等待读档";
        if(autoSaveHash) {
            std::wstring name = !autoProtagonist.empty() ? autoProtagonist :
                                !autoLabel.empty() ? autoLabel : L"游戏存档";
            return (liveRanch ? L"自动·" : L"存档·") + name;
        }
        return slotLabel(activeSlot);
    }
    static std::filesystem::path profilePath(const std::filesystem::path& dir, int slot, uint64_t autoHash = 0) {
        if(autoHash) return dir / (L"save-" + hexHash(autoHash) + L".txt");
        if(slot>=1 && slot<=maxSlots)return dir/(L"profile-"+std::to_wstring(slot)+L".txt");
        return dir/L"reserves.txt";
    }
    static std::filesystem::path snapshotPath(const std::filesystem::path& dir, int slot, uint64_t autoHash = 0) {
        if(autoHash) return dir / (L"ranch-save-" + hexHash(autoHash) + L".txt");
        if(slot>=1 && slot<=maxSlots)return dir/(L"ranch-"+std::to_wstring(slot)+L".txt");
        return dir/L"ranch.txt";
    }
    std::filesystem::path currentProfilePath(const std::filesystem::path& dir) const {
        return profilePath(dir, activeSlot, autoSaveHash);
    }
    std::filesystem::path currentSnapshotPath(const std::filesystem::path& dir) const {
        return snapshotPath(dir, activeSlot, autoSaveHash);
    }

    struct SavedSelection {
        int slot = 0;
        uint64_t autoHash = 0;
        std::wstring label;
    };
    static SavedSelection loadActiveSelection(const std::filesystem::path& dir) {
        std::ifstream in(dir/L"profile.ini");
        std::string tag;
        if(!(in>>tag))return {};
        if(tag=="DQM4-profile-v1"){
            int slot=0;
            if((in>>slot) && slot>=0 && slot<=maxSlots)return {slot,0,{}};
        }else if(tag=="DQM4-profile-v2"){
            std::string mode;
            if(!(in>>mode))return {};
            if(mode=="slot"){
                int slot=0;
                if((in>>slot) && slot>=0 && slot<=maxSlots)return {slot,0,{}};
            }else if(mode=="auto"){
                std::string hex, labelUtf8;
                uint64_t h=0;
                if((in>>hex) && parseHexHash(hex,h)){
                    in>>std::quoted(labelUtf8);
                    return {0,h,field::Pins::fromUtf8(labelUtf8)};
                }
            }
        }
        return {};
    }
    static int loadActiveSlot(const std::filesystem::path& dir) {
        return loadActiveSelection(dir).slot;
    }
    static bool saveActiveSlot(const std::filesystem::path& dir, int slot) {
        if(slot<0 || slot>maxSlots)return false;
        auto tmp=dir/L"profile.tmp";
        std::ofstream out(tmp,std::ios::trunc);
        out<<"DQM4-profile-v1 "<<slot<<'\n';
        out.close();
        return out && MoveFileExW(tmp.c_str(),(dir/L"profile.ini").c_str(),MOVEFILE_REPLACE_EXISTING);
    }
    static bool saveActiveAuto(const std::filesystem::path& dir, uint64_t autoHash, const std::wstring& label) {
        if(!autoHash)return false;
        auto tmp=dir/L"profile.tmp";
        std::ofstream out(tmp,std::ios::trunc);
        out<<"DQM4-profile-v2 auto "<<field::Pins::toUtf8(hexHash(autoHash))<<' '<<std::quoted(field::Pins::toUtf8(label))<<'\n';
        out.close();
        return out && MoveFileExW(tmp.c_str(),(dir/L"profile.ini").c_str(),MOVEFILE_REPLACE_EXISTING);
    }

    int reservedUnits(Species id) const {
        if(!hasProfile())return 0;
        int n=0;
        for(const auto& u:units)if(u.species==id && u.reserved)++n;
        return n;
    }
    int reserveCount(Species id) const {
        auto it=reserves.find(id);
        int speciesKeep=it==reserves.end()?0:it->second;
        return std::max(speciesKeep,reservedUnits(id));
    }
    std::vector<const Individual*> unitsOf(Species id) const {
        std::vector<const Individual*> out;
        if(!hasProfile())return out;
        for(const auto& u:units)if(u.species==id)out.push_back(&u);
        return out;
    }
    Individual* findUnit(uint32_t uid) {
        if(!hasProfile() || !uid)return nullptr;
        for(auto& u:units)if(u.uid==uid)return &u;
        return nullptr;
    }
    const Individual* findUnit(uint32_t uid) const {
        if(!hasProfile() || !uid)return nullptr;
        for(const auto& u:units)if(u.uid==uid)return &u;
        return nullptr;
    }
    uint32_t addUnit(Species species) {
        if(!hasProfile() || liveRanch || !species)return 0;
        Individual u{};
        u.uid=allocateUid();
        u.species=species;
        units.push_back(std::move(u));
        return units.back().uid;
    }
    bool removeUnit(uint32_t uid) {
        if(liveRanch)return false;
        auto it=std::find_if(units.begin(),units.end(),[&](const Individual& u){ return u.uid==uid; });
        if(it==units.end())return false;
        reservedUnitKeys.erase(uid);
        units.erase(it);
        return true;
    }
    void setUnitReserved(Individual& u, bool on) {
        u.reserved = on;
        if(u.synced) {
            if(on) reservedUnitKeys[u.uid] = u.species;
            else reservedUnitKeys.erase(u.uid);
        }
    }
    void applyReservedUnitKeys() {
        applyPartyPolicy();
        for(auto& u : units) {
            if(!u.synced) continue;
            auto it = reservedUnitKeys.find(u.uid);
            u.reserved = (it != reservedUnitKeys.end() && it->second == u.species);
        }
    }

    // Confirmed skill lookup: strictly isolated to the active local/auto profile.
    // Never fabricates confirmation from species stock alone.
    struct SkillConfirmation {
        int usableCount = 0;
        int reservedCount = 0;
        int bestSp = -1;
        Species bestSpecies = 0;
        uint32_t bestUid = 0;
    };
    SkillConfirmation confirmSkill(const std::wstring& talent, const Snapshot* snap) const {
        SkillConfirmation out{};
        if(!hasProfile() || talent.empty())return out;
        struct Candidates { int count=0; const Individual* best=nullptr; };
        std::map<Species,Candidates> groups;
        for(const auto& u:units){
            if(!u.hasSkill(talent))continue;
            if(snap && snap->lookup(u.species).owned.value_or(1)<=0)continue;
            if(u.locked()){
                ++out.reservedCount;
                continue;
            }
            auto& group=groups[u.species];
            ++group.count;
            if(!group.best || u.skillSp(talent)>group.best->skillSp(talent))group.best=&u;
        }
        for(const auto& [species,group]:groups){
            const auto owned=snap?snap->lookup(species).owned:std::nullopt;
            const int keep=reserveCount(species);
            // The quota includes locked individuals. Without a stock count, don't
            // promise a spare if any part of the quota is still unassigned.
            const int available=owned?std::max(0,*owned-keep):
                (keep>reservedUnits(species)?0:group.count);
            const int usable=std::min(group.count,available);
            out.reservedCount+=std::min(group.count-usable,std::max(0,keep-reservedUnits(species)));
            if(!usable)continue;
            out.usableCount+=usable;
            const auto& u=*group.best;
            int sp=u.skillSp(talent);
            if(!out.bestUid || sp>out.bestSp){
                out.bestSp=sp;
                out.bestSpecies=u.species;
                out.bestUid=u.uid;
            }
        }
        return out;
    }

    template<typename SpeciesCheck>
    bool loadProfileData(const std::filesystem::path& dir, int slot, uint64_t autoHash, SpeciesCheck&& validSpecies, size_t maxEntries) {
        if(!autoHash && (slot<0 || slot>maxSlots))return false;
        activeSlot = autoHash ? 0 : slot;
        autoSaveHash = autoHash;
        liveRanch = false;
        waitingForSave = false;
        partyPolicy={};partyPolicyError=hasProfile() && !partyPolicy.load(partyPath(dir));
        reserves.clear();
        reservedUnitKeys.clear();
        units.clear();
        nextUid = 1;offlineNotes.clear();
        auto path = profilePath(dir, activeSlot, autoSaveHash);
        std::error_code ec;
        if(!std::filesystem::exists(path,ec))return !ec;
        std::ifstream in(path);
        if(!in)return false;
        if(!autoHash && slot==0){
            std::string tag;
            size_t count=0;
            if(!(in>>tag>>count) || tag!="DQM4-reserves-v1" || count>maxEntries)return false;
            std::map<Species,int> parsed;
            for(size_t i=0;i<count;++i){
                Species id;int n;
                if(!(in>>id>>n) || !validSpecies(id) || n<1 || n>999 || !parsed.emplace(id,n).second)return false;
            }
            if(!(in>>std::ws).eof() || in.bad())return false;
            reserves=std::move(parsed);
            return true;
        }
        std::string header;
        if(!std::getline(in,header))return false;
        if(!header.empty() && header.back()=='\r')header.pop_back();
        if(header!="DQM4-profile-data-v1")return false;
        std::map<Species,int> parsedReserves;
        std::map<uint32_t,Species> parsedUnitReserves;
        std::vector<Individual> parsedUnits;
        std::set<uint32_t> seenUids;
        uint32_t maxUid=0;
        for(std::string line;std::getline(in,line);){
            if(!line.empty() && line.back()=='\r')line.pop_back();
            if(line.empty())continue;
            std::istringstream row(line);
            std::string kind;
            if(!(row>>kind))continue;
            if(kind=="RESERVE"){
                Species id;int n;
                if(!(row>>id>>n) || !validSpecies(id) || n<1 || n>999 || !parsedReserves.emplace(id,n).second)return false;
                if(!(row>>std::ws).eof())return false;
            }else if(kind=="RESERVE_UNIT"){
                uint32_t uid=0;Species id=0;
                if(!(row>>uid>>id) || !uid || !validSpecies(id) || !parsedUnitReserves.emplace(uid,id).second)return false;
                if(!(row>>std::ws).eof())return false;
            }else if(kind=="UNIT"){
                Individual u{};
                int resFlag=0;
                size_t skillCount=0;
                if(!(row>>u.uid>>u.species>>u.party>>u.size>>u.level>>u.plus>>resFlag>>skillCount))return false;
                if(!u.uid || !seenUids.insert(u.uid).second || !validSpecies(u.species))return false;
                if(u.party<0 || u.party>3 || u.size<0 || u.size>2)return false;
                if(u.level<-1 || u.level==0 || u.level>100 || u.plus<-1 || u.plus>100)return false;
                if((resFlag!=0 && resFlag!=1) || skillCount>3)return false;
                u.reserved=resFlag!=0;
                for(size_t k=0;k<skillCount;++k){
                    std::string sname;int sp=-1;
                    if(!(row>>std::quoted(sname)>>sp) || sname.empty() || sp<-1 || sp>200)return false;
                    auto wname=field::Pins::fromUtf8(sname);
                    if(u.hasSkill(wname))return false;
                    u.skills.push_back({std::move(wname),sp});
                }
                if(!(row>>std::ws).eof())return false;
                maxUid=std::max(maxUid,u.uid);
                parsedUnits.push_back(std::move(u));
            }else{
                return false;
            }
        }
        if(in.bad())return false;
        reserves=std::move(parsedReserves);
        reservedUnitKeys=std::move(parsedUnitReserves);
        units=std::move(parsedUnits);
        applyPartyPolicy();
        nextUid=maxUid+1;
        return true;
    }

    template<typename SpeciesCheck>
    bool loadSlot(const std::filesystem::path& dir, int slot, SpeciesCheck&& validSpecies, size_t maxEntries) {
        return loadProfileData(dir, slot, 0, validSpecies, maxEntries);
    }

    bool saveCurrent(const std::filesystem::path& dir) const {
        if(waitingForSave)return false;
        auto target=currentProfilePath(dir);
        auto tmp=target;tmp+=L".tmp";
        std::ofstream out(tmp,std::ios::trunc);
        if(!autoSaveHash && activeSlot==0){
            out<<"DQM4-reserves-v1 "<<reserves.size()<<'\n';
            for(auto [id,n]:reserves)out<<id<<' '<<n<<'\n';
        }else{
            out<<"DQM4-profile-data-v1\n";
            for(auto [id,n]:reserves)out<<"RESERVE "<<id<<' '<<n<<'\n';
            for(auto [uid,sp]:reservedUnitKeys)out<<"RESERVE_UNIT "<<uid<<' '<<sp<<'\n';
            for(const auto& u:(liveRanch?offlineNotes:units)){
                if(u.synced)continue; // live units come from game/snapshot, only persist manual units here
                out<<"UNIT "<<u.uid<<' '<<u.species<<' '<<u.party<<' '<<u.size<<' '
                   <<u.level<<' '<<u.plus<<' '<<(u.reserved?1:0)<<' '<<u.skills.size();
                for(const auto& s:u.skills)out<<' '<<std::quoted(field::Pins::toUtf8(s.name))<<' '<<s.sp;
                out<<'\n';
            }
        }
        out.close();
        return out && MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING);
    }

    // Detach in memory only. Leave the last verified selection and files intact for offline use.
    bool pauseLive() {
        if(!autoSaveHash)return false;
        *this=RanchProfile{};
        waitingForSave=true;
        return true;
    }

    bool canSaveLive(const ranch::Frame& frame) const {
        return liveRanch && ranch::identified(frame.save) && autoSaveHash==frame.save.saveHash;
    }

    // Apply live ranch frame from provider. Auto-switches profile on saveHash change!
    template<typename SpeciesCheck>
    bool syncLiveFrame(const std::filesystem::path& dir, const ranch::Frame& frame,
                       const std::map<Species,Species>& aliases, SpeciesCheck&& validSpecies,
                       size_t maxEntries, bool& loadError) {
        bool changed = false;
        if(!ranch::identified(frame.save))return pauseLive();
        {
            auto slotW = field::Pins::fromUtf8(frame.save.slotName);
            auto protW = field::Pins::fromUtf8(frame.save.protagonist);
            std::wstring label = !protW.empty() && !slotW.empty() ? (protW + L" · " + slotW)
                               : !protW.empty() ? protW : slotW;
            if(autoSaveHash != frame.save.saveHash) {
                loadError = !loadProfileData(dir, 0, frame.save.saveHash, validSpecies, maxEntries);
                autoLabel = label;
                autoSlotName = slotW;
                autoProtagonist = protW;
                saveActiveAuto(dir, autoSaveHash, autoLabel);
                changed = true;
            } else {
                if(autoLabel != label) { autoLabel = label; autoSlotName = slotW; autoProtagonist = protW; }
            }
            autoPlaySeconds = frame.save.playSeconds;
        }
        if(!hasProfile()) return changed;

        std::vector<Individual> liveUnits;
        ranch::PartyPositions positions;
        liveUnits.reserve(frame.count);
        for(uint32_t i = 0; i < frame.count; ++i) {
            const auto& src = frame.units[i];
            const auto mask=positions.read(frame,src.party); // advance even for unknown species
            auto ait = aliases.find(Species(src.rawSpecies));
            if(ait == aliases.end() || !validSpecies(ait->second)) continue;
            Individual u{};
            u.uid = src.uid;
            u.species = ait->second;
            u.party = src.party;
            u.slotMask=mask;
            u.guard=partyGuard(u);
            u.size = src.size;
            u.level = src.level;
            u.plus = src.plus;
            u.unspentSp = src.unspentSp;
            u.synced = true;
            applyLineup(u);
            u.nickname = field::Pins::fromUtf8(src.nickname);
            auto rit = reservedUnitKeys.find(u.uid);
            u.reserved = (rit != reservedUnitKeys.end() && rit->second == u.species);
            for(int k = 0; k < 3; ++k) {
                int sid = src.skillId[k];
                if(sid < 0 || sid >= int(frame.skillCount) || !frame.skillNames[sid][0]) continue;
                auto wname = field::Pins::fromUtf8(frame.skillNames[sid]);
                if(!wname.empty() && !u.hasSkill(wname)) u.skills.push_back({std::move(wname), src.skillSp[k]});
            }
            liveUnits.push_back(std::move(u));
        }
        // Only replace units when aliases have resolved monsters (or ranch is truly empty)
        if(frame.count == 0 || !liveUnits.empty()) {
            if(!liveRanch || units != liveUnits) {
                if(!liveRanch)for(const auto& u:units)if(!u.synced)offlineNotes.push_back(u);
                units = std::move(liveUnits);
                liveRanch = true;
                changed = true;
            }
        }
        return changed;
    }

    // Read-only summary of a slot for the profile picker UI.
    struct SlotSummary {
        int reserves = 0;
        int units = 0;
        bool corrupted = false;
    };
    template<typename SpeciesCheck>
    static SlotSummary peekSlot(const std::filesystem::path& dir, int slot, SpeciesCheck&& validSpecies, size_t maxEntries) {
        RanchProfile temp;
        SlotSummary s{};
        if(!temp.loadSlot(dir,slot,validSpecies,maxEntries)){
            s.corrupted=true;
            return s;
        }
        s.reserves=int(temp.reserves.size());
        s.units=int(temp.units.size());
        return s;
    }
};

}
