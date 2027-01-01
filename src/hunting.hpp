#pragma once
#include "routes.hpp"

namespace hud {
struct HuntAccess {
    std::map<Species,std::wstring> places;
    bool breeding=true,estimated=false;
    int limit=0;
    // Only the full tree needs inaccessible records. Keep these separate from
    // places so a hint can never be spent as an available parent.
    struct Hint {
        enum State { open, limited, timeWindow, story, zone, unconfirmed };
        State state=unconfirmed;
        std::wstring place,condition;
        bool operator==(const Hint&)const=default;
        bool available()const{return state==open || state==limited;}
        std::wstring label(bool rare)const{
            if(state==unconfirmed)return L"地点待确认";
            if(state==zone)return L"后续可抓";
            if(state==story)return L"剧情未达";
            if(state==timeWindow)return L"仅"+condition;
            if(rare)return L"稀有可抓";
            if(state==limited && (condition==L"白天" || condition==L"夜晚"))return L"仅"+condition;
            return state==limited?L"条件可抓":L"可直抓";
        }
    };
    std::map<Species,Hint> hints;
    // The shortest open location may have the wrong random talent pool.
    std::vector<std::wstring> metalSlimePlaces;
    std::wstring placeFor(Species id,const std::vector<std::wstring>& keep)const{
        auto it=places.find(id);
        if(it==places.end())return {};
        if(id!=WildSkill::metalSlime || keep.empty())return it->second;
        auto matches=[&](const std::wstring& place){
            return std::all_of(keep.begin(),keep.end(),[&](const auto& k){return WildSkill::possible(id,k,place);});
        };
        if(matches(it->second))return it->second;
        for(const auto& place:metalSlimePlaces)if(matches(place))return place;
        return {};
    }
    bool operator==(const HuntAccess&)const=default;
};

struct Exploration {
    struct Spot {Species id;std::wstring zoneName,condition;bool gated;};
    std::vector<Spot> table;
    std::vector<std::wstring> zones;
    std::set<std::wstring> open,guesses;
    std::filesystem::path file;
    uint64_t save=0;
    int slot=0,time=0,limit=2,page=0;
    bool breeding=false,logCleared=false,manual=false,error=false;
    static constexpr const wchar_t* times[]={L"时段不限",L"白天",L"夜晚"};
    static constexpr const wchar_t* regions[]={L"枯木地区",L"原木地区",L"大木地区",L"树冰地区",L"大树地区",L"魔界"};
    static constexpr const wchar_t* regionShort[]={L"枯木",L"原木",L"大木",L"树冰",L"大树",L"魔界"};
    bool regionSelected(int idx)const{
        if(idx<0 || idx>=6)return false;
        const auto& set=manual?open:guesses;
        int total=0,selected=0;
        for(const auto& z:zones)if(z.starts_with(regions[idx])){++total;if(set.contains(z))++selected;}
        return total>0 && selected==total;
    }
    void toggleRegion(int idx){
        if(idx<0 || idx>=6)return;
        if(!manual){open=guesses;manual=true;}
        bool allOn=regionSelected(idx);
        for(const auto& z:zones)if(z.starts_with(regions[idx])){
            if(allOn)open.erase(z);
            else open.insert(z);
        }
    }
    void catalog(const Book& book){
        if(!table.empty())return;
        for(auto& [id,e]:book.entries)for(auto& raw:e.locations){
            auto cut=raw.find(L"  ");
            if(cut==std::wstring::npos)continue;
            std::wstring zoneName=raw.substr(0,cut),condition=raw.substr(cut+2);
            bool gated=zoneName.starts_with(L"通关原木地区后");
            if(gated)zoneName.erase(0,wcslen(L"通关原木地区后"));
            auto sep=zoneName.find(L" · ");
            if(sep==std::wstring::npos || zoneName.starts_with(L"通关") || condition.find(L"强敌")!=std::wstring::npos)continue;
            auto prefix=zoneName.substr(0,sep+3);
            for(size_t start=sep+3;;){
                auto end=zoneName.find(L" / ",start);
                auto place=prefix+zoneName.substr(start,end-start);
                table.push_back({id,place,condition,gated});
                if(std::find(zones.begin(),zones.end(),place)==zones.end())zones.push_back(place);
                if(end==std::wstring::npos)break;
                start=end+3;
            }
        }
        auto rank=[](const std::wstring& a){
            for(int i=0;i<6;++i)if(a.starts_with(regions[i]))return i;
            return 6;
        };
        std::stable_sort(zones.begin(),zones.end(),[&](auto& a,auto& b){return rank(a)<rank(b);});
    }
    void sync(const Book& book,const std::filesystem::path& dir){
        if(!book.hasProfile() || book.waitingForSave){*this={};return;}
        if(save==book.autoSaveHash && slot==book.activeSlot)return;
        *this={};save=book.autoSaveHash;slot=book.activeSlot;
        catalog(book);
        std::map<Species,std::set<std::wstring>> unique;
        std::map<std::wstring,std::set<Species>> evidence;
        for(const auto& s:table)if(!s.gated)unique[s.id].insert(s.zoneName);
        for(const auto& u:book.units)if(u.synced && unique[u.species].size()==1)
            evidence[*unique[u.species].begin()].insert(u.species);
        // Only an explicitly labelled preview, never persist inferred travel as fact.
        for(auto& [zone,ids]:evidence)if(ids.size()>=2 && zone.starts_with(L"枯木地区"))guesses.insert(zone);
        if(dir.empty())return;
        file=dir/(L"explore-"+(save?RanchProfile::hexHash(save):L"slot"+std::to_wstring(slot))+L".txt");
        std::ifstream in(file);
        if(!in)return;
        int n=0,b=0,l=0,m=0,cap=0;std::string header;
        if(!(in>>header>>m>>b>>l>>cap>>n) || header!="DQM4-explore-1" || unsigned(m)>1 || unsigned(b)>1 ||
           unsigned(l)>1 || unsigned(cap)>2 || unsigned(n)>zones.size()){error=true;return;}
        std::set<std::wstring> parsed;
        for(int i=0;i<n;++i){
            std::string name;
            if(!(in>>std::quoted(name))){error=true;return;}
            const auto zone=field::Pins::fromUtf8(name);
            if(std::find(zones.begin(),zones.end(),zone)==zones.end()){error=true;return;}
            parsed.insert(zone);
        }
        manual=m!=0;breeding=b!=0;logCleared=l!=0;limit=cap;open=std::move(parsed);
    }
    void persist(){
        if(file.empty())return;
        auto tmp=file;tmp+=L".tmp";
        std::ofstream out(tmp);
        out<<"DQM4-explore-1 "<<manual<<' '<<breeding<<' '<<logCleared<<' '<<limit<<' '<<open.size()<<'\n';
        for(auto& zoneName:open)out<<std::quoted(field::Pins::toUtf8(zoneName))<<'\n';
        out.close();
        error=!out || !MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING);
    }
    // The full tree can preview all zones before the first manual confirmation.
    // Party catch budgets do not limit the number of leaves in a recipe.
    HuntAccess access(bool fullTree=false)const{
        HuntAccess out;out.breeding=breeding;out.limit=limit;out.estimated=!manual;
        if(!limit && !fullTree)return out;
        for(auto& spot:table){
            const bool allDay=spot.condition.starts_with(L"白天/夜晚");
            // A tree may deliberately plan a day/night trip. Immediate party
            // suggestions still require an explicit time for a timed encounter.
            const bool inTime=allDay || (time && spot.condition==times[time]) || (fullTree && manual && !time);
            const auto location=spot.zoneName+L" "+spot.condition;
            if(fullTree){
                using H=HuntAccess::Hint;
                auto condition=allDay && spot.condition.size()>5?spot.condition.substr(6):spot.condition;
                auto state=!manual?H::unconfirmed:!open.contains(spot.zoneName)?H::zone:
                    spot.gated && !logCleared?H::story:!inTime?H::timeWindow:
                    spot.condition==L"白天/夜晚"?H::open:H::limited;
                auto [it,inserted]=out.hints.try_emplace(spot.id);
                auto& h=it->second;
                if(inserted || state<h.state || (state==h.state && location.size()<h.place.size()))
                    h={state,location,condition};
            }
            if(manual?!open.contains(spot.zoneName):(!fullTree && !guesses.contains(spot.zoneName)))continue;
            if(spot.gated && !logCleared)continue;
            if(!inTime)continue;
            if(spot.id==WildSkill::metalSlime && manual)out.metalSlimePlaces.push_back(location);
            if(fullTree && manual && out.hints.at(spot.id).available()){
                out.places[spot.id]=out.hints.at(spot.id).place;
                continue;
            }
            if(!out.places.contains(spot.id) || out.places.at(spot.id).size()>location.size())
                out.places[spot.id]=location;
        }
        return out;
    }
};
}
