#pragma once
#include "surface.hpp"
#include "ring_channel.hpp"
#include <array>
#include <filesystem>
#include <fstream>

namespace hud {
enum class Tag { focus, material, newMonster, skill, family, ordinary, done, root, flower, medal, inspect, drop, checklist, count };
constexpr int tagCount=int(Tag::count);
constexpr const wchar_t* tagNames[]={L"优先目标",L"缺口素材",L"未收集怪物",L"技能来源",L"同系候选",L"普通怪物",L"已满足目标",
    L"生命树之根",L"生命树之花",L"徽章容器",L"待调查容器",L"徽章掉落怪",L"愿望清单"};
static_assert(std::size(tagNames)==tagCount);
struct Style {
    int format=-1,size=-1,opacity=-1; // -1 follows the preset
    float scale()const{return .8f+.2f*size;}
    int alpha()const{return opacity==0?166:opacity==1?217:255;}
};
struct Options {
    int mode=0, size=1, opacity=2, side=1, curvePct=100;
    int ringMinutes=companion::ring::original;
    bool list=true, enabled=true;
    float panelZoom=0.f;
    static constexpr int smart=0,materials=1,all=2,collect=3,explore=4,quiet=5;
    static constexpr const wchar_t* modes[]={L"智能精简",L"专注配种",L"全部详情",L"图鉴收集",L"原野探索",L"沉浸模式"};
    static constexpr int limits[]={3,5,8,12};
    static constexpr int keys[]={VK_F8,VK_F7,VK_F9,0};
    static constexpr const wchar_t* keyNames[]={L"F8",L"F7",L"F9",L"关闭"};
    int cap=1,key=0;
    bool merge=true,rank=false;
    std::array<Style,tagCount> styles{};
    Style style(Tag t,bool peek=false)const{
        // 0 hidden, 1 symbol, 2 one line, 3 full. The checklist uses 1 for a summary.
        static constexpr int defaults[][tagCount]={
            {2,2,2,1,0,0,0,2,2,2,1,0,1},
            {2,2,0,2,1,0,0,0,0,0,0,0,2},
            {3,3,3,3,3,3,3,3,3,3,3,3,2},
            {0,0,2,0,0,0,0,0,0,0,0,0,0},
            {0,0,0,0,0,0,0,2,2,2,1,2,0},
            {}
        };
        auto s=styles[int(t)];
        const int preset=defaults[mode][int(t)];
        if(!enabled || mode==quiet || (t==Tag::checklist && !list))s.format=0;
        else if(peek)s.format=t==Tag::checklist?2:3;
        else if(mode==all)s.format=preset;
        else if(!preset && mode!=smart)s.format=0;
        else if(s.format<0)s.format=preset;
        if(s.size<0)s.size=(mode==all || t==Tag::material || t==Tag::focus || t==Tag::medal || t==Tag::checklist)?size:std::max(0,size-1);
        if(s.opacity<0)s.opacity=opacity;
        return s;
    }
    void load(const std::filesystem::path& file){
        Options c;
        std::ifstream in(file);
        if(!(in>>c.mode>>c.size>>c.opacity>>c.side>>c.list) || unsigned(c.mode)>quiet ||
           unsigned(c.size)>2 || unsigned(c.opacity)>2 || unsigned(c.side)>1)return;
        *this=c;
        bool value;
        if(in>>value)enabled=value;
        int curve;
        if(in>>curve && curve>=0 && curve<=100)curvePct=curve;
        float pz;
        if(in>>pz && pz>=0.65f && pz<=2.4f)panelZoom=pz;
        std::string tag;
        c=*this;
        if(!(in>>tag>>c.cap>>c.key>>c.merge>>c.rank) || tag!="tags1" ||
            unsigned(c.cap)>=std::size(limits) || unsigned(c.key)>=std::size(keys))return;
        for(auto& s:c.styles){
            if(!(in>>s.format>>s.size>>s.opacity) || s.format< -1 || s.format>3 ||
               s.size< -1 || s.size>2 || s.opacity< -1 || s.opacity>2)return;
        }
        int minutes;
        if(in>>tag>>minutes && tag=="ring1" && minutes>=0 && minutes<=companion::ring::original)
            c.ringMinutes=minutes;
        if(c.styles[int(Tag::checklist)].format<=2)*this=c;
    }
    bool save(const std::filesystem::path& file) const {
        std::ofstream out(file);
        out<<mode<<" "<<size<<" "<<opacity<<" "<<side<<" "<<list<<" "<<enabled<<" "<<curvePct<<" "<<panelZoom<<"\n";
        out<<"tags1 "<<cap<<" "<<key<<" "<<merge<<" "<<rank<<"\n";
        for(auto s:styles)out<<s.format<<" "<<s.size<<" "<<s.opacity<<"\n";
        out<<"ring1 "<<ringMinutes<<"\n";
        out.close();return bool(out);
    }
};

inline Tag category(const field::Card& c,field::Species priority,int mode){
    if(c.plant)return c.plant==1?Tag::root:Tag::flower;
    if(c.container)return c.medal?Tag::medal:Tag::inspect;
    if(mode==Options::explore && c.medal)return Tag::drop;
    if(mode==Options::collect && c.uncollected)return Tag::newMonster;
    if(c.target && (!c.shortage || *c.shortage>0))return c.actor.species==priority?Tag::focus:Tag::material;
    if(c.uncollected && mode!=Options::materials)return Tag::newMonster;
    if(!c.skillTag.empty())return Tag::skill;
    if(c.candidate)return Tag::family;
    if(c.medal)return Tag::drop;
    if(c.target)return Tag::done;
    return Tag::ordinary;
}
inline bool decorate(field::Card& c,Tag tag,Style style,bool showRank,bool expand){
    if(!style.format)return false;
    c.format=style.format;c.zoom=style.scale();c.alpha=style.alpha();
    c.detailed=c.format==3;
    if(!showRank && !c.detailed)c.rank.clear();
    auto distance=c.meters<0?L"":L" "+std::to_wstring(c.meters)+L"m";
    // Use a primary reason for compact labels, even if the monster has several uses.
    switch(tag){
        case Tag::focus:case Tag::material:
            c.order=tag==Tag::focus?100:90;c.icon=tag==Tag::focus?L"★":L"✦";
            c.caption=c.shortage?L"缺"+std::to_wstring(*c.shortage):L"待核";break;
        case Tag::newMonster:c.order=70;c.icon=L"◇";c.caption=L"未收集";break;
        case Tag::skill:c.order=65;c.icon=L"技";c.caption=L"技能";break;
        case Tag::family:c.order=40;c.icon=L"系";c.caption=L"同系";break;
        case Tag::done:c.order=10;c.icon=L"✓";c.caption=L"已够";break;
        case Tag::root:case Tag::flower:
            c.order=60;c.icon=c.plant==1?L"根":L"花";c.caption=distance;break;
        case Tag::medal:c.order=85;c.icon=L"★";c.caption=L" 徽章"+distance;break;
        case Tag::inspect:c.order=20;c.icon=L"?";c.caption=L"调查"+distance;break;
        case Tag::drop:c.order=35;c.icon=L"☆";c.caption=L"掉落";break;
        default:c.icon=L"·";break;
    }
    if(c.container && c.format==2 && !expand && c.meters>35)c.format=1;
    return true;
}
inline void filterField(std::vector<field::Card>& rows,const Options& opt,field::Species priority,bool peek,bool medals){
    std::erase_if(rows,[&](field::Card& c){
        Tag tag=category(c,priority,medals?Options::explore:opt.mode);
        auto style=opt.style(tag,peek);
        if(medals && opt.enabled && opt.mode!=Options::quiet){
            if(!c.medal && !c.container)return true;
            style.format=2;
        }
        return !decorate(c,tag,style,opt.rank,peek || opt.mode==Options::all);
    });
}

// Delay new markers briefly but never hold a missing or completed actor on screen.
struct TagStability {
    using Key=std::pair<bool,uint32_t>;
    struct Seen {uint64_t first,last;};
    std::map<Key,Seen> times;
    uint64_t session=0;
    void filter(std::vector<field::Card>& rows,uint64_t current,uint64_t now){
        if(session!=current){times.clear();session=current;}
        std::erase_if(times,[&](const auto& p){return now-p.second.last>250;});
        std::erase_if(rows,[&](const auto& c){
            Key id{c.container,c.container?c.objectId:c.actor.species};
            auto& seen=times.try_emplace(id,Seen{now,now}).first->second;
            seen.last=now;
            return now-seen.first<120;
        });
    }
};

// Only announce a verified transition for the same goal within the same save.
struct Completion {
    uint64_t save=0,until=0;
    std::map<field::Species,int> missing;
    std::wstring message;
    void update(uint64_t hash,uint64_t now,const field::Snapshot& snap,const std::map<field::Species,int>& goals,
                const std::map<field::Species,std::string>& names){
        if(!hash || save!=hash){missing.clear();message.clear();save=hash;}
        if(!hash)return;
        if(now>=until)message.clear();
        std::erase_if(missing,[&](const auto& item){return !goals.contains(item.first) || goals.at(item.first)!=item.second;});
        for(auto [id,n]:goals){
            auto held=snap.lookup(id).owned;
            if(!held)continue;
            if(*held<n)missing[id]=n;
            else if(missing.erase(id) && names.contains(id)){
                message=wide(names.at(id))+L"   "+std::to_wstring(n)+L" / "+std::to_wstring(n)+L"  已齐";
                until=now+2000;
            }
        }
    }
};
}
