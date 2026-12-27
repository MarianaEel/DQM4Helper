#pragma once
#include "routes.hpp"

namespace hud {
struct HuntAccess {
    std::map<Species,std::wstring> places;
    bool breeding=true,estimated=false;
    int limit=0;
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
    static constexpr const wchar_t* regions[]={L"枯木地区",L"原木地区",L"树冰地区",L"大树地区",L"大木地区",L"魔界"};
    static constexpr const wchar_t* regionShort[]={L"枯木",L"原木",L"树冰",L"大树",L"大木",L"魔界"};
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
        static constexpr const wchar_t* order[]={L"枯木地区",L"原木地区",L"树冰地区",L"大树地区",L"大木地区",L"魔界"};
        auto rank=[](const std::wstring& a){
            for(int i=0;i<6;++i)if(a.starts_with(order[i]))return i;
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
    HuntAccess access()const{
        HuntAccess out;out.breeding=breeding;out.limit=limit;out.estimated=!manual;
        if(!limit)return out;
        for(auto& spot:table){
            if(!(manual?open:guesses).contains(spot.zoneName) || (spot.gated && !logCleared))continue;
            if(!spot.condition.starts_with(L"白天/夜晚") && (!time || spot.condition!=times[time]))continue;
            auto location=spot.zoneName+L" "+spot.condition;
            if(!out.places.contains(spot.id) || out.places.at(spot.id).size()>location.size())
                out.places[spot.id]=location;
        }
        return out;
    }
};
}
