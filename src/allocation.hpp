#pragma once
#include "ranch.hpp"
#include "parent_points.hpp"
#include <tuple>

namespace hud {
using ParentStock = std::map<Species,std::map<Species,int>>;

struct SkillPick {
    Species species,goal;
    uint32_t uid;
    int sp, count;
    bool parent, shared=false;
};
struct SkillSupply {
    int missing=0, expanded=0, onTarget=0, innate=0;
    std::vector<SkillPick> picks;
    int confirmed()const{
        return int(std::count_if(picks.begin(),picks.end(),[](const auto& p){return p.uid!=0;}));
    }
    int pending()const{
        int n=0;
        for(const auto& pick:picks)if(!pick.uid)n+=pick.count;
        return n;
    }
};
struct SkillRoute {
    std::map<std::wstring,SkillSupply> sources;
    std::vector<std::wstring> steps;
    int requested=0;
    std::wstring nextTraining;
    struct Joint {
        std::wstring input;
        int total=0,goal=0;
        std::array<uint32_t,2> uid{};
        std::array<int,2> target{};
        bool known=false;
        int gap()const{return std::max(0,goal-total);}
        std::wstring progress()const{
            return L"双亲 "+std::to_wstring(total)+L"/"+std::to_wstring(goal)+L" SP"+
                (gap()?L" · 差 "+std::to_wstring(gap()):L" · 已够");
        }
    };
    std::map<std::wstring,Joint> joint;
    std::wstring summary()const{
        int ready=0,pending=0,missing=0,innate=0;
        for(const auto& [key,row]:sources){
            ready+=row.confirmed()+row.onTarget;innate+=row.innate;
            pending+=row.pending();
            missing+=row.missing;
        }
        if(innate)return L"目标自带 "+std::to_wstring(innate)+L"   待核 "+std::to_wstring(pending)+L"   还缺 "+std::to_wstring(missing);
        return L"已确认 "+std::to_wstring(ready)+L"    未确认 "+std::to_wstring(pending)+L"    还缺 "+std::to_wstring(missing);
    }
};

// Select the actual copies that fulfil a loadout before spending any parents.
// Skills on separate individuals never count as one completed build.
struct TargetRoster {
    struct Status {
        int complete=0, unlocked=0;
        uint32_t nextUid=0;
        std::wstring nextSkill;
        std::map<std::wstring,int> learned;
    };
    std::map<Species,Status> bySpecies;
    std::set<uint32_t> retained;
    static bool protectedUnit(const Individual& u){return u.protectedParent();}
    TargetRoster(const RanchProfile& ranch,const Snapshot& s,const field::Pins& pins){
        if(!ranch.hasProfile() || ranch.waitingForSave)return;
        std::map<Species,std::vector<const Individual*>> targets;
        for(const auto& u:ranch.units)if(u.uid && pins.counts.contains(u.species) &&
                pins.monsterSkills.contains(u.species) && s.lookup(u.species).owned.value_or(0)>0)
            targets[u.species].push_back(&u);
        for(auto& [id,candidates]:targets){
            const auto& skills=pins.monsterSkills.at(id);
            if(skills.empty())continue;
            auto score=[&](const Individual* u){
                int n=0;
                for(const auto& key:skills)if(u->hasSkill(key))++n;
                return std::tuple{n==int(skills.size()),protectedUnit(*u),n};
            };
            std::stable_sort(candidates.begin(),candidates.end(),[&](auto a,auto b){return score(a)>score(b);});
            int left=std::min(pins.counts.at(id),s.lookup(id).owned.value_or(0));
            auto& row=bySpecies[id];
            for(auto u:candidates){
                if(left<=0)break;
                if(!retained.insert(u->uid).second)continue;
                --left;
                if(!protectedUnit(*u))++row.unlocked;
                bool full=true;
                for(const auto& key:skills){
                    if(u->hasSkill(key)){++row.learned[key];continue;}
                    full=false;
                    if(!row.nextUid){row.nextUid=u->uid;row.nextSkill=key;}
                }
                if(full)++row.complete;
            }
        }
    }
};

struct TrainingRow {
    Species target=0;
    std::wstring title,detail,skill;
    int done=0,total=1;
    bool unknown=false;
    bool complete()const{return !unknown && done>=total;}
};

struct RouteEstimate {
    int breed=0,missing=0,skills=0,check=0;
    bool limited=false;
    std::wstring example;
    std::wstring summary()const{
        return L"配种 "+std::to_wstring(breed)+L" 步   缺怪 "+std::to_wstring(missing)+L"   缺技能 "+std::to_wstring(skills);
    }
};

// Monster routes already account for kept copies and breeding parents by species.
// A parent can pass multiple skills to its own target, but never lend itself to another route.
struct SkillPool {
    std::map<Species,int> free,unknown;
    ParentStock parents;
    const TargetRoster& roster;
    std::map<std::wstring,std::vector<const Individual*>> carriers;
    std::set<uint32_t> taken,parentUnits;
    std::map<uint32_t,Species> ownerGoal;
    std::map<uint32_t,std::set<std::wstring>> usedSkills;

    SkillPool(const RanchProfile& ranch,const Snapshot& s,const TargetRoster& selected,
              const std::map<Species,int>& used,const ParentStock& parentsByGoal,
              const std::map<uint32_t,Species>& upgrades={})
              :parents(parentsByGoal),roster(selected),taken(selected.retained){
        for(const auto& [id,row]:s.inventory){
            const int n=row.owned.value_or(0);
            if(n<=0)continue;
            free[id]=std::max(0,n-(used.contains(id)?used.at(id):0));
            unknown[id]=n;
        }
        if(!ranch.hasProfile() || ranch.waitingForSave)return;
        for(const auto& u:ranch.units){
            if(!u.uid || s.lookup(u.species).owned.value_or(0)<=0)continue;
            --unknown[u.species];
            if(upgrades.contains(u.uid) && u.needsConsent() && taken.insert(u.uid).second){
                ownerGoal[u.uid]=upgrades.at(u.uid);parentUnits.insert(u.uid);
            }else if(TargetRoster::protectedUnit(u))continue;
            for(const auto& skill:u.skills)carriers[skill.name].push_back(&u);
        }
    }
    int take(Species goal,const std::wstring& key,int count,SkillSupply& supply,
             const std::set<std::wstring>& goalNeeds={},const std::map<std::wstring,int>& otherNeeds={}){
        auto& shared=parents[goal];
        auto& candidates=carriers[key];
        // Reuse an individual already assigned to the same monster goal for co-inheritance.
        if(goal){
            std::vector<const Individual*> reusable;
            for(auto u:candidates){
                auto it=ownerGoal.find(u->uid);
                if(it!=ownerGoal.end() && it->second==goal && !usedSkills[u->uid].contains(key))
                    reusable.push_back(u);
            }
            std::stable_sort(reusable.begin(),reusable.end(),[&](auto a,auto b){
                return a->skillSp(key)>b->skillSp(key);
            });
            for(auto u:reusable){
                if(!count)break;
                bool sharedSkill=!usedSkills[u->uid].empty();
                usedSkills[u->uid].insert(key);
                supply.picks.push_back({u->species,goal,u->uid,u->skillSp(key),1,parentUnits.contains(u->uid),sharedSkill});
                --count;
            }
        }
        if(!count)return 0;
        auto rank=[&](const Individual* u){
            bool isParent=shared[u->species]>0;
            int overlap=0,conflict=0;
            for(const auto& sk:u->skills){
                if(sk.name==key)continue;
                if(goal && goalNeeds.contains(sk.name))++overlap;
                else if(auto it=otherNeeds.find(sk.name);it!=otherNeeds.end() && it->second>0)++conflict;
            }
            return std::tuple{isParent,overlap,-conflict,u->skillSp(key)};
        };
        std::stable_sort(candidates.begin(),candidates.end(),[&](auto a,auto b){return rank(a)>rank(b);});
        for(auto u:candidates){
            if(!count)break;
            auto id=u->species;
            bool parent=shared[id]>0;
            if((!parent && free[id]<=0) || !taken.insert(u->uid).second)continue;
            --(parent?shared[id]:free[id]);
            if(goal)ownerGoal[u->uid]=goal;
            if(parent)parentUnits.insert(u->uid);
            usedSkills[u->uid].insert(key);
            supply.picks.push_back({id,goal,u->uid,u->skillSp(key),1,parent,false});
            --count;
        }
        return count;
    }
    int takeUnknown(Species goal,const std::vector<Species>& owners,int count,SkillSupply& supply,
                    const std::map<Species,int>& ownerDemand={}){
        std::vector<Species> ordered=owners;
        if(!ownerDemand.empty()){
            std::stable_sort(ordered.begin(),ordered.end(),[&](Species a,Species b){
                int da=ownerDemand.contains(a)?ownerDemand.at(a):0;
                int db=ownerDemand.contains(b)?ownerDemand.at(b):0;
                return da<db;
            });
        }
        for(bool parent:{true,false})for(auto id:ordered){
            if(!count)return 0;
            int& available=parent?parents[goal][id]:free[id];
            int n=std::min({count,available,unknown[id]});
            if(n<=0)continue;
            supply.picks.push_back({id,goal,0,-1,n,parent,false});
            unknown[id]-=n;available-=n;count-=n;
        }
        return count;
    }
};
}
