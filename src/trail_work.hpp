#pragma once
#include "trail.hpp"
#include "advisor.hpp"

namespace hud {
// Snapshot-derived data for the desk. No scheduling or changes to the player's inventory.
struct TrailWork {
    enum Kind { breed,train,invest,hunt,verify,kinds };
    static constexpr const wchar_t* labels[]={L"配种",L"练级",L"加点",L"捕获",L"需确认"};
    struct Task {
        Kind kind;
        int node;
        std::wstring title,detail;
        int quantity=1;
        int toEarn=-1;
        std::wstring missingSkill;
    };
    // Follow occurrences, not species names. Identical materials in two
    // branches can have completely different jobs.
    static std::wstring purpose(const Book& b,const Trail& t,int index,int limit=4){
        if(index<=0 || index>=int(t.nodes.size()))return {};
        std::vector<int> chain;
        for(int p=t.nodes[index].parent;p>=0;p=t.nodes[p].parent)chain.push_back(p);
        std::wstring path;
        for(int i=0;i<int(chain.size());++i){
            if(int(chain.size())>limit && i && i<=int(chain.size())-limit+1){
                if(i==1)path+=L" → …";
                continue;
            }
            if(!path.empty())path+=L" → ";
            path+=b.name(t.nodes[chain[i]].id);
        }
        return path;
    }
    static std::wstring pairing(const Book& b,const Trail& t,const std::vector<Trail::Status>& state,int index,bool numbers){
        if(index<0 || index>=int(t.nodes.size()) || state.size()!=t.nodes.size())return {};
        int a=index+1;
        if(a>=t.nodes[index].end)return {};
        int c=t.nodes[a].end;
        if(c>=t.nodes[index].end || t.nodes[c].end!=t.nodes[index].end)return {};
        auto name=[&](int i){
            return b.name(t.nodes[i].id)+(numbers && state[i].uid?L" #"+std::to_wstring(state[i].uid):L"");
        };
        return name(a)+L" × "+name(c)+L" → "+b.name(t.nodes[index].id);
    }
    std::vector<Task> tasks;
    struct TrainingNeed {
        Species id=0;
        std::wstring tree;
        int value=10;
        std::map<std::wstring,int> extra;
        int minimumLevel=0;
    };
    std::map<uint32_t,TrainingNeed> trainable;
    struct Share {
        int node=0,paid=0,used=0,earn=0;
        int add()const{return used+earn;}
    };
    struct Payment {
        int node=0;
        std::wstring skill;
        int paid=0,target=0;
        bool certain=false;
        std::vector<Share> shares;
    };
    std::vector<Payment> payments;
    struct Budget {int used=0,earn=0;bool certain=true;};
    std::map<int,Budget> budgets;
    std::array<int,kinds> counts{};
    Trail::Remaining cost;
    int levels=0,sp=0,earn=0,unknownSp=0;
    std::wstring progress;
    bool achieved=false;
    static std::wstring num(int n){return std::to_wstring(n);}
    static std::wstring join(const std::vector<std::wstring>& v){
        std::wstring text;
        for(auto& s:v)text+=(text.empty()?L"":L"、")+s;
        return text;
    }
    // Show what the last generation actually inherits. A parent's other
    // talents (for example HP I on a sword/attack carrier) are not goals.
    struct Handoff {
        std::wstring tree,goal;
        std::wstring label()const{
            if(tree==goal)return tree;
            const bool series=tree.size()==goal.size() && !tree.empty() &&
                tree.compare(0,tree.size()-1,goal,0,goal.size()-1)==0;
            return tree+L" → "+(series?goal.substr(goal.size()-1):goal);
        }
    };
    static std::vector<Handoff> handoffs(const Trail& t,const std::vector<Trail::Status>& states,
                                         int index,const Individual* unit){
        std::vector<Handoff> result;
        if(index<=0 || index>=int(t.nodes.size()) || states.size()!=t.nodes.size())return result;
        const auto parent=t.nodes[index].parent;
        if(parent<0 || states[parent].ready || states[parent].invalid)return result;
        for(auto& goal:t.nodes[parent].keep){
            auto it=states[parent].inputs.find(goal);
            if(it==states[parent].inputs.end())continue;
            for(auto& [child,tree]:it->second)if(child==index && (!unit || unit->hasSkill(tree)) &&
                std::none_of(result.begin(),result.end(),[&](auto& h){return h.tree==tree && h.goal==goal;}))
                result.push_back({tree,goal});
        }
        return result;
    }
    struct Parent {
        int node=0;
        std::wstring name,state,transfer;
        bool present=false;
    };
    static std::array<Parent,2> parents(const Book& book,const Trail& t,const std::vector<Trail::Status>& states){
        std::array<Parent,2> result{};
        if(t.nodes.size()<3 || states.size()!=t.nodes.size() || states[0].ready || states[0].invalid)return result;
        int a=1,b=t.nodes[a].end;
        if(b>=t.nodes.front().end || t.nodes[b].end!=t.nodes.front().end ||
           (!states[a].source() && !states[b].source()))return result;
        for(int index:{a,b}){
            const auto& n=t.nodes[index];const auto& st=states[index];
            auto& info=result[index==b];
            info.node=index;info.name=book.name(n.id);
            const auto* unit=book.findUnit(st.source());
            if(unit)info.name+=L"  #"+std::to_wstring(unit->uid);
            info.present=st.ready && unit;
            info.state=st.candidate?L"待选用":!info.present?st.ready?L"核对个体":L"待准备":
                st.level<0?L"核对等级":st.level<st.levelGoal?L"待练级":unit->party==1?L"主力进阶":L"已到位";
            std::vector<std::wstring> pass;
            for(auto& h:handoffs(t,states,index,unit))pass.push_back(h.label());
            if(!pass.empty())info.transfer=(st.candidate?L"可传  ":info.present?L"传承  ":L"准备  ")+join(pass);
            else if(!n.keep.empty())info.transfer=L"选留  "+join(n.keep);
            else if(unit)info.transfer=(unit->level<0?std::wstring(L"等级待核对"):L"Lv."+num(unit->level))+L"  ·  "+Individual::partyLabel(unit->party);
            else info.transfer=st.catchable()?L"查看捕获地点":n.end>index+1?L"查看这条合成路线":L"核对材料";
        }
        return result;
    }
    static Trail::Aim goal(const Profiles& art,const Trail& t){
        auto a=t.aim;
        a.full=t.loadout();
        if(a.full.empty()){a.depth=Trail::speciesOnly;return a;}
        if(a.tree.empty())a.tree=a.full.front();
        if(t.team.carrier && !a.sp && a.move.empty())return a;
        auto it=art.talentInfo.find(a.tree);
        if(it==art.talentInfo.end() || it->second.steps.empty()){a.move.clear();a.sp=0;return a;}
        const auto& steps=it->second.steps;
        // For a manually tracked party heal, prefer the group heal over the first single heal.
        const auto move=!a.move.empty()?a.move:a.tree==L"全体恢复"?L"贝霍玛拉":L"";
        auto pick=std::find_if(steps.begin(),steps.end(),[&](auto& s){return s.effect==move && (!a.sp || s.sp==a.sp);});
        if(pick==steps.end() && a.sp)pick=std::find_if(steps.begin(),steps.end(),[&](auto& s){return s.effect==move;});
        if(pick==steps.end())pick=steps.begin();
        a.move=pick->effect;a.sp=pick->sp;
        return a;
    }
    static std::wstring role(const Book& book,const Trail& t,const std::vector<Trail::Status>& states,int i){
        const auto& node=t.nodes[i];
        if(!i)return L"培养目标";
        if(t.nodes[node.parent].practice())return t.practiceMate(i)?L"技能材料":L"选回本种";
        if(!node.keep.empty())return L"传技能";
        auto parent=node.parent;
        for(auto& [key,sources]:states[parent].inputs)
            for(auto& path:sources)if(path.first==i)return L"传技能";
        auto idx=states[parent].recipeIndex;
        const auto& recipes=book.entries.at(t.nodes[parent].id).recipes;
        if(idx>=0 && idx<int(recipes.size())){
            auto& r=recipes[idx];
            if(std::find(r.parents.begin(),r.parents.end(),node.id)!=r.parents.end())return L"指定亲本";
            return L"普通素材";
        }
        return L"配种材料";
    }
    static std::wstring missingWild(const Profiles& art,const Trail::Node& n){
        std::vector<std::wstring> extra;
        for(const auto& k:n.keep)if(!art.innateSkill.contains(n.id) || art.innateSkill.at(n.id)!=k)extra.push_back(k);
        return join(extra);
    }
    static bool canTryWild(const Profiles& art,const Trail::Node& n){
        int possible=0;
        for(auto& key:n.keep){
            if(art.innateSkill.contains(n.id) && art.innateSkill.at(n.id)==key)continue;
            if(!Trail::randomSource(art.skillCtx,n.id,key))return false;
            ++possible;
        }
        return possible==1;
    }
    // Prefer clues visible in a party/roster list; the technical ID is a last resort.
    static std::wstring identify(const Book& book,const Individual& u,bool compact=false){
        std::wstring result=Individual::partyLabel(u.party);
        if(u.level>=0)result+=L" Lv."+num(u.level);
        if(!u.nickname.empty() && u.nickname!=book.name(u.species))result+=L" "+u.nickname;
        if(u.size && !compact)result+=L" "+std::wstring(Individual::sizeLabel(u.size))+L"型";
        if(u.plus>0)result+=L" +"+num(u.plus);
        const auto others=book.unitsOf(u.species);
        if(others.size()>1){
            auto distinct=std::find_if(u.skills.begin(),u.skills.end(),[&](auto& s){
                return s.sp>=0 && std::any_of(others.begin(),others.end(),[&](auto other){
                    return other->uid!=u.uid && other->skillSp(s.name)!=s.sp;
                });
            });
            if(distinct!=u.skills.end())result+=L" · "+distinct->name+L" "+num(distinct->sp);
            else if(u.unspentSp>=0)result+=L" · 余 "+num(u.unspentSp)+L" SP";
        }
        if(!compact)result+=L"  #"+std::to_wstring(u.uid);
        return result;
    }
    void add(Kind kind,int i,std::wstring title,std::wstring detail){
        ++counts[kind];tasks.push_back({kind,i,std::move(title),std::move(detail)});
    }
    void refresh(const Book& book,const Profiles& art,const Trail& t,const std::vector<Trail::Status>& states,
                 const HuntAccess& access){
        *this={};
        if(t.nodes.empty() || t.nodes.size()!=states.size())return;
        cost=t.remaining(book,states);
        const auto aim=goal(art,t);
        // Account for unallocated points once per individual. A later shared
        // skill balances the training still needed after earlier assignments.
        std::map<uint32_t,int> spare,trained;
        std::map<uint32_t,std::map<std::wstring,int>> targets;
        auto spend=[&](int parent,const Trail::Status::Investment& req){
            const int gap=req.target-req.spent;
            if(gap<=0 || req.carriers.empty() || req.carriers.size()>2)return;
            sp+=gap;
            Payment pay{parent,req.skill,req.spent,req.target,true,{}};
            ParentPoints pool(0,0);
            const int sides=int(req.carriers.size());
            for(int side=0;side<sides;++side){
                auto u=book.findUnit(states[req.carriers[side]].uid);
                if(!u || u->skillSp(req.skill)<0){++unknownSp;return;}
                if(u->unspentSp<0)pay.certain=false;
                pool.free[side]=spare.try_emplace(u->uid,std::max(0,u->unspentSp)).first->second;
                pool.trained[side]=trained[u->uid];
            }
            const auto split=pool.spend(gap,sides==2?3:1);
            if(pay.certain)earn+=split.remaining();
            else if(split.remaining())++unknownSp;
            std::wstring who;
            int best=req.carriers.front(),most=-1;
            for(int side=0;side<sides;++side){
                const int index=req.carriers[side];
                const auto& unit=*book.findUnit(states[index].uid);
                spare[unit.uid]=pool.free[side];
                Share share{index,unit.skillSp(req.skill),split.used[side],pay.certain?split.earn[side]:0};
                pay.shares.push_back(share);
                auto& budget=budgets[index];
                budget.used+=share.used;budget.earn+=share.earn;budget.certain&=pay.certain;
                if(share.add()>most){best=index;most=share.add();}
                if(!share.add())continue;
                trained[unit.uid]+=share.earn;
                if(unit.synced && share.paid+share.add()<=200)
                    targets[unit.uid][req.skill]=share.paid+share.add();
                who+=(who.empty()?L"":L"、")+book.name(unit.species)+L" #"+std::to_wstring(unit.uid)+L" 补 "+num(share.add());
            }
            if(split.remaining())who+=(who.empty()?L"":L" · ")+(pay.certain?L"还需赚 "+num(split.remaining())+L" SP":std::wstring(L"核对未分配 SP"));
            auto transfer=req.skill;
            for(auto& item:handoffs(t,states,best,nullptr))if(item.tree==req.skill && item.tree!=item.goal){
                transfer=item.label();break;
            }
            auto title=book.name(t.nodes[parent].id)+L" · "+transfer+L"   "+num(req.spent)+L"/"+num(req.target)+L" SP";
            add(invest,best,title,who);
            if(pay.certain)tasks.back().toEarn=split.remaining();
            payments.push_back(std::move(pay));
        };
        for(int i=0;i<int(t.nodes.size());++i){
            auto& s=states[i];auto& n=t.nodes[i];
            if(s.covered)continue;
            auto name=book.name(n.id);
            bool leaf=n.end==i+1;
            if(s.candidate){
                add(verify,i,name+L"  #"+std::to_wstring(s.candidate)+L" · 已在出战队",L"选择用现有个体规划或保留它另找材料，当前不计补抓");
                continue;
            }
            if(s.ready){
                if(!i){
                    achieved=true;progress=n.keep.empty()?L"物种已获得":L"目标技能树已齐";
                    if(aim.depth!=Trail::speciesOnly && aim.sp>0){
                        auto unit=book.findUnit(s.uid);
                        int known=unit?unit->skillSp(aim.tree):-1;
                        if(known<0){
                            achieved=false;progress=L"核对 "+aim.tree+L" 的 SP";
                            add(verify,0,name,progress);
                        }else if(known<aim.sp){
                            achieved=false;
                            progress=aim.move+(unit->unspentSp>=aim.sp-known?L" · 可直接加点":L" · 尚未学会");
                            spend(0,{aim.tree,aim.sp,known,{0}});
                        }else progress=aim.move+L" 已学会";
                        if(unit && unit->level<20 && art.profiles.contains(n.id) && art.abilities.contains(aim.move) &&
                           std::any_of(t.nodes.begin(),t.nodes.end(),[](auto& item){return item.succession();})){
                            const auto& trait=art.profiles.at(n.id).traits[1];
                            if(MoveFit::traitBenefit(art.abilities.at(aim.move),trait)){
                                achieved=false;
                                auto label=L"Lv.20 解锁「"+trait+L"」";
                                if(unit->level<1)add(verify,0,name+L" · 核对等级",label);
                                else{
                                    levels+=20-unit->level;
                                    add(train,0,name+L"   Lv."+num(unit->level)+L" → 20",label);
                                    trainable[unit->uid]={unit->species,{},20};
                                }
                                progress=label+L"   ·   "+progress;
                            }
                        }
                    }
                }else if(s.level<0)add(verify,i,name+L" · 核对等级",L"确认所用个体已达 Lv.10");
                else if(s.level<s.levelGoal){
                    levels+=s.levelGoal-s.level;
                    auto unit=book.findUnit(s.uid);
                    if(unit && unit->synced)trainable[unit->uid]={unit->species,{},s.levelGoal};
                    std::wstring note=unit?identify(book,*unit):L"核对个体";
                    if(auto& gate=states[n.parent].plusPlan;gate && gate->phase==BreedLevels::training)
                        note+=L"  ·  双亲 "+num(gate->total)+L" / "+num(gate->first)+L" 级";
                    add(train,i,name+L"   Lv."+num(s.level)+L" → "+num(s.levelGoal),note);
                }
                continue;
            }
            if(s.materials){
                int a=i+1,b=t.nodes[a].end;
                if(b<n.end)add(breed,i,name+L"  ←  "+book.name(t.nodes[a].id)+L" × "+book.name(t.nodes[b].id),
                               n.keep.empty()?L"核对双亲个体与产物":L"保留 "+join(n.keep));
                continue;
            }
            if(s.invalid){add(verify,i,name,s.action);continue;}
            if(leaf && s.tryWild && s.catchable()){
                auto key=missingWild(art,n);
                add(hunt,i,name+L" · 试抓带 "+key+L" 的个体",s.place+L" · 随机携带，可能要多抓几只");
                add(verify,i,name+L" · 核对 "+key,s.checkSkills?L"已有个体未满足要求，换个体或改走配种":L"抓到后核对这只怪的技能，确认前不算已获得");
                continue;
            }
            std::map<std::pair<std::wstring,std::vector<int>>,Trail::Status::Investment> unique;
            for(auto& need:s.investments){
                auto& best=unique[{need.skill,need.carriers}];
                if(best.target<need.target)best=need;
            }
            // Fund needs with only one possible parent before shared ones.
            for(auto& [key,need]:unique)if(need.carriers.size()==1)spend(i,need);
            for(auto& [key,need]:unique)if(need.carriers.size()!=1)spend(i,need);
            if(s.unverified){
                bool local=false;
                for(auto& [key,idx]:s.unresolved)if(idx==i){
                    const auto areas=WildSkill::regions(n.id,key);
                    add(verify,i,name+L" · "+key,leaf && !areas.empty()?
                        L"仅在"+std::wstring(areas)+L"随机携带，请核对进度或换材料":
                        L"缺少确定的技能来源，核对实际个体或换材料");
                    tasks.back().missingSkill=key;local=true;
                }
                if(local)continue;
            }
            if(!s.unavailable.empty() && leaf && !s.catchable())add(verify,i,name+L" · "+s.unavailable,L"已有个体不可重复使用，检查保护、其他分支和技能");
            // An internal node already has a recipe. A different stock
            // copy without its talents does not block that recipe.
            else if(leaf && s.checkSkills)add(verify,i,name+L" · 已有同种",L"未找到满足配招的可用个体，核对技能和占用");
            else if(leaf && s.catchable())add(hunt,i,name+(book.precious(n.id)?L" · 稀有":L""),
                s.place+(s.wildOptions.empty()?L"":L" · 留意随机技能 "+join(s.wildOptions)));
            else if(leaf){
                std::wstring note=s.unknown?L"请先同步牧场，尚不能确认是否缺少":n.note;
                if(auto h=access.hints.find(n.id);h!=access.hints.end())note+=L" · "+h->second.place;
                add(verify,i,name+L" · "+s.label(false),note);
            }else if((!s.condition.empty() && !s.plusPlan) || (!s.action.empty() && !s.unverified &&
                      (s.action!=L"核对继承条件" || s.investments.empty())))
                add(verify,i,name+L" · "+s.action,s.plusPlan && s.action==s.plusPlan->label()?
                    s.plusPlan->detail():s.condition.empty() || s.action==s.condition || s.plusPlan?s.recipe:s.condition);
        }
        for(auto& [uid,goals]:targets)if(trained[uid]>0 && !goals.empty()){
            auto& item=trainable[uid];
            item.minimumLevel=item.id?item.value:0;
            item.id=book.findUnit(uid)->species;
            item.tree=goals.begin()->first;item.value=goals.begin()->second;
            goals.erase(goals.begin());item.extra=std::move(goals);
        }
        std::map<std::pair<Species,std::wstring>,size_t> stops;
        std::map<size_t,std::set<int>> gates;
        std::vector<Task> merged;
        for(auto& task:tasks){
            if(task.kind==hunt){
                auto [it,fresh]=stops.try_emplace({t.nodes[task.node].id,task.detail},merged.size());
                int parent=t.nodes[task.node].parent;
                if(parent>=0 && states[parent].plusPlan)gates[it->second].insert(states[parent].plusPlan->gate);
                if(!fresh){
                    auto& existing=merged[it->second];
                    ++existing.quantity;
                    existing.title=task.title+L"  × "+num(existing.quantity);
                    continue;
                }
            }
            merged.push_back(std::move(task));
        }
        tasks=std::move(merged);
        for(const auto& [idx,needs]:gates){
            if(needs.size()==1)tasks[idx].detail+=L"  ·  两只均 +0 时每对合计 "+num(BreedLevels::minimum(*needs.begin(),true))+L" 级";
            else tasks[idx].detail+=L"  ·  各分支所需加值不同";
        }
        // Similar checks still point at different occurrences. Keep them individually
        // navigable, with the next offspring as a landmark and a stable tree order.
        std::map<std::pair<Kind,std::wstring>,std::vector<Task*>> repeated;
        for(auto& task:tasks)if(task.kind!=hunt)repeated[{task.kind,task.title}].push_back(&task);
        for(auto& [key,group]:repeated)if(group.size()>1){
            int ordinal=0;
            for(auto* task:group){
                task->title+=L"   "+num(++ordinal)+L"/"+num(int(group.size()));
                int parent=t.nodes[task->node].parent;
                if(parent>=0)task->detail+=L"  ·  用于"+book.name(t.nodes[parent].id);
            }
        }
        std::stable_sort(tasks.begin(),tasks.end(),[](auto& a,auto& b){
            return a.kind!=b.kind?a.kind<b.kind:a.kind==hunt && a.detail<b.detail;
        });
    }
};
}
