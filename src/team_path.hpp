#pragma once
#include "team_materials.hpp"
#include "trail_work.hpp"

namespace hud {
// The BD page and the steps page are two views of one concrete route.
// Reuse the tree's checks, including point splits, instead of guessing
// which of the 12 skill suggestions can actually be used in this pair.
struct TeamPath {
    struct Step {
        TrailWork::Kind kind=TrailWork::verify;
        int node=0,points=-1,source=-1;
        std::wstring title,detail,path;
        bool ready=false,training=false;
    };
    struct Transfer {
        uint32_t uid=0;
        std::wstring tree;
        bool exact(const std::wstring& key)const{return uid && tree==key;}
    };
    int row=-1;
    uint64_t revision=0,pin=0;
    bool fixed=false;
    Trail route;
    std::vector<Trail::Status> states;
    TrailWork work;
    std::vector<Step> steps;
    std::array<Transfer,3> carried{};
    uint32_t current=0;
    int parent=-1;
    std::wstring pending;
    int pendingNode=-1;
    bool done=false,continuing=false,missingMate=false,comparison=false;
    static bool matches(const Trail& t,const TeamBuild::Slot& slot){
        if(t.nodes.empty() || t.team.carrier || t.nodes.front().id!=slot.species ||
           (t.team.size && t.team.size!=slot.size))return false;
        auto& goals=t.nodes.front().keep;
        return goals.size()==slot.trees.size() && std::is_permutation(goals.begin(),goals.end(),slot.trees.begin());
    }
    static std::wstring num(int v){return std::to_wstring(v);}
    void readParents(const Book& b,const TeamBuild::Slot& slot,const TeamProgress::Member& m){
        current=m.uid;
        if(route.nodes.empty() || states[0].ready || missingMate)return;
        int high=0;
        for(int i=1;i<route.nodes.front().end;i=route.nodes[i].end){
            const auto& st=states[i];
            const auto* unit=st.uid && st.ready?b.findUnit(st.uid):nullptr;
            if(!unit || !unit->synced || unit->locked() || st.covered){
                if(pending.empty() && !st.covered){pending=b.name(route.nodes[i].id);pendingNode=i;}
                continue;
            }
            int score=unit->party==1?3:0;
            for(auto& h:TrailWork::handoffs(route,states,i,unit)){
                for(int k=0;k<3;++k)if(slot.trees[k]==h.goal){
                    if(!carried[k].uid || h.goal==h.tree)carried[k]={unit->uid,h.tree};
                    score+=h.goal==h.tree?10:1;
                }
            }
            if(!m.uid && score>high){parent=i;current=unit->uid;high=score;}
        }
    }
    void readSteps(const Book& b,const TeamBuild::Slot& slot,const TeamProgress::Member& m,const HuntAccess& access){
        done=m.trained==3;
        if(done)return;
        // A recipe to make another body is still accessible via the full
        // tree. Don't send the player back for consumed parents merely
        // because a partner for the remaining talent is unavailable.
        if(missingMate){
            const auto* v=b.findUnit(m.uid);
            for(int k=0;k<3;++k)if(!m.has[k]){
                auto& step=steps.emplace_back();step.source=k;
                step.title=L"给 "+b.name(slot.species)+L" #"+std::to_wstring(m.uid)+L" 补 "+slot.trees[k];
                step.detail=v && v->locked()?L"此个体已保留，先查看技能来源":
                    L"尚未配齐可用双亲，点此查技能来源和前置条件";
            }
            return;
        }
        // On a finished body the tree checks one core move. The build
        // also has two independent targets and a single shared SP pool.
        if(m.uid && m.learned==3){
            const auto spend=TeamProgress::pointsPlan(slot,m);
            for(int k=0;k<3;++k){
                if(m.paid[k]>=slot.threshold(k))continue;
                Step step;step.points=k;
                step.title=slot.trees[k]+L"  ·  "+(m.paid[k]<0?std::wstring(L"核对投入点数"):
                    num(m.paid[k])+L" / "+num(slot.threshold(k))+L" SP");
                step.detail=b.name(slot.species)+L" #"+std::to_wstring(m.uid);
                if(m.paid[k]>=0){
                    auto& inv=spend[k];
                    step.kind=TrailWork::invest;
                    step.detail+=L"  ·  再投 "+num(inv.due)+L" SP";
                    if(m.spare<0)step.detail+=L"  ·  核对余点";
                    else if(inv.later){step.detail+=L"  ·  再攒 "+num(inv.later)+L" SP";step.training=true;}
                    else{step.detail+=L"  ·  现在可点";step.ready=true;}
                }
                steps.push_back(std::move(step));
            }
            return;
        }
        for(auto& task:work.tasks){
            Step step;step.kind=task.kind;step.node=task.node;
            step.title=task.title;step.detail=task.detail;
            step.path=TrailWork::purpose(b,route,step.node,7);
            if(task.kind==TrailWork::breed){
                auto pair=TrailWork::pairing(b,route,states,task.node,true);
                if(!pair.empty())step.title=pair;
                step.ready=access.breeding && !access.estimated && !states[task.node].invalid &&
                    !states[task.node].unverified && route.livePair(task.node,states);
                if(route.nodes[task.node].practice())
                    step.detail=L"子代选回 "+b.name(route.nodes[task.node].id)+L"  ·  "+step.detail;
                if(!access.breeding || access.estimated)step.detail=L"核对配种解锁和游戏进度  ·  "+step.detail;
            }else if(task.kind==TrailWork::invest){
                step.ready=task.toEarn==0;step.training=task.toEarn>0;
            }else if(!task.node && !task.missingSkill.empty()){
                auto key=std::find(slot.trees.begin(),slot.trees.end(),task.missingSkill);
                if(key!=slot.trees.end()){
                    step.source=int(key-slot.trees.begin());
                    step.title=L"为"+b.name(slot.species)+L"找「"+*key+L"」";
                    step.detail=L"当前配方还没接上这棵技能树，先核对来源再合成";
                }
            }
            steps.push_back(std::move(step));
        }
        // Resolve a missing final talent before recommending the player
        // spend material for a body-only recipe. Keep the other tasks visible.
        std::stable_partition(steps.begin(),steps.end(),[](auto& step){return step.source>=0;});
        if(steps.empty() && !route.nodes.empty()){
            Step review;
            review.title=L"核对 "+b.name(slot.species)+L" 的体型和技能";
            review.detail=L"以牧场已同步的个体为准";
            steps.push_back(std::move(review));
        }
    }
    void compute(const Book& b,const Profiles& art,const Snapshot& snap,const field::Pins& pins,
                 const HuntAccess& access,const TeamBuild::Slot& slot,const TeamProgress::Member& m){
        states=route.check(b,snap,pins,access,&art.skillCtx);
        if(states.empty())return;
        if(m.uid && m.learned<3 && !route.nodes[0].remakeCount && !route.nodes[0].specified()){
            continuing=route.nodes.front().practice() &&
                std::any_of(states.begin()+1,states.end(),[&](auto& st){return st.ready && st.uid==m.uid;});
            missingMate=!continuing;
        }
        work.refresh(b,art,route,states,access);
        readParents(b,slot,m);
        readSteps(b,slot,m,access);
    }
};
}
