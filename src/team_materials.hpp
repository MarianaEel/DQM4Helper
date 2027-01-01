#pragma once
#include "team_forge.hpp"

namespace hud {
// A planning aid for the twelve target trees. Each unfinished goal gets at
// most one concrete starting point. A donor may pass several trees to one
// child. Copies and unspent points cannot be spent across different children.
struct TeamMaterials {
    struct Task {
        enum State { untracked, learned, invest, verify, inherent, donor, precursor, contested } state=untracked;
        std::vector<std::wstring> chain;
        TeamForge::Part source;
        bool onParent=false;
        bool supplied()const{return state==donor || state==precursor;}
        bool native()const{return state==inherent;}
        std::wstring label(const Book& book,const TeamBuild::Slot& s,const TeamProgress::Member& m,int k)const{
            switch(state){
            case learned:return L"已达标 · "+std::to_wstring(m.paid[k])+L" SP";
            case invest:{
                if(m.spare<0)return L"余点待核对";
                const auto step=TeamProgress::pointsPlan(s,m)[k];
                if(!step.later)return L"可投 "+std::to_wstring(step.now)+L" SP";
                auto paid=step.now?L"可投 "+std::to_wstring(step.now)+L" · ":std::wstring{};
                return paid+L"再攒 "+std::to_wstring(step.later)+L" SP";
            }
            case verify:return L"已带 · 点数待核对";
            case inherent:return L"底板固有 · 选留";
            case donor:
                if(auto v=book.findUnit(source.first))return L"可传 · "+book.name(v->species)+L" #"+std::to_wstring(source.first);
                return L"携带者待核对";
            case precursor:return source.onBody?L"底板已有 · "+source.key:source.key+L" · "+TeamForge::action(source);
            case contested:return L"来源共用 · 另备一份";
            default:return L"查找来源";
            }
        }
    };
    std::array<std::array<Task,3>,4> rows{};
    int direct=0,precursors=0,first=-1;
    using Excluded=std::map<uint32_t,Species>;
    Excluded claimed;
    int fixedRow=-1;
    Excluded fixedStock;
    std::map<uint32_t,int> directRows;
    int assignedTo(const TeamProgress& progress,uint32_t uid)const{
        if(!uid)return -1;
        for(int i=0;i<4;++i)if(progress.members[i].uid==uid)return i;
        if(fixedStock.contains(uid))return fixedRow;
        for(int i=0;i<4;++i)for(auto& task:rows[i])
            if(task.supplied() && (task.source.first==uid || task.source.other==uid))return i;
        return -1;
    }
    static bool find(const Book& b,const SkillContext& ctx,const TeamStock& taken,
                     std::vector<std::wstring>& path,Task& best,uint32_t body=0){
        if(path.size()>8 || !ctx.talents.contains(path.back()))return false;
        const auto& node=ctx.talents.at(path.back());
        bool found=false;
        auto rank=[](size_t depth,const TeamForge::Part& candidate){
            return std::tuple{candidate.onBody,depth,!candidate.enough(),!candidate.known,candidate.gap(),candidate.first};
        };
        for(auto& key:node.inputs){
            if(!ctx.talents.contains(key) || std::find(path.begin(),path.end(),key)!=path.end())continue;
            path.push_back(key);
            int need=node.requiredSp?node.requiredSp:ctx.talents.at(key).maxSp;
            auto next=TeamForge::candidates(b,taken,key,need,node.kind==SkillNode::evolve,body);
            const bool donorAvailable=next.usable();
            if(donorAvailable || next.onBody){
                if(!best.source.first || rank(path.size(),next)<rank(best.chain.size(),best.source)){
                    best.source=std::move(next);best.chain=path;best.state=Task::precursor;
                }
                found=true;
            }
            if(!donorAvailable && find(b,ctx,taken,path,best,body))found=true;
            path.pop_back();
        }
        return found;
    }
    Excluded excluding(const TeamBuild& team,const TeamProgress& progress,int row,int k)const{
        auto taken=progress.teammates(team,-1);taken.insert(claimed.begin(),claimed.end());
        if(fixedRow!=row)taken.insert(fixedStock.begin(),fixedStock.end());
        auto& task=rows[row][k];
        if(task.supplied() && !task.source.onBody){taken.erase(task.source.first);taken.erase(task.source.other);}
        return taken;
    }
    void calculate(const TeamBuild& team,const TeamProgress& progress,const Book& b,const Profiles& art,
                   int owner=-1,Excluded assigned={}){
        *this={};fixedRow=owner;fixedStock=std::move(assigned);
        const TeamStock held(b,progress.teammates(team,-1));
        auto taken=held;
        auto remaining=taken;
        for(auto [id,species]:fixedStock)if(auto v=b.findUnit(id);v && v->species==species)remaining.take(*v);
        auto stock=[&](int row)->const TeamStock&{return row==fixedRow? taken:remaining;};
        auto claim=[&](Task& t){
            if(t.source.onBody)return;
            for(auto id:{t.source.first,t.source.other})if(auto v=b.findUnit(id)){
                taken.take(*v);remaining.take(*v);claimed[id]=v->species;
            }
        };
        for(int k=0;k<3;++k)for(int i=0;i<4;++i){
            auto& s=team.slots[i];auto& m=progress.members[i];auto& t=rows[i][k];
            auto& key=s.trees[k];t.chain={key};
            if(m.has[k]){
                t.state=m.paid[k]<0?Task::verify:m.paid[k]>=s.threshold(k)?Task::learned:Task::invest;
                continue;
            }
            if(art.innateSkill.contains(s.species) && art.innateSkill.at(s.species)==key){t.state=Task::inherent;continue;}
        }
        auto bind=[&](int row,const Individual& v,bool parent){
            if(v.locked() || stock(row).taken.contains(v.uid) || !v.synced || !v.uid)return;
            for(int k=0;k<3;++k){
                auto& t=rows[row][k];const auto& key=team.slots[row].trees[k];
                if(t.state!=Task::untracked || !v.hasSkill(key))continue;
                t.state=Task::donor;t.onParent=parent;t.source={};t.source.key=key;t.source.first=v.uid;
                t.source.paid=std::max(0,v.skillSp(key));t.source.known=v.skillSp(key)>=0;
                t.source.spare=v.unspentSp;t.source.eligible=1;
                directRows[v.uid]=row;claim(t);++direct;
            }
        };
        // A parent allocated to this very goal is already doing the job.
        // Reserve it for all of the child's matching trees before looking
        // for generic donors or reconstructing prerequisites from scratch.
        const auto snap=TeamStock::snapshot(b);
        std::map<Species,int> promoted;
        for(auto [id,goal]:b.plan.upgrades)if(auto v=b.findUnit(id))++promoted[v->species];
        for(int i=0;i<4;++i){
            const auto& slot=team.slots[i];
            if(!b.hasProfile() || b.waitingForSave || !b.entries.contains(slot.species))continue;
            for(const auto& step:b.plan.actions)if(step.goal==slot.species && step.result==slot.species){
                for(auto id:step.uid)if(auto v=b.findUnit(id);v && v->synced && !v->locked() &&
                    snap.lookup(v->species).owned.value_or(0)>b.reserveCount(v->species))bind(i,*v,true);
                break;
            }
            const auto& recipes=b.entries.at(slot.species).recipes;
            auto desired=slot.skills();
            const Individual* best=nullptr;int high=0;
            for(auto& v:b.units){
                const auto& available=stock(i);
                if(v.party!=1 || available.taken.contains(v.uid) || available.pool.blocked.contains(v.uid) ||
                   (!v.needsConsent() && !available.free(v)))continue;
                if(v.needsConsent() && b.fillsReserve(v.species,promoted[v.species]) &&
                   (!available.pool.available.contains(v.species) || available.pool.available.at(v.species)<=0))continue;
                int score=b.upgradeValue(v,slot.species,desired,snap,b.previousCounts);
                if(score<=high)continue;
                for(size_t j=0;j<recipes.size();++j){
                    const auto& r=recipes[j];
                    if((b.chosen.contains(slot.species) && b.chosen.at(slot.species)!=j) ||
                       !r.condition.empty() || r.parents.size()>2)continue;
                    if(std::find(r.parents.begin(),r.parents.end(),v.species)==r.parents.end())continue;
                    high=score;best=&v;break;
                }
            }
            if(best){
                bind(i,*best,true);
                if(best->needsConsent() && taken.taken.contains(best->uid)){
                    auto id=best->species;
                    if(b.fillsReserve(id,promoted[id])){--taken.pool.available[id];--remaining.pool.available[id];}
                    ++promoted[id];
                }
            }
        }
        for(int k=0;k<3;++k)for(int i=0;i<4;++i){
            auto& s=team.slots[i];auto& t=rows[i][k];
            if(t.state!=Task::untracked)continue;
            auto& key=s.trees[k];
            auto carrier=TeamForge::candidates(b,stock(i),key,0,false,0,&s.trees);
            if(carrier.usable())bind(i,*b.findUnit(carrier.first),false);
            else if(carrier.first){
                t.source=carrier;
                if(directRows.contains(carrier.first) || (!claimed.empty() && TeamForge::candidates(b,held,key,0).usable()))
                    t.state=Task::contested;
            }
        }
        for(int k=0;k<3;++k)for(int i=0;i<4;++i){
            auto& t=rows[i][k];
            if(t.state!=Task::untracked && t.state!=Task::contested)continue;
            auto path=t.chain;
            Task alternative;
            if(find(b,art.skillCtx,stock(i),path,alternative,progress.members[i].uid)){
                t=std::move(alternative);claim(t);++precursors;
            }
            else if(!claimed.empty()){
                Task alternate;
                if(find(b,art.skillCtx,held,path,alternate))t.state=Task::contested;
            }
        }
        auto priority=[&](int index){
            int i=index/3,k=index%3;
            auto& t=rows[i][k];auto& m=progress.members[i];auto& s=team.slots[i];
            int gap=m.paid[k]>=0?s.threshold(k)-m.paid[k]:t.supplied()?t.source.gap():0;
            int value=t.state==Task::learned?30:
                      t.state==Task::invest && TeamProgress::pointsPlan(s,m)[k].now>0?0:
                      t.state==Task::donor && (m.uid || t.onParent)?1:
                      t.state==Task::invest?2:
                      t.source.onBody?6:
                      t.state==Task::precursor && t.source.enough()?3:
                      t.state==Task::precursor && t.source.known && t.source.spare>=gap?3:
                      t.state==Task::precursor && t.source.known?4:
                      t.state==Task::donor?5:t.state==Task::precursor?6:7;
            return std::tuple{value==30,!team.starts(i),value,k!=0,!m.uid,gap,k,i};
        };
        for(int j=0;j<12;++j)if(rows[j/3][j%3].state!=Task::learned && (first<0 || priority(j)<priority(first)))first=j;
    }
};
}
