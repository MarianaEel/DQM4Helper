#pragma once

namespace hud {
// Returning to a parent species is a finite sequence of talent upgrades, not a
// recursive species recipe. Every pairing consumes a new, distinct partner.
inline bool Trail::practicePlan(const Book& book,const Snapshot& snap,const field::Pins& pins,
                                const SkillContext& ctx,const HuntAccess& access,Species root,
                                const std::vector<std::wstring>& wanted,bool twins,uint32_t selected){
    if(wanted.empty() || wanted.size()>3 || book.waitingForSave || !book.entries.contains(root) ||
       (pins.counts.contains(root) && pins.counts.at(root)>1))return false;
    auto target=innateEvolution(root,wanted,ctx);
    // A named, synced body can continue a build with inherited talents
    // even if this species has no innate evolution in the requested set.
    if(target.empty() && !selected)return false;
    const auto innate=target.empty()?std::wstring{}:ctx.talents.at(target).inputs.front();
    using Levels=std::array<int,3>;
    std::array<std::vector<std::wstring>,3> chain;
    Levels goal{};
    for(size_t j=0;j<wanted.size();++j){
        auto& keys=chain[j];
        keys.push_back(wanted[j]);
        for(;;){
            auto it=ctx.talents.find(keys.back());
            if(it==ctx.talents.end() || it->second.inputs.size()!=1 || it->second.requiredSp<=0)break;
            const auto& key=it->second.inputs.front();
            if(std::find(keys.begin(),keys.end(),key)!=keys.end())return false;
            keys.push_back(key);
        }
        std::reverse(keys.begin(),keys.end());goal[j]=int(keys.size())-1;
    }
    struct Source {
        const Individual* unit;
        Species id;
        Levels level{};
    };
    Supply supply(book,snap,pins,root,true);
    std::vector<Source> sources;
    auto addSource=[&](const Individual* u){
        Source s{u,u?u->species:root};
        bool useful=false;
        for(size_t j=0;j<wanted.size();++j){
            s.level[j]=-1;
            for(int k=0;k<=goal[j];++k)if(u?u->hasSkill(chain[j][k]):chain[j][k]==innate){
                s.level[j]=k;useful=true;
            }
        }
        if(useful || (u && ((selected && u->uid==selected) || (u->party==3 && u->level>=10))))sources.push_back(s);
    };
    if(book.hasProfile())for(auto& u:book.units)
        if(u.synced && u.uid && book.entries.contains(u.species) && !book.precious(u.species) &&
           ((supply.usable(u) && supply.available[u.species]>0) ||
            (u.species==root && u.needsConsent() && u.uid && !supply.blocked.contains(u.uid) &&
             snap.lookup(root).owned.value_or(0)>(book.reserves.contains(root)?book.reserves.at(root):0))))addSource(&u);
    if(!innate.empty() && !access.estimated && access.places.contains(root) && !book.precious(root))addSource(nullptr);

    // Each path is a spine of at most three pairings for three requested
    // talents. Keep several choices per set of tiers so that one early choice
    // cannot reserve every later donor. Forecasting never invents future SP.
    struct Path {
        std::array<int,4> used{};
        std::array<Levels,4> tiers{};
        int hunts=0,bench=0,training=0,first=0,peak=0;
        auto cost()const{return std::tie(hunts,training,peak,first,bench);}
    };
    auto stockCost=[](Path& p,const Source& s){
        if(!s.unit)++p.hunts;
        else{
            if(s.unit->party==2)++p.bench;
            p.training+=s.unit->level<0?2:std::max(0,10-s.unit->level);
        }
    };
    std::vector<Path> active;
    for(int k=0;k<int(sources.size());++k)if(sources[k].id==root){
        if(selected && (!sources[k].unit || sources[k].unit->uid!=selected))continue;
        Path p;p.used[0]=k;p.tiers[0]=sources[k].level;stockCost(p,sources[k]);
        if(p.tiers[0]!=goal)active.push_back(p);
    }
    for(int step=1;!active.empty() && step<=3;++step){
        std::map<Levels,std::vector<Path>> next;
        for(const auto& original:active)for(int k=0;k<int(sources.size());++k){
            const auto& mate=sources[k];
            if(step==1 && twins && mate.id!=root)continue;
            if(mate.unit){
                int count=0;bool taken=false;
                for(int j=0;j<step;++j){
                    auto& prev=sources[original.used[j]];
                    if(prev.unit && !prev.unit->needsConsent() && prev.id==mate.id)++count;
                    if(prev.unit && prev.unit->uid==mate.unit->uid)taken=true;
                }
                if(taken || (!mate.unit->needsConsent() && count>=supply.available[mate.id]))continue;
            }
            Path p=original;
            const auto& prev=p.tiers[step-1];auto& result=p.tiers[step];
            const auto* left=step==1?sources[p.used[0]].unit:nullptr;
            int onlyA=0,onlyB=0,shared=0;
            bool contributes=false;
            for(size_t j=0;j<wanted.size();++j){
                const int a=prev[j],b=mate.level[j],input=std::max(a,b);
                result[j]=input;
                if(input<0)continue;
                if(b>a || (b==a && b<goal[j]))contributes=true;
                if(input==goal[j])continue;
                result[j]=input+1;
                const auto& key=chain[j][input];
                int gap=ctx.talents.at(chain[j][input+1]).requiredSp;
                if(a==input && left)gap-=std::max(0,left->skillSp(key));
                if(b==input && mate.unit)gap-=std::max(0,mate.unit->skillSp(key));
                (a==b?shared:a>b?onlyA:onlyB)+=std::max(0,gap);
            }
            if(result==prev)continue;
            // The previous generation can evolve on its own. A spare partner
            // still works but prefer a donor that supplies a useful tier.
            if(!contributes)++p.training;
            // Reserve a parent's free points for its exclusive skills first.
            ParentPoints points(left?left->unspentSp:0,mate.unit?mate.unit->unspentSp:0);
            points.spend(onlyA,1);points.spend(onlyB,2);points.spend(shared,3);
            int gap=points.total();p.peak=std::max(p.peak,points.peak());
            if(step==1)p.first=gap;
            p.training+=gap;p.used[step]=k;stockCost(p,mate);
            auto& group=next[result];
            auto where=std::upper_bound(group.begin(),group.end(),p,[](auto& a,auto& b){return a.cost()<b.cost();});
            if(where!=group.end() || group.size()<8)group.insert(where,p);
            if(group.size()>8)group.pop_back();
        }
        for(auto& p:next[goal]){
            Trail route;route.estimated=access.estimated;
            auto leaf=[&](const Source& src,int parent,const std::vector<std::wstring>& keep){
                auto& n=route.nodes.emplace_back();n.id=src.id;n.parent=parent;n.keep=keep;
                n.end=int(route.nodes.size());n.depth=route.nodes[parent].depth+1;
                if(src.unit){
                    if(selected && selected==src.unit->uid)n.choose(*src.unit);
                    else{n.preferred=src.unit->uid;n.note=L"使用牧场个体";}
                }
                else{n.note=L"可捕获";n.place=access.places.at(root);}
            };
            auto buildStep=[&](auto&& self,int i,int parent,const std::vector<std::wstring>& keep)->void{
                if(!i){leaf(sources[p.used[0]],parent,keep);return;}
                const int pos=int(route.nodes.size());
                auto& n=route.nodes.emplace_back();n.id=root;n.parent=parent;n.depth=step-i;
                n.keep=keep;n.note=L"技能配种 · 选回亲本";
                std::vector<std::wstring> a,b;
                auto& mate=sources[p.used[i]];
                for(size_t j=0;j<wanted.size();++j){
                    int level=p.tiers[i][j];
                    if(level<0 || std::find(keep.begin(),keep.end(),chain[j][level])==keep.end())continue;
                    int x=p.tiers[i-1][j],y=mate.level[j];
                    if(x>=y)a.push_back(chain[j][x]);
                    if(y>x || (y==x && y<level))b.push_back(chain[j][y]);
                }
                self(self,i-1,pos,a);leaf(mate,pos,b);route.nodes[pos].end=int(route.nodes.size());
            };
            buildStep(buildStep,step,-1,wanted);
            auto state=route.check(book,snap,pins,access,&ctx);
            if(state[0].ready || std::any_of(state.begin(),state.end(),[](auto& s){return s.invalid || s.unverified;}))continue;
            if(selected && std::none_of(state.begin(),state.end(),[&](auto& s){return s.uid==selected;}))continue;
            bool complete=true;
            for(size_t i=0;i<state.size();++i)if(!state[i].covered && route.nodes[i].end==int(i)+1 &&
                !state[i].candidate && !state[i].ready && !state[i].catchable())complete=false;
            if(!complete)continue;
            *this=std::move(route);return true;
        }
        active.clear();
        for(auto& [stage,group]:next)if(stage!=goal)active.insert(active.end(),group.begin(),group.end());
    }
    return false;
}
}
