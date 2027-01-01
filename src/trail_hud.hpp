#pragma once
#include "surface.hpp"
#include "trail_work.hpp"

namespace hud {
// The field follows the fixed tree, including its reservations and skill plan.
// Rebuild it on roster / plan changes. A moving camera need only check nearby
// species, not allocate parents or recalculate the whole desk every frame.
struct TrailHud {
    std::vector<Trail::Status> states;
    TrailWork work;
    HuntAccess access;
    std::map<Species,int> missing;
    std::map<Species,std::wstring> skillTags;
    uint64_t revision=0,pin=0,save=0;
    bool current(const Book& book,uint64_t pinRevision)const{
        return !states.empty() && revision==book.revision && pin==pinRevision && save==book.autoSaveHash;
    }
    void refresh(const Book& book,const Profiles& art,const Trail& t,const Snapshot& snap,
                 const field::Pins& pins,HuntAccess locations,uint64_t pinRevision){
        revision=book.revision;pin=pinRevision;save=book.autoSaveHash;
        access=std::move(locations);
        states=t.check(book,snap,pins,access,&art.skillCtx);
        work.refresh(book,art,t,states,access);
        missing.clear();skillTags.clear();
        if(t.nodes.empty())return;
        for(int i=t.anchor;i<t.nodes[t.anchor].end;++i)if(states[i].catchable()){
            const auto& n=t.nodes[i];
            ++missing[n.id];
            if(!n.keep.empty()){
                auto key=TrailWork::missingWild(art,n);
                skillTags[n.id]=key.empty()?n.keep.front():key;
            }
        }
    }
    struct Card {
        const TrailHud& hud;
        const Book& book;
        const Profiles& art;
        const Trail& tree;
        const std::vector<Trail::Status>& states;
        const std::vector<Trail::Node>& nodes;
        int root,end;
        bool expanded;
        Panel p;
        std::wstring brief;
        static std::wstring num(int n){return std::to_wstring(n);}
        std::wstring name(int i)const{return book.name(nodes[i].id);}
        std::wstring who(int i)const{
            auto result=name(i);
            auto uid=states[i].source();
            if(!uid)return result;
            if(expanded)return result+L" #"+std::to_wstring(uid);
            const auto copies=book.unitsOf(nodes[i].id);
            if(copies.size()>1){
                int level=states[i].level;
                if(level>=0 && std::count_if(copies.begin(),copies.end(),[&](auto u){return u->level==level;})==1)
                    result+=L" Lv."+num(level);
                else result+=L" #"+std::to_wstring(uid);
            }
            return result;
        }
        void row(std::wstring label,std::wstring value={},Wish::Kind kind=Wish::normal,bool ready=false){
            p.rows.push_back({std::move(label),std::move(value),ready,kind});
        }
        void pair(int a,int b){
            auto both=who(a)+L" × "+who(b);
            int width=0;
            for(auto ch:both)width+=ch<128?1:2;
            if(width<=31)row(both,{},Wish::group);
            else{
                row(L"亲本一",who(a),Wish::normal,true);
                row(L"亲本二",who(b),Wish::normal,true);
            }
        }
        void check(int i,std::wstring reason,std::wstring hint=L"F10 合成树 · 查看详情"){
            p.action=L"先核对"+std::wstring(i==root?L"目标":L"材料");
            row(who(i),reason);
            p.clue=std::move(hint);
            brief=name(i)+L" · "+reason;
        }
        void level(int i,int earn=0){
            const auto& s=states[i];
            auto id=who(i);
            auto goal=id==name(i)?L"Lv."+num(s.level)+L" → "+num(s.levelGoal):L"练到 Lv."+num(s.levelGoal);
            if(earn)goal+=L" · 再攒 "+num(earn)+L" SP";
            row(id,goal);
            if(brief.empty())brief=id+L" 练到 Lv."+num(s.levelGoal);
        }
        std::wstring next(int i)const{
            if(i==root)return nodes[i].keep.empty()?L"确认子代后再配种":L"确认子代和技能后再配种";
            int parent=nodes[i].parent,a=parent+1,b=nodes[a].end;
            if(b<nodes[parent].end && nodes[b].end==nodes[parent].end){
                int other=i==a?b:a;
                if(states[other].ready)return L"下一代与"+who(other)+L"配种";
                return L"接着准备"+name(other);
            }
            return L"下一步合成"+name(parent);
        }
        void finish(){
            const auto& s=states[root];
            if(s.covered){
                p.action=s.deferred?L"先决定是否用队员":L"可跳过这条分支";
                row(name(root),s.deferred?L"等待选择":L"已有上代");
                p.clue=s.deferred?L"F10 合成树 · 选择亲本":L"F10 合成树 · 查看整条路线";
                return;
            }
            if(root){
                if(s.level<0){check(root,L"等级未知",L"确认这只亲本的等级");return;}
                if(s.level<s.levelGoal){p.action=L"培养亲本";level(root);p.clue=L"达到目标等级后再配种";return;}
                p.action=L"分支已备好";
                row(who(root),L"Lv."+num(s.level),Wish::normal,true);
                p.clue=L"可用于合成"+name(nodes[root].parent);
                return;
            }
            const auto aim=TrailWork::goal(art,tree);
            if(aim.depth!=Trail::speciesOnly && aim.sp>0){
                auto unit=book.findUnit(s.uid);
                int paid=unit?unit->skillSp(aim.tree):-1;
                if(paid<0 || (paid<aim.sp && unit->unspentSp<0)){
                    check(root,L"核对 SP",L"查看"+aim.tree+L"的投入和剩余 SP");return;
                }
                if(paid<aim.sp){
                    int add=aim.sp-paid,earn=add-unit->unspentSp;
                    p.action=earn>0?L"培养成品":L"分配技能点";
                    if(earn>0)row(who(root),L"再攒 "+num(earn)+L" SP");
                    row(aim.tree,earn>0?num(paid)+L" / "+num(aim.sp):L"+"+num(add)+L" SP",Wish::normal,earn<=0);
                    p.clue=L"达到 "+num(aim.sp)+L" SP 学会"+aim.move;
                    brief=earn>0?name(root)+L" 再攒 "+num(earn)+L" SP":aim.tree+L" 加 "+num(add)+L" SP";
                    return;
                }
            }
            p.action=L"目标已完成";
            row(who(root),aim.depth!=Trail::speciesOnly && aim.sp>0?L"已学会"+aim.move:
                    nodes[root].keep.empty()?L"已获得":L"技能已齐",Wish::normal,true);
            p.clue=L"F10 合成树 · 可取消固定";
        }
        void decide(int i){
            p.action=L"决定是否用队员";
            auto offer=[&](int j){
                row(who(j),states[j].candidate?L"出战 · 待选用":L"搭档",states[j].candidate?Wish::normal:Wish::detail);
                if(states[j].candidate && brief.empty())brief=L"确认是否用"+name(j)+L"作亲本";
            };
            if(states[i].choosePair){offer(i+1);offer(nodes[i+1].end);}
            else offer(i);
            p.clue=L"F10 合成树 → 用这只 → 保存路线";
        }
        void breed(int i,int a,int b){
            p.action=L"回牧场配种";
            pair(a,b);
            row(nodes[i].practice()?L"子代选回":L"子代选择",name(i),Wish::normal,true);
            bool first=true;
            for(const auto& key:nodes[i].keep){
                row(first?L"保留技能":L"",key,Wish::normal,true);first=false;
            }
            p.clue=next(i);
            brief=L"配种 · "+name(a)+L" × "+name(b);
        }
        void prepare(int i,int a,int b){
            const auto& s=states[i];
            if(!hud.access.breeding){check(i,L"配种未确认",L"F10 合成树 · 确认配种已解锁");return;}
            if(!s.condition.empty() && !s.plusPlan){check(i,s.condition,L"先满足配方条件再配种");return;}
            if(s.plusPlan && (s.plusPlan->phase==BreedLevels::incomplete || s.plusPlan->phase==BreedLevels::preview)){
                check(i,s.plusPlan->label(),s.plusPlan->phase==BreedLevels::preview?
                      L"未出现时，双亲练到合计 "+num(s.plusPlan->safe)+L" 级":L"核对双亲的等级和加值");return;
            }
            for(int j:{a,b})if(states[j].level<0 || !states[j].uid){
                check(j,L"等级未知",L"确认亲本是否达到 Lv."+num(states[j].levelGoal));return;
            }
            if(s.unverified || tree.limited){
                if(tree.limited){check(i,L"路线不完整",L"F10 合成树 · 重算路线");return;}
                check(i,L"核对技能来源",L"F10 合成树 · 查看技能规划");
                for(const auto& [key,idx]:s.unresolved)row(key,L"来源待确认",Wish::detail);
                return;
            }
            if(s.materials && tree.livePair(i,states)){breed(i,a,b);return;}
            std::vector<const TrailWork::Payment*> payments;
            for(const auto& pay:hud.work.payments)if(pay.node==i)payments.push_back(&pay);
            bool unknown=!s.unknownPoints.empty() || std::any_of(payments.begin(),payments.end(),[](auto pay){return !pay->certain;});
            if(unknown || (s.action==L"核对继承条件" && payments.empty())){
                p.action=unknown?L"核对亲本 SP":L"核对继承条件";
                if(unknown){
                    for(int j:{a,b}){
                        auto unit=book.findUnit(states[j].uid);
                        if(!unit)continue;
                        if(unit->unspentSp<0)row(who(j),L"余点未知");
                        for(auto& key:s.unknownPoints)if(unit->hasSkill(key) && unit->skillSp(key)<0)
                            row(who(j),key+L" 投入未知");
                    }
                }else{
                    pair(a,b);
                    for(const auto& [key,note]:s.points)row(key,note,Wish::detail);
                }
                p.clue=unknown?L"查看已投入和未分配的 SP":L"F10 合成树 · 查看技能规划";
                return;
            }
            int total=0,used=0;
            for(int j:{a,b}){
                auto it=hud.work.budgets.find(j);
                int earn=it==hud.work.budgets.end()?0:it->second.earn;
                if(it!=hud.work.budgets.end())used+=it->second.used;
                total+=earn;
                if(states[j].level<states[j].levelGoal)level(j,earn);
                else if(earn){
                    row(who(j),L"再攒 "+num(earn)+L" SP");
                    if(brief.empty())brief=who(j)+L" 再攒 "+num(earn)+L" SP";
                }
            }
            if(!p.rows.empty()){
                p.action=L"培养亲本";
                for(auto pay:payments)row(pay->skill,L"已投 "+num(pay->paid)+L" / "+num(pay->target),Wish::detail);
                if(total)p.clue=used?L"余点可补 "+num(used)+L" SP，还差 "+num(total)+L" SP":
                                      L"双亲合计还需攒 "+num(total)+L" SP";
                else if(!payments.empty())p.clue=L"等级达标后分配技能点";
                else if(s.plusPlan && s.plusPlan->phase==BreedLevels::training)p.clue=s.plusPlan->goal();
                else p.clue=L"达标后配出"+name(i);
                return;
            }
            if(!payments.empty()){
                p.action=L"分配技能点";
                for(int j:{a,b}){
                    bool first=true;
                    for(auto pay:payments)for(auto& part:pay->shares)if(part.node==j && part.used){
                        if(first){row(who(j),{},Wish::group);first=false;}
                        row(pay->skill,L"+"+num(part.used)+L" SP",Wish::allocation,true);
                        if(brief.empty())brief=who(j)+L" · "+pay->skill+L" +"+num(part.used);
                    }
                }
                p.clue=L"加点后配出"+name(i);
                return;
            }
            check(i,s.action.empty()?L"核对双亲":s.action);
        }
        bool nearbySource(int i,const std::set<Species>& visible)const{
            const auto& n=nodes[i];
            // A visible species alone does not identify the encounter's region.
            return visible.contains(n.id) && std::none_of(n.keep.begin(),n.keep.end(),
                [&](const auto& k){return !WildSkill::regions(n.id,k).empty();});
        }
        void hunt(int first,const std::set<Species>& visible){
            bool nearby=nearbySource(first,visible);
            p.action=nearby?L"先抓附近的材料":L"捕获材料";
            // Merge equivalent occurrences only. A second requested random
            // talent is a different catch, even for the same species.
            std::map<std::pair<Species,std::wstring>,int> counts;
            std::vector<std::pair<int,std::wstring>> stops;
            auto add=[&](int i){
                const auto& n=nodes[i];
                auto key=TrailWork::missingWild(art,n);
                if(!counts[{n.id,key}]++)stops.emplace_back(i,key);
            };
            add(first);
            for(int j=root;j<end;++j)if(j!=first && states[j].catchable() &&
                (nearby?nearbySource(j,visible):states[j].place==states[first].place))add(j);
            for(auto& [i,key]:stops){
                int count=counts.at({nodes[i].id,key});
                const auto& s=states[i];
                auto label=s.unavailable==L"已有 · 已保护"?L"已保护 · 另抓 ":!s.unavailable.empty()?L"另抓 ":L"缺 ";
                row(name(i),label+num(count)+L" 只");
                if(!key.empty())row(states[i].tryWild?L"抓后核对":L"需要携带",key,Wish::detail);
                if(brief.empty())brief=(nearby?L"附近抓 ":L"抓 ")+name(i)+L" × "+num(count);
            }
            p.clue=states[first].place;
            if(nearby && states[first].tryWild)p.clue=L"随机携带，技能不符再抓一只";
            else if(nearby && first!=root)p.clue=L"用于合成"+name(nodes[first].parent);
        }
        void blocked(int i){
            const auto& s=states[i];
            if(s.unknown){check(i,L"库存未知",L"等待牧场同步后再准备");return;}
            if(s.action==L"指定个体不可用"){check(i,s.action,L"F10 合成树 · 重新选择材料");return;}
            if(!s.unavailable.empty()){
                check(i,s.unavailable.starts_with(L"已有 · ")?s.unavailable.substr(5):s.unavailable,
                      s.unavailable==L"已有 · 已保护"?L"F10 合成树 · 检查保护或换材料":L"F10 合成树 · 换一只材料");return;
            }
            if(s.checkSkills){
                check(i,L"技能不符",L"F10 合成树 · 换材料或改走配种");
                for(auto& key:nodes[i].keep)row(L"需要携带",key,Wish::detail);
                return;
            }
            if(auto it=hud.access.hints.find(nodes[i].id);it!=hud.access.hints.end() && !it->second.available()){
                const auto& h=it->second;
                check(i,h.label(false),h.state==HuntAccess::Hint::unconfirmed?
                    L"F10 合成树 · 确认探索进度":h.place);
                return;
            }
            if(s.ready && s.level>=0 && s.level<s.levelGoal){
                p.action=L"培养亲本";level(i);p.clue=L"达到目标等级后再配种";return;
            }
            check(i,s.label(nodes[i].end>i+1));
        }
        void choose(const Snapshot& snap){
            p.title=name(root);
            if(states[root].covered || states[root].ready){finish();return;}
            std::set<Species> visible;
            if(!hud.missing.empty())for(auto& a:snap.visible)if(hud.missing.contains(a.species))visible.insert(a.species);
            int total=0,done=0,nearby=-1,catchAt=-1,breedAt=-1,decideAt=-1,prepareAt=-1,invalid=-1,leaf=-1;
            for(int i=root;i<end;++i){
                const auto& s=states[i];
                int a=i+1;
                bool branch=a<nodes[i].end;
                if(branch && !s.deferred){
                    int children=0;
                    for(int j=a;j<nodes[i].end;j=nodes[j].end)++children;
                    int pairs=children==4?3:1;
                    total+=pairs;
                    if(s.ready || s.covered)done+=pairs;
                }
                if(s.covered || s.ready)continue;
                if(s.invalid && invalid<0)invalid=i;
                if(!branch && leaf<0)leaf=i;
                if(s.catchable()){
                    if(catchAt<0)catchAt=i;
                    if(nearby<0 && nearbySource(i,visible))nearby=i;
                }
                if((s.choosePair || s.candidate) && decideAt<0)decideAt=i;
                if(!branch || s.candidate)continue;
                int b=nodes[a].end;
                if(b>=nodes[i].end || nodes[b].end!=nodes[i].end || !states[a].ready || !states[b].ready)continue;
                if(s.materials && !s.unverified && breedAt<0)breedAt=i;
                if(prepareAt<0)prepareAt=i;
            }
            if(total>done)p.step=total==1?L"只需配种 1 次":L"第 "+num(done+1)+L"/"+num(total)+L" 次配种";
            if(invalid>=0){check(invalid,states[invalid].action,L"F10 合成树 · 重新选择配方");return;}
            if(nearby>=0){hunt(nearby,visible);return;}
            if(breedAt>=0){prepare(breedAt,breedAt+1,nodes[breedAt+1].end);return;}
            if(decideAt>=0){decide(decideAt);return;}
            if(prepareAt>=0){prepare(prepareAt,prepareAt+1,nodes[prepareAt+1].end);return;}
            if(catchAt>=0){hunt(catchAt,visible);return;}
            blocked(leaf>=0?leaf:tree.nextIndex(states));
        }
    };
    Panel panel(const Book& book,const Profiles& art,const Trail& tree,const Snapshot& snap,
                int limit,bool compact=false,bool expanded=false)const{
        if(states.empty() || states.size()!=tree.nodes.size())return {};
        Card c{*this,book,art,tree,states,tree.nodes,tree.anchor,tree.nodes[tree.anchor].end,expanded,{},{}};
        c.choose(snap);
        auto& p=c.p;
        p.total=p.rows.size();
        if(compact)p.summary=c.brief.empty()?p.title+L" · "+p.action:c.brief;
        if(int(p.total)>limit){
            int shown=std::max(1,limit);
            if(shown>1 && p.rows[shown-1].kind==Wish::group)--shown;
            p.rows.resize(shown);
            p.clue=L"另有 "+std::to_wstring(p.total-shown)+L" 项 · F10 查看合成树";
        }
        return std::move(p);
    }
};
}
