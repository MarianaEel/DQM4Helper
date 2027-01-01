#pragma once
#include "../include/dqm4/treasure.hpp"
#include "../third_party/flat/projection.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace companion::loot {
using namespace dqm4::v1::treasure;
struct Plan {
    Kind kind=Kind::pot;
    bool random=false;
    unsigned slots=0;
    std::array<Reward,10> outcomes{};
    bool operator==(const Plan&) const =default;
};
using Plans=std::map<std::wstring,Plan>;
struct Check {
    bool taken=false;
    int roll=-1;
};
inline Check checkedRoll(bool recorded,bool taken,bool present,int index,int count){
    if(!recorded)return {};
    if(taken)return {true,-1};
    return {false,present && count>0 && index>=0 && index<10?index:-1};
}
inline Reward decide(const Plan& p,Check check){
    if(check.taken || !p.slots || p.slots>10)return Reward::unknown;
    if(!p.random)return p.outcomes[0];
    if(check.roll>=0 && unsigned(check.roll)<p.slots)return p.outcomes[check.roll];
    for(unsigned i=0;i<p.slots;++i)if(p.outcomes[i]!=Reward::other)return Reward::unknown;
    return Reward::other;
}
struct Sample {
    uint32_t id;
    Kind kind;
    int state;
    bool eligible;
    double x,y,z;
    std::wstring key;
};
struct Batch {
    uint64_t scope=0;
    std::vector<Object> items;
};
// A placement can be represented by multiple actors while streaming. An opening
// copy vetoes its idle twins. Never carry a decision over to another frame.
template<class Query>
Batch project(uint64_t scope,const flat::OverlayCamera& cam,float width,float height,
              const std::vector<Sample>& samples,const Plans& fixed,const Plans& random,Query query){
    if(!scope || !cam.valid)return {};
    struct Group {const Sample* first=nullptr;bool conflict=false,blocked=false;};
    std::map<std::wstring,Group> groups;
    Batch batch{scope,{}};
    for(auto& a:samples){
        if(!a.id)continue;
        if(a.kind==Kind::root || a.kind==Kind::flower){
            if(a.state!=0 || !a.eligible)continue;
            float x=0,y=0,d=0;
            if(std::abs(a.z-cam.z)>1500 ||
               !flat::ProjectWorldToScreen(cam,a.x,a.y,a.z+90,width,height,x,y,d) ||
               !(x>=0 && x<=width && y>=0 && y<=height && d<=12000))continue;
            batch.items.push_back({a.id,a.kind,Reward::unknown,State::available,x/width,y/height,int32_t(std::lround(d/100))});
            continue;
        }
        if(a.key.empty())continue;
        auto& g=groups[a.key];
        if(a.state!=0)g.blocked=true;
        if(!a.eligible)continue;
        if(g.first)g.conflict=true;
        else g.first=&a;
    }
    for(auto& [key,g]:groups){
        if(!g.first || g.conflict || g.blocked)continue;
        auto& a=*g.first;
        float x=0,y=0,d=0;
        if(std::abs(a.z-cam.z)>1200 ||
           !flat::ProjectWorldToScreen(cam,a.x,a.y,a.z+75,width,height,x,y,d) ||
           !(x>=0 && x<=width && y>=0 && y<=height && d<=7500))continue;
        auto kind=a.kind;
        Reward reward=Reward::unknown;
        auto match=[&](const Plans& plans)->const Plan*{
            auto it=plans.find(key);
            return it==plans.end()?nullptr:&it->second;
        };
        auto p=match(fixed);
        if(!p)p=match(random);
        // Contact pickups and other examine actors include ordinary resources
        // and story objects. Only track them with a matching medal placement.
        const bool extra=kind==Kind::pickup || kind==Kind::searchable;
        if(extra && (!p || std::find(p->outcomes.begin(),p->outcomes.end(),Reward::medal)==p->outcomes.end()))continue;
        if(p && p->slots && (extra || (p->kind==Kind::pot)==(kind==Kind::pot))){
            if(!extra)kind=p->kind;
            auto check=query(key,p->random);
            if(check.taken)continue;
            reward=decide(*p,check);
        }
        if(reward!=Reward::other)
            batch.items.push_back({a.id,kind,reward,State::available,x/width,y/height,int32_t(std::lround(d/100))});
    }
    std::sort(batch.items.begin(),batch.items.end(),[](auto& a,auto& b){
        auto rank=[](const Object& o){
            if(o.reward==Reward::medal)return 0;
            if(o.kind==Kind::root || o.kind==Kind::flower)return 1;
            return 2;
        };
        if(rank(a)!=rank(b))return rank(a)<rank(b);
        return a.meters!=b.meters?a.meters<b.meters:a.id<b.id;
    });
    if(batch.items.size()>128)batch.items.resize(128);
    return batch;
}
}
