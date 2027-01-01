#pragma once
#include "trail_work.hpp"

namespace hud {
// The local editor offers only the current generation's obtainable talents.
// It never runs the general route planner or changes the tracked goal.
struct InheritanceMenu {
    struct Item {
        std::wstring key;
        std::wstring source;
        bool conditional=false;
    };
    std::vector<Item> options;
    bool caught=false,existing=false;
    static void reveal(Trail& route,const Book& book,const Snapshot& snap,
                       const std::vector<Trail::Status>& state,int index){
        if(!state[index].covered)return;
        for(int p=route.nodes[index].parent;p>=0;p=route.nodes[p].parent)
            if(state[p].ready || state[p].candidate || state[p].covered)route.breedAgain(p,book,snap);
    }
    template<class UI>
    static InheritanceMenu choices(const UI& u,const Trail& route,const std::vector<Trail::Status>& state,
                                   const HuntAccess& access,int index){
        if(!state[index].covered || !u.frozen)return {route,u.book,u.art,state,index,&access};
        auto proposal=route;
        reveal(proposal,u.book,*u.frozen,state,index);
        auto visible=proposal.check(u.book,*u.frozen,u.pins,access,&u.art.skillCtx);
        return {proposal,u.book,u.art,visible,index,&access};
    }
    InheritanceMenu(const Trail& t,const Book& book,const Profiles& art,
                    const std::vector<Trail::Status>& state,int index,const HuntAccess* access=nullptr){
        if(index<0 || index>=int(t.nodes.size()) || state.size()!=t.nodes.size())return;
        auto& n=t.nodes[index];auto& st=state[index];
        std::map<std::wstring,size_t> seen;
        std::map<std::wstring,int> paid;
        auto add=[&](const std::wstring& key,const std::wstring& label,bool conditional=false){
            auto [it,fresh]=seen.try_emplace(key,options.size());
            if(fresh)options.push_back({key,label,conditional});
            else{
                auto& item=options[it->second];
                item.conditional&=conditional;
                if(item.source!=label)item.source+=L" ＋ "+label;
            }
        };
        auto individual=[&](const Individual& unit){
            for(const auto& s:unit.skills){
                auto label=book.name(unit.species)+(s.sp<0?L" · 投入未登记":L" "+std::to_wstring(s.sp)+L" SP");
                add(s.name,label);
                if(s.sp>=0)paid[s.name]+=s.sp;
            }
        };
        existing=st.ready || st.candidate;
        if(auto unit=book.findUnit(st.source()))individual(*unit);
        if(!existing){
            const auto& ctx=art.skillCtx;
            if(n.end==index+1){
                caught=!st.place.empty();
                if(caught)for(auto& [k,r]:ctx.talents)if(Trail::randomSource(ctx,n.id,k)){
                    if(access?access->placeFor(n.id,{k}).empty():!WildSkill::possible(n.id,k,st.place))continue;
                    auto areas=WildSkill::regions(n.id,k);
                    add(k,areas.empty()?L"随机携带 · 抓到后核对":std::wstring(areas)+L" · 随机携带",true);
                }
            }else{
                int parents=0;
                for(int c=index+1;c<n.end;c=t.nodes[c].end)++parents;
                if(parents==2){
                    for(int c=index+1;c<n.end;c=t.nodes[c].end){
                        const auto& child=t.nodes[c];
                        if(auto parent=book.findUnit(state[c].source()))individual(*parent);
                        else{
                            for(const auto& k:child.keep)add(k,book.name(child.id)+
                                (state[c].unresolved.contains(k)?L" · 来源未确认":L" · 计划传入"),state[c].unresolved.contains(k));
                            if(!state[c].ready && !state[c].place.empty() && art.innateSkill.contains(child.id)){
                                auto& key=art.innateSkill.at(child.id);
                                if(std::find(child.keep.begin(),child.keep.end(),key)==child.keep.end())
                                    add(key,book.name(child.id)+L" · 捕获自带");
                            }
                        }
                    }
                    // Only the parents' talents count. Neither a talent the
                    // child is born with nor a new evolution can evolve here.
                    const auto inputs=seen;
                    for(auto& [key,r]:ctx.talents)if(!r.inputs.empty() && !inputs.contains(key)){
                        int present=0;
                        for(auto& input:r.inputs)if(inputs.contains(input))++present;
                        if(present<(r.optionalPair()?2:int(r.inputs.size())) ||
                           (r.kind==SkillNode::requiredPair && !inputs.contains(r.inputs.front())))continue;
                        if(r.inputs.size()==1 && r.requiredSp>0){
                            const auto& base=r.inputs.front();
                            add(key,base+L" · 已知 "+std::to_wstring(paid[base])+L"/"+
                                std::to_wstring(r.requiredSp)+L" SP",paid[base]<r.requiredSp);
                        }else if(r.inputs.size()>1)add(key,L"前置技能需点满 · 查看技能条件",true);
                    }
                }
            }
            if(art.innateSkill.contains(n.id))add(art.innateSkill.at(n.id),L"本种固有");
        }
        for(auto& k:n.keep)if(!seen.contains(k))add(k,L"原计划 · 来源需重新确认",true);
        auto goals=t.usefulSkills(index,art.skillCtx);
        auto rank=[&](const Item& it){
            return std::tuple(std::find(n.keep.begin(),n.keep.end(),it.key)==n.keep.end(),
                              !goals.contains(it.key),it.conditional);
        };
        std::stable_sort(options.begin(),options.end(),[&](auto& a,auto& b){return rank(a)<rank(b);});
    }
    bool includes(const std::wstring& key)const{
        return std::any_of(options.begin(),options.end(),[&](auto& o){return o.key==key;});
    }
};
}
