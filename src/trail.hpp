#pragma once
#include "hunting.hpp"
#include "breed_levels.hpp"
#include "parent_points.hpp"
namespace hud {
// Flat, ordered occurrences: two copies of one species are two independent requirements.
struct Trail {
    struct Node {
        Species id=0;
        int parent=-1,depth=0,end=0;
        std::wstring note,place;
        std::vector<std::wstring> keep;
        bool folded=false;
        uint32_t preferred=0;
        // An explicit new pairing must survive inventory refreshes. The
        // existing copies are still available to other occurrences of this
        // species, and a newly born copy can complete this step normally.
        int remakeCount=0;
        std::vector<uint32_t> priorUnits;
        bool practice()const{return note==L"技能配种 · 选回亲本";}
        bool succession()const{return note==L"主力传承";}
        bool mainAllowed()const{return note==L"选用主力个体" || succession();}
        bool specified()const{return note==L"指定牧场个体" || mainAllowed();}
        void useStock(){remakeCount=0;priorUnits.clear();}
        void choose(const Individual& unit){
            useStock();preferred=unit.uid;
            note=parent>=0 && unit.party==1?L"选用主力个体":L"指定牧场个体";
        }
    };
    std::vector<Node> nodes;
    // The active tree can be a shorter route to the same long-term loadout.
    // Only a pinned route carries the optional milestone across sessions.
    enum Depth { speciesOnly, practical, complete };
    struct Aim {
        Depth depth=complete;
        std::vector<std::wstring> full;
        std::wstring tree,move;
        int sp=0;
        bool operator==(const Aim&)const=default;
    } aim;
    // Team previews have a specific S/L target. Keep the other matched
    // individuals out of this route, even when it is pinned and reopened.
    struct TeamConstraint {
        int size=0;
        std::map<uint32_t,Species> keep;
        bool carrier=false;
        bool active()const{return size || carrier || !keep.empty();}
        bool protectedUnit(const Individual& u)const{
            auto it=keep.find(u.uid);return it!=keep.end() && it->second==u.species;
        }
        bool mismatch(const Individual& u)const{return size && (!u.synced || u.size!=size);}
        void reserve(Book& preview)const{
            for(auto& unit:preview.units)if(protectedUnit(unit))unit.reserved=true;
        }
        bool operator==(const TeamConstraint&)const=default;
    } team;
    const std::vector<std::wstring>& loadout()const{
        return aim.full.empty()?nodes.front().keep:aim.full;
    }
    Depth depth()const{return loadout().empty()?speciesOnly:aim.depth;}
    static constexpr const wchar_t* depthNames[]={L"快速获得",L"实战可用",L"完整配招"};
    // A separately inspected branch must not ask the player to breed its own
    // ancestors first. This context belongs to the open desk, not to saved goals.
    std::set<Species> upstream;
    std::set<Species> ancestors(int index)const{
        auto ids=upstream;
        for(int p=nodes[index].parent;p>=0;p=nodes[p].parent)ids.insert(nodes[p].id);
        return ids;
    }
    Trail branch(int index)const{
        Trail result;
        const auto& root=nodes[index];
        result.nodes.assign(nodes.begin()+index,nodes.begin()+root.end);
        result.estimated=estimated;result.limited=limited;result.upstream=ancestors(index);
        result.team=team;if(index){result.team.size=0;result.team.carrier=false;}
        for(auto& n:result.nodes){
            n.parent=n.parent<index?-1:n.parent-index;
            n.depth-=root.depth;n.end-=index;
        }
        result.nodes.front().folded=false;
        return result;
    }
    int focus=0,offset=0;
    bool estimated=false,limited=false;
    struct Status {
        bool ready=false,covered=false,unknown=false;
        uint32_t uid=0;
        // A candidate is evidence of ownership, not permission to consume it.
        uint32_t candidate=0,alternative=0;
        bool deferred=false;
        int owned=-1,availablePairs=0;
        std::wstring unavailable;
        uint32_t source()const{return uid?uid:candidate;}
        int level=-1,levelGoal=10;
        std::optional<BreedLevels> plusPlan;
        bool checkSkills=false,materials=false,choosePair=false;
        std::wstring action,place,recipe,condition,levelHint;
        bool invalid=false;
        std::map<std::wstring,std::wstring> points;
        std::map<std::wstring,std::wstring> sources;
        // child index and its input skill. Two paths can use the same species.
        std::map<std::wstring,std::vector<std::pair<int,std::wstring>>> inputs;
        struct Investment {
            std::wstring skill;
            int target=0,spent=0;
            std::vector<int> carriers;
        };
        std::vector<Investment> investments;
        // A different, known investment can already occupy a parent's short
        // action label. Keep missing SP readings independent of that label.
        std::set<std::wstring> unknownPoints;
        int recipeIndex=-1;
        // Skill -> deepest node responsible for the unresolved hand-off.
        std::map<std::wstring,int> unresolved;
        bool unverified=false;
        std::vector<std::wstring> wildOptions;
        std::wstring actualBonus;
        bool tryWild=false;
        bool catchable()const{return !covered && !candidate && !ready && !unknown && !place.empty() &&
            (tryWild || (!checkSkills && action.empty()));}
        std::wstring label(bool branch)const{
            if(covered)return deferred?L"待选择 · 暂不准备":L"已有成品 · 可跳过";
            if(candidate || alternative)return alternative?L"队内已有 · 另配中":L"已持有 · 在出战队";
            if(invalid)return action;
            if(choosePair)return L"双亲已持有 · 待选用";
            if(!ready && !unavailable.empty())return unavailable;
            if(!action.empty())return action;
            if(materials)return L"双亲已齐";
            if(!levelHint.empty())return levelHint;
            if(checkSkills)return L"已有同种 · 核对技能";
            if(ready)return L"已持有";
            if(unverified)return L"技能来源未确认";
            if(plusPlan && plusPlan->phase!=BreedLevels::met)return plusPlan->label();
            if(branch && availablePairs)return availablePairs==2?L"可先配双亲 · 2 组":L"可先配一支";
            if(unknown)return branch?L"配方预览 · 库存未确认":L"库存未确认";
            if(branch)return L"需配种";
            return catchable()?L"去捕获":L"需确认";
        }
    };
    static constexpr int cap=4096;
    void breedAgain(int index,const Book& book,const Snapshot& snap){
        auto& n=nodes[index];
        const int count=snap.lookup(n.id).owned.value_or(0);
        if(n.end<=index+1 || count<=0 || book.waitingForSave)return;
        n.remakeCount=count;n.priorUnits.clear();
        for(auto u:book.unitsOf(n.id))if(u->uid)n.priorUnits.push_back(u->uid);
        if(n.specified())n.note=L"配种";
        n.preferred=0;
    }
    static bool randomSource(const SkillContext& ctx,Species id,const std::wstring& key){
        auto it=ctx.talents.find(key);
        if(it==ctx.talents.end() || it->second.kind!=SkillNode::random)return false;
        const auto& owners=it->second.owners;
        return std::find(owners.begin(),owners.end(),id)!=owners.end();
    }
    struct Remaining {
        int pairs=0,stock=0,hunts=0,unknown=0,rare=0,firstRare=-1,decisions=0;
    };
    Remaining remaining(const Book& book,const std::vector<Status>& states)const{
        Remaining r;
        if(nodes.size()!=states.size())return r;
        for(int i=0;i<int(nodes.size());++i){
            const auto& s=states[i];
            if(s.covered)continue;
            if(s.candidate){++r.decisions;continue;}
            if(!s.ready && nodes[i].end>i+1){
                // Four ancestors are two intermediate pairs and the final pair.
                int children=0;
                for(int j=i+1;j<nodes[i].end;j=nodes[j].end)++children;
                r.pairs+=children==4?3:1;
                continue;
            }
            if(!i && s.ready)continue;
            if(s.ready)++r.stock;
            else if(s.catchable())++r.hunts;
            else ++r.unknown;
            if(i && book.precious(nodes[i].id)){
                if(!r.rare)r.firstRare=i;
                ++r.rare;
            }
        }
        return r;
    }
    // Use the same budget for expanding a recipe and checking it after a live update.
    struct Supply {
        std::map<Species,int> available;
        std::set<uint32_t> blocked,approved,transfers;
        bool compareParty=false;
        Supply(const Book& book,const Snapshot& snap,const field::Pins& pins,std::optional<Species> ownGoal,bool training=false,
               const std::vector<Node>* selected=nullptr,const std::set<uint32_t>* offered=nullptr,
               const std::vector<Status>* prior=nullptr){
            if(book.waitingForSave)return;
            // A team material is a new use, even when its species is also
            // an existing wish. A null route releases no wish's allocation.
            const Species root=ownGoal.value_or(0);
            TargetRoster roster(book,snap,pins);
            blocked=std::move(roster.retained);
            // Party membership is evidence of ownership. A player may nominate
            // one particular member without unlocking the rest of that species.
            std::map<Species,int> releasedParty,otherUpgrades;
            for(auto [uid,goal]:book.plan.upgrades)if(goal!=ownGoal){
                blocked.insert(uid);
                if(auto v=book.findUnit(uid);v && v->needsConsent())++otherUpgrades[v->species];
            }
            if(selected)for(size_t i=1;i<selected->size();++i){
                auto& n=(*selected)[i];
                if(!n.mainAllowed() || (prior && (*prior)[i].covered))continue;
                auto u=book.findUnit(n.preferred);
                if(n.succession() && u && u->species==n.id && root && u->lineup==root &&
                   !u->reserved && u->guard!=Individual::Guard::lock && transfers.insert(u->uid).second)
                    ++releasedParty[n.id];
                if(!n.succession() && u && u->species==n.id && u->needsConsent() && approved.insert(u->uid).second)
                    ++releasedParty[n.id];
            }
            if(offered){
                compareParty=true;
                for(auto uid:*offered)if(auto u=book.findUnit(uid);u && u->needsConsent() &&
                    !blocked.contains(uid) && approved.insert(uid).second)++releasedParty[u->species];
            }
            // Keeping the species replaces one unfinished target in kind. It
            // never waives a manual reserve, a main party or another goal's claim.
            int replace=0;
            if(training && pins.monsterSkills.contains(root)){
                const auto& wanted=pins.monsterSkills.at(root);
                for(auto u:book.unitsOf(root))if(blocked.contains(u->uid) && !u->locked() &&
                    std::any_of(wanted.begin(),wanted.end(),[&](auto& k){return !u->hasSkill(k);})){
                    blocked.erase(u->uid);replace=u->needsConsent() && !approved.contains(u->uid)?0:1;break;
                }
            }
            for(const auto& [id,row]:snap.inventory){
                if(row.owned.value_or(0)<=0)continue;
                int extra=roster.bySpecies.contains(id)?roster.bySpecies.at(id).unlocked:0;
                const int released=id==root?replace:0;
                int keep=std::max(book.planningKeep(id,std::max(0,extra-released)-releasedParty[id]),
                                  pins.counts.contains(id)?pins.counts.at(id)-released:0);
                if(otherUpgrades.contains(id) && book.reserves.contains(id))
                    keep=std::max(keep,book.reserves.at(id)+otherUpgrades.at(id));
                available[id]=row.owned.value_or(0)-keep;
            }
            for(const auto& [goal,allocation]:book.parentAllocations)if(goal!=ownGoal)
                for(auto [id,count]:allocation)available[id]-=count;
            for(const auto& [key,ids]:book.parentIds)if(key.first!=ownGoal)
                blocked.insert(ids.begin(),ids.end());
            for(const auto& [skill,route]:book.skillRoutes)for(const auto& [leaf,row]:route.sources)
                for(const auto& p:row.picks)if(p.goal!=ownGoal && !p.parent && !p.shared){
                    available[p.species]-=p.count;
                    if(p.uid)blocked.insert(p.uid);
                }
        }
        void protect(const Book& book,const TeamConstraint& team){
            for(auto [uid,id]:team.keep)if(auto u=book.findUnit(uid);u && u->species==id){
                if(usable(*u,true))--available[id];
                blocked.insert(uid);
            }
        }
        bool usable(const Individual& u,bool explicitlyChosen=false)const{
            if(explicitlyChosen && transfers.contains(u.uid))
                return !blocked.contains(u.uid) && !u.reserved && u.guard!=Individual::Guard::lock;
            return u.uid && !blocked.contains(u.uid) && !u.locked() &&
                   (!u.needsConsent() || ((explicitlyChosen || compareParty) && approved.contains(u.uid)));
        }
    };
    // A pair saved as a way to avoid spending a party member is useful only
    // while both actual parents are still available in this tree.
    bool livePair(int i,const std::vector<Status>& known)const{
        int a=i+1;
        if(a>=nodes[i].end)return false;
        int b=nodes[a].end;
        return b<nodes[i].end && nodes[b].end==nodes[i].end &&
               known[a].ready && known[b].ready && known[a].uid && known[b].uid &&
               known[a].uid!=known[b].uid;
    }
    // Resolve the upgrade against this particular pair and snapshot. The
    // saved tree stays portable if the team changes between play sessions.
    std::vector<Node> upgradeParents(const Book& book,const Snapshot& snap,const field::Pins& pins)const{
        std::vector<Node> selection;
        if(nodes.size()<3 || nodes.front().practice() || team.carrier || !upstream.empty() ||
           !book.hasProfile() || book.waitingForSave)return selection;
        const int a=1,b=nodes[a].end;
        if(b>=nodes.front().end || nodes[b].end!=nodes.front().end)return selection;
        const auto& root=nodes.front();
        if(!book.entries.contains(root.id))return selection;
        const auto& recipes=book.entries.at(root.id).recipes;
        std::set<uint32_t> taken;
        for(auto& n:nodes)if(n.specified())taken.insert(n.preferred);
        for(int index:{a,b}){
            const auto& node=nodes[index];
            if(node.specified() || node.remakeCount || node.note==L"手动直抓" || node.note==L"手动试抓")continue;
            if(book.reserves.contains(node.id) && book.reserves.at(node.id)>0){
                int left=snap.lookup(node.id).owned.value_or(0)-book.reserves.at(node.id);
                for(auto uid:taken)if(auto v=book.findUnit(uid);v && v->species==node.id)--left;
                if(left<=0)continue;
            }
            bool named=false;
            for(const auto& r:recipes)if(!r.parents.empty() && r.condition.empty() &&
                book.matches(r,nodes[a].id,nodes[b].id) &&
                std::find(r.parents.begin(),r.parents.end(),node.id)!=r.parents.end()){named=true;break;}
            if(!named)continue;
            const Individual* best=nullptr;int high=0;
            for(auto& u:book.units){
                if(u.species!=node.id || taken.contains(u.uid) || team.protectedUnit(u) ||
                   (book.plan.upgrades.contains(u.uid) && book.plan.upgrades.at(u.uid)!=root.id) ||
                   !std::all_of(node.keep.begin(),node.keep.end(),[&](auto& key){return u.hasSkill(key);}))continue;
                int score=book.upgradeValue(u,root.id,root.keep,snap,pins.counts);
                if(score>high){best=&u;high=score;}
            }
            if(!best || !best->needsConsent())continue;
            if(selection.empty())selection=nodes;
            taken.insert(best->uid);selection[index].choose(*best);
        }
        return selection;
    }
    std::vector<Status> matchStock(const Book& book,const Snapshot& snap,const field::Pins& pins,
                                  const HuntAccess& access,const SkillContext* ctx,
                                  const std::vector<Status>* prior=nullptr)const{
        std::vector<Status> state(nodes.size());
        if(nodes.empty())return state;
        auto upgrades=upgradeParents(book,snap,pins);
        const auto& selected=upgrades.empty()?nodes:upgrades;
        Supply supply(book,snap,pins,team.carrier?std::nullopt:std::optional{nodes.front().id},nodes.front().practice(),&selected,nullptr,prior);
        supply.protect(book,team);
        std::map<Species,std::vector<const Individual*>> stock;
        if(book.hasProfile() && !book.waitingForSave)
            for(const auto& u:book.units)if(u.uid)stock[u.species].push_back(&u);
        // Reserve scarce skill carriers before generic copies at the same depth.
        std::vector<int> order;
        for(int i=0;i<int(nodes.size());++i)order.push_back(i);
        std::stable_sort(order.begin(),order.end(),[&](int a,int b){
            return nodes[a].depth!=nodes[b].depth?nodes[a].depth<nodes[b].depth:nodes[a].keep.size()>nodes[b].keep.size();
        });
        // Lock deliberate choices before generic slots, even on a deeper branch.
        std::map<uint32_t,int> claimed;
        std::map<Species,int> held;
        std::set<uint32_t> proposed;
        for(int i:order)if(i && selected[i].specified() && !(prior && (*prior)[i].covered)){
            const auto& n=selected[i];auto u=book.findUnit(n.preferred);
            if(u && u->species==n.id && supply.usable(*u,n.mainAllowed()) && claimed.emplace(u->uid,i).second)++held[n.id];
        }
        for(int i:order){
            const auto& n=selected[i];auto& st=state[i];
            const bool specified=n.specified();
            if(specified && claimed.contains(n.preferred) && claimed[n.preferred]==i){
                claimed.erase(n.preferred);--held[n.id];
            }
            if(i && (state[n.parent].ready || state[n.parent].candidate || state[n.parent].covered)){
                st.covered=true;st.deferred=state[n.parent].candidate || state[n.parent].deferred;continue;
            }
            if(n.end==i+1 && (n.note.starts_with(L"可捕获") || n.note.starts_with(L"地点待确认") ||
                              n.note==L"使用牧场个体" || n.note==L"手动直抓" || n.note==L"手动试抓" || n.note==L"未开放或时段不符")){
                if(!access.estimated)st.place=access.placeFor(n.id,n.keep);
            }
            std::set<std::wstring> relevant;
            if(ctx && (!st.place.empty() || !stock[n.id].empty()))relevant=usefulSkills(i,*ctx);
            if(!st.place.empty() && ctx){
                for(const auto& key:relevant)if(randomSource(*ctx,n.id,key) &&
                    WildSkill::possible(n.id,key,st.place))st.wildOptions.push_back(key);
                // A route that explicitly depends on a random talent needs a
                // different instruction from an incidental bonus while catching.
                if(!st.wildOptions.empty()){
                    int random=0;bool possible=true;
                    for(const auto& key:n.keep){
                        if(randomSource(*ctx,n.id,key)){++random;continue;}
                        auto it=ctx->talents.find(key);
                        if(it==ctx->talents.end() || it->second.kind!=SkillNode::basic ||
                            std::find(it->second.owners.begin(),it->second.owners.end(),n.id)==it->second.owners.end())
                            possible=false;
                    }
                    st.tryWild=possible && random==1;
                }
            }
            auto owned=snap.lookup(n.id).owned;
            st.unknown=!owned || book.waitingForSave;
            if(st.unknown)continue;
            st.owned=*owned;
            int required=!i && !team.active() && pins.counts.contains(n.id)?std::max(1,pins.counts.at(n.id)):1;
            if(*owned<required){if(specified)st.action=L"指定个体不可用";continue;}
            // With a count-only snapshot we need an increase to prove a new
            // individual. With complete IDs a replacement at equal count is OK.
            if(n.remakeCount && int(n.priorUnits.size())<n.remakeCount && *owned<=n.remakeCount)continue;
            const bool budget=!i || supply.available[n.id]>(specified?0:held[n.id]);
            const Individual* best=nullptr;
            const Individual* main=nullptr;
            int matching=0;
            auto score=[&](const Individual& u){
                int sp=0;
                for(auto& key:n.keep)sp+=u.skillSp(key);
                int core=!i && aim.sp>0 && !aim.tree.empty()?std::min(aim.sp,u.skillSp(aim.tree)):0;
                int extra=0,direct=0;
                for(auto& skill:u.skills)if(relevant.contains(skill.name)){
                    extra+=1+std::max(0,skill.sp);
                    if(i){
                        const auto& goals=nodes[n.parent].keep;
                        if(std::find(goals.begin(),goals.end(),skill.name)!=goals.end())++direct;
                    }
                }
                return std::tuple(u.uid==n.preferred,core,sp,direct,extra,u.level>=10,u.party!=2,u.level);
            };
            for(auto u:stock[n.id]){
                if(team.protectedUnit(*u)){st.unavailable=L"已分给其他队员";continue;}
                if(!i && team.carrier && (!u->synced || !supply.usable(*u) || supply.available[n.id]<=0)){
                    st.unavailable=L"携带者受保护、已占用或未同步";continue;
                }
                if(!i && team.mismatch(*u)){
                    st.unavailable=std::wstring(L"需要 ")+Individual::sizeLabel(team.size)+L" 型";continue;
                }
                if(n.remakeCount && std::find(n.priorUnits.begin(),n.priorUnits.end(),u->uid)!=n.priorUnits.end())continue;
                if(specified && u->uid!=n.preferred)continue;
                if(i && (claimed.contains(u->uid) || proposed.contains(u->uid))){st.unavailable=L"已有 · 其他分支占用";continue;}
                const bool fits=std::all_of(n.keep.begin(),n.keep.end(),[&](const auto& k){return u->hasSkill(k);});
                if(i && (!budget || !supply.usable(*u,n.mainAllowed()))){
                    if(u->locked() || (book.reserves.contains(n.id) && book.reserves.at(n.id)>=*owned))
                        st.unavailable=L"已有 · 已保护";
                    else if(supply.blocked.contains(u->uid))st.unavailable=L"已有 · 已被占用";
                    else if(u->needsConsent() && fits && !specified && !n.remakeCount && !supply.approved.contains(u->uid) &&
                         n.note!=L"手动直抓" && n.note!=L"手动试抓"){
                        if(!main || score(*u)>score(*main))main=u;
                    }else if(!fits)st.unavailable=L"已有 · 技能不符";
                    else st.unavailable=L"已有 · 需保留";
                    continue;
                }
                if(!fits)continue;
                ++matching;
                if(!best || score(*u)>score(*best))best=u;
            }
            if(!n.keep.empty() && matching<required)best=nullptr;
            // A concrete handoff through two named stock parents is a real
            // alternative. Keep it intact and offer the party member alongside.
            if(!best && main && n.end>i+1 && !n.keep.empty() && (!prior || livePair(i,*prior))){
                const int a=i+1,b=nodes[a].end;
                if(b<n.end && nodes[b].end==n.end && nodes[a].preferred && nodes[b].preferred &&
                   book.findUnit(nodes[a].preferred) && book.findUnit(nodes[b].preferred)){
                    st.alternative=main->uid;main=nullptr;st.unavailable.clear();
                }
            }
            if(!best && main){
                st.candidate=main->uid;st.level=main->level;st.action=L"已持有 · 在出战队";
                st.wildOptions.clear();st.tryWild=false;st.unavailable.clear();
                proposed.insert(main->uid);
                for(auto& sk:main->skills)if(relevant.contains(sk.name)){
                    st.points[sk.name]=sk.sp<0?L"已携带 · 投入未登记":L"已投入 "+std::to_wstring(sk.sp)+L" SP";
                    if(st.actualBonus.empty() || (i && std::find(nodes[n.parent].keep.begin(),nodes[n.parent].keep.end(),sk.name)!=nodes[n.parent].keep.end()))
                        st.actualBonus=sk.name;
                }
                continue;
            }
            if(!budget){
                if(specified)st.action=L"指定个体不可用";
                else if(!st.alternative && st.unavailable.empty() && *owned>0 && !n.remakeCount &&
                        n.note!=L"手动直抓" && n.note!=L"手动试抓")st.unavailable=L"已有 · 已被占用";
                continue;
            }
            if(best)st.unavailable.clear();
            if(n.remakeCount && !best && (*owned<=n.remakeCount || int(stock[n.id].size())>=*owned))continue;
            if(!best && specified){st.action=L"指定个体不可用";continue;}
            if(!best && (i || team.active()) && n.keep.empty() && int(stock[n.id].size())>=*owned)continue;
            if(best){
                supply.blocked.insert(best->uid);st.uid=best->uid;st.level=best->level;
                auto usefulness=[&](const std::wstring& key){
                    const auto& goals=i?nodes[n.parent].keep:n.keep;
                    return std::pair(std::find(goals.begin(),goals.end(),key)!=goals.end(),best->skillSp(key));
                };
                for(const auto& s:best->skills)if(relevant.contains(s.name) &&
                    std::find(n.keep.begin(),n.keep.end(),s.name)==n.keep.end() &&
                    (st.actualBonus.empty() || usefulness(s.name)>usefulness(st.actualBonus)))st.actualBonus=s.name;
                for(auto& key:n.keep){
                    int sp=best->skillSp(key);
                    st.points[key]=sp<0?L"投入 SP 未登记":L"已投入 "+std::to_wstring(sp)+L" SP";
                }
            }else st.checkSkills=!n.keep.empty() && !n.practice();
            if(st.uid || (n.keep.empty() && (i || !team.size))){
                --supply.available[n.id];st.ready=true;st.tryWild=false;st.wildOptions.clear();
            }
            if(i && st.ready && st.level<10)st.action=st.level<0?L"核对等级":L"练至 Lv.10";
        }
        return state;
    }
    std::vector<Status> check(const Book& book,const Snapshot& snap,const field::Pins& pins,
                              const HuntAccess& access,const SkillContext* ctx=nullptr)const{
        auto state=matchStock(book,snap,pins,access,ctx);
        // The first allocation tells us which saved choices are obsolete.
        // Reallocate once without those claims. An inactive choice grants
        // no permission to spend that party member anywhere else.
        for(int i=1;i<int(nodes.size());++i){
            if((state[i].covered && nodes[i].specified()) || (state[i].alternative && !livePair(i,state))){
                state=matchStock(book,snap,pins,access,ctx,&state);
                break;
            }
        }
        for(int i=0;i<int(nodes.size());++i){
            const auto& n=nodes[i];
            if(n.end<=i+1 || state[i].covered || state[i].candidate || state[i].ready)continue;
            std::vector<int> children;
            for(int j=i+1;j<n.end;j=nodes[j].end)children.push_back(j);
            auto& row=state[i];
            // Recheck even a saved route against today's catalogue. A species
            // match alone cannot prove a story gate, plus value or ancestry.
            const auto& recipes=book.entries.at(n.id).recipes;
            if(n.practice()){
                if(children.size()==2 && nodes[children[0]].id==n.id && !n.keep.empty())
                    row.recipe=L"技能配种 · 子代选回 "+book.name(n.id);
            }else for(const auto& r:recipes){
                bool match=children.size()==2 && book.matches(r,nodes[children[0]].id,nodes[children[1]].id);
                if(children.size()==4 && r.parents.size()==4){
                    std::vector<Species> ids;
                    for(auto j:children)ids.push_back(nodes[j].id);
                    match=std::is_permutation(ids.begin(),ids.end(),r.parents.begin());
                }
                if(!match)continue;
                row.recipe=book.describe(r);row.condition=r.condition;
                row.recipeIndex=int(&r-recipes.data());
                if(row.condition.empty())break;
            }
            if(row.recipe.empty()){
                row.invalid=true;row.action=L"配方不符，请重算";continue;
            }
            if(children.size()==4){row.action=L"核对四祖配种";continue;}
            if(n.keep.size()>3){row.invalid=true;row.action=L"超出三项技能";continue;}
            bool pairReady=children.size()==2 && state[children[0]].ready && state[children[1]].ready;
            const int requiredPlus=n.practice()?0:recipes[row.recipeIndex].childPlusMin;
            if(requiredPlus && children.size()==2){
                auto& a=state[children[0]];auto& b=state[children[1]];
                auto first=book.findUnit(a.uid),second=book.findUnit(b.uid);
                row.plusPlan=BreedLevels::plan(requiredPlus,pairReady,a.level,first?first->plus:-1,b.level,second?second->plus:-1);
                const auto& p=*row.plusPlan;
                if(p.phase==BreedLevels::training){
                    auto assign=[](Status& parent,int level){
                        parent.levelGoal=level;
                        if(parent.level<level)parent.action=L"练至 Lv."+std::to_wstring(level);
                    };
                    assign(a,p.left);assign(b,p.right);
                }
            }
            if(!pairReady){
                row.choosePair=children.size()==2 && state[children[0]].source() && state[children[1]].source() &&
                    (state[children[0]].candidate || state[children[1]].candidate);
                if(n.practice())row.unavailable.clear();
                if(!row.condition.empty() && !row.plusPlan)row.action=row.condition;
                continue;
            }
            bool skillsReady=n.keep.empty() || (ctx && n.keep.size()<=3);
            if(ctx)for(auto& key:n.keep){
                auto carries=[&](const std::wstring& skill){
                    for(int j:children)if(auto u=book.findUnit(state[j].uid);u && u->hasSkill(skill))return true;
                    return false;
                };
                if(carries(key))continue;
                auto it=ctx->talents.find(key);
                if(it!=ctx->talents.end() && it->second.kind==SkillNode::basic &&
                   std::find(it->second.owners.begin(),it->second.owners.end(),n.id)!=it->second.owners.end())continue;
                if(it!=ctx->talents.end() && it->second.inputs.size()>1){
                    const auto& rule=it->second;
                    int full=0;bool first=false;
                    std::vector<Status::Investment> missingInputs;
                    std::vector<std::wstring> unread;
                    std::wstring missing;
                    for(const auto& input:rule.inputs){
                        int target=ctx->talents.contains(input)?ctx->talents.at(input).maxSp:0;
                        int spent=0,who=-1;
                        for(int j:children)if(auto u=book.findUnit(state[j].uid);u && u->skillSp(input)>=0 &&
                            (who<0 || u->skillSp(input)>spent)){spent=u->skillSp(input);who=j;}
                        if(who>=0 && target>spent)missingInputs.push_back({input,target,spent,{who}});
                        if(who<0 && carries(input))unread.push_back(input);
                        if(target>0 && spent>=target){
                            ++full;if(input==rule.inputs.front())first=true;
                        }else if(missing.empty() && (carries(input) || !rule.optionalPair() ||
                                (rule.kind==SkillNode::requiredPair && input==rule.inputs.front()))){
                            missing=input+(carries(input) && target?L" 差 "+std::to_wstring(target-spent)+L" SP":L" 需点满");
                        }
                    }
                    bool met=rule.optionalPair()?full>=2 && (rule.kind!=SkillNode::requiredPair || first):full==int(rule.inputs.size());
                    state[i].points[key]=met?L"前置已点满，核对继承":missing.empty()?L"需两项满级前置":missing;
                    if(!met){
                        skillsReady=false;
                        row.unknownPoints.insert(unread.begin(),unread.end());
                        // Do not tell the player to max every alternative of an optional recipe.
                        if(!rule.optionalPair() || int(missingInputs.size())+full==2)
                            row.investments.insert(row.investments.end(),missingInputs.begin(),missingInputs.end());
                    }
                    continue;
                }
                if(it==ctx->talents.end() || it->second.inputs.size()!=1 || it->second.requiredSp<=0){
                    skillsReady=false;
                    state[i].points[key]=it!=ctx->talents.end() && !it->second.requirement.empty()?
                        it->second.requirement:L"核对技能来源与继承条件";
                    continue;
                }
                const auto& input=it->second.inputs.front();
                int target=it->second.requiredSp,spent=0;
                bool confirmed=true;
                for(int j:children){
                    auto& st=state[j];
                    auto u=book.findUnit(st.uid);
                    if(!u){confirmed=false;continue;}
                    if(u->hasSkill(input)){
                        int sp=u->skillSp(input);
                        if(sp<0)confirmed=false;
                        else spent+=sp;
                    }
                }
                auto gap=std::max(0,target-spent);
                if(!confirmed)row.unknownPoints.insert(input);
                if(confirmed && gap){
                    Status::Investment req{input,target,spent,{}};
                    for(int j:children)if(auto u=book.findUnit(state[j].uid);u && u->hasSkill(input))
                        req.carriers.push_back(j);
                    if(!req.carriers.empty())row.investments.push_back(std::move(req));
                }
                if(!confirmed || gap)skillsReady=false;
                std::wstring todo=!carries(input)?L"缺前置技能":!confirmed?L"核对 SP":gap?L"差 "+std::to_wstring(gap)+L" SP":L"已达标";
                auto summary=L"双亲 "+(confirmed?std::to_wstring(spent):L"?")+L"/"+std::to_wstring(target)+L" SP · "+todo;
                state[i].points[key]=summary;
                for(int j:children){
                    auto& st=state[j];auto& keep=nodes[j].keep;
                    if(std::find(keep.begin(),keep.end(),input)==keep.end())continue;
                    st.points[input]=summary;
                    if(st.action.empty() && (!confirmed || gap))st.action=todo;
                }
            }
            if(!access.breeding)state[i].action=L"先确认配种解锁";
            else if(row.plusPlan && (row.plusPlan->phase==BreedLevels::preview || row.plusPlan->phase==BreedLevels::incomplete))
                row.action=row.plusPlan->label();
            else if(!row.condition.empty() && !row.plusPlan)row.action=row.condition;
            else if(!skillsReady)state[i].action=L"核对继承条件";
            state[i].materials=!limited && row.action.empty() && (!row.plusPlan || row.plusPlan->phase==BreedLevels::met) &&
                std::all_of(children.begin(),children.end(),
                [&](int j){return state[j].action.empty();});
            if(row.materials && n.parent>=0)++state[n.parent].availablePairs;
            if(!row.materials && row.action.empty())for(int j:children){
                auto& source=state[j];
                if(source.level>=source.levelGoal)continue;
                if(!row.levelHint.empty()){row.levelHint=L"先核对双亲等级";break;}
                row.levelHint=source.level<0?L"核对"+book.name(nodes[j].id)+L"等级":
                    book.name(nodes[j].id)+L"练至 Lv."+std::to_wstring(source.levelGoal);
            }
        }
        // Audit planned hand-offs even when a parent has not been bred yet.
        // Only the concrete pair check above may mark a step as ready.
        if(ctx)for(int i=int(nodes.size())-1;i>=0;--i){
            auto& st=state[i];const auto& n=nodes[i];
            if(st.covered || st.ready || st.candidate)continue;
            int pending=-1;
            auto carrier=[&](const std::wstring& key){
                for(int j=i+1;j<n.end;j=nodes[j].end){
                    const auto& child=nodes[j];
                    if(auto unit=book.findUnit(state[j].source());unit && unit->hasSkill(key))return j;
                    if(state[j].candidate)continue;
                    if(state[j].ready || std::find(child.keep.begin(),child.keep.end(),key)==child.keep.end())continue;
                    if(auto miss=state[j].unresolved.find(key);miss!=state[j].unresolved.end()){
                        pending=miss->second;continue;
                    }
                    return j;
                }
                return -1;
            };
            for(const auto& key:n.keep){
                pending=-1;
                auto& via=st.sources[key];int direct=carrier(key);
                if(direct>=0){
                    via=(state[direct].candidate?L"可从队员直接继承 · ":L"继承自 ")+book.name(nodes[direct].id);
                    st.inputs[key].emplace_back(direct,key);
                    for(int j=i+1;j<n.end;j=nodes[j].end)if(j!=direct){
                        const auto& keep=nodes[j].keep;
                        if(auto unit=book.findUnit(state[j].source())){
                            if(!unit->hasSkill(key))continue;
                        }else if(state[j].ready || std::find(keep.begin(),keep.end(),key)==keep.end() ||
                                 state[j].unresolved.contains(key))continue;
                        via+=L" + "+book.name(nodes[j].id);
                        st.inputs[key].emplace_back(j,key);
                    }
                    continue;
                }
                if(auto it=ctx->talents.find(key);it!=ctx->talents.end()){
                    const auto& rule=it->second;
                    if(rule.kind==SkillNode::basic && std::find(rule.owners.begin(),rule.owners.end(),n.id)!=rule.owners.end()){
                        via=L"本种固有技能";continue;
                    }
                    int found=0;bool first=false;
                    for(const auto& input:rule.inputs)if(int j=carrier(input);j>=0){
                        ++found;if(input==rule.inputs.front())first=true;
                        if(rule.inputs.size()==1){
                            // Both parents' invested points count toward a single-input evolution.
                            for(int k=i+1;k<n.end;k=nodes[k].end){
                                auto actual=book.findUnit(state[k].source());
                                const auto& keep=nodes[k].keep;
                                const bool planned=!state[k].source() && !state[k].ready && !state[k].unresolved.contains(input) &&
                                    std::find(keep.begin(),keep.end(),input)!=keep.end();
                                if(k==j || planned || (actual && actual->hasSkill(input)))st.inputs[key].emplace_back(k,input);
                            }
                        }else st.inputs[key].emplace_back(j,input);
                        via+=(via.empty()?L"":L" + ")+input+L"（"+book.name(nodes[j].id)+L"）";
                    }
                    if(found && (rule.optionalPair()?found>=2 && (rule.kind!=SkillNode::requiredPair || first):
                        found==int(rule.inputs.size())))continue;
                }
                via=pending>=0?L"来源未确认 · "+book.name(nodes[pending].id):
                    ctx->talents.contains(key) && ctx->talents.at(key).kind==SkillNode::random?
                    L"来源未确认 · 随机技能，需核对实际个体":L"来源未确认，请核对材料和前置技能";
                st.unverified=true;st.unresolved[key]=pending>=0?pending:i;
                if(pending>=0 && pending!=i)st.inputs[key].emplace_back(pending,key);
            }
            if(st.tryWild && !st.unknown)st.action=st.checkSkills?L"技能不符 · 可再抓":L"试抓 · 核对技能";
            else if(st.unverified && st.action.empty())st.action=L"技能来源未确认";
        }
        return state;
    }
    // Unspent points can be assigned after a birth. Keep them separate from
    // the evolution threshold. Refunds and subsequent levels are not assumed.
    std::vector<int> freePoints(const Book& book,const std::vector<Status>& states)const{
        std::vector<int> free(nodes.size(),-1);
        if(states.size()!=nodes.size())return free;
        for(int i=int(nodes.size())-1;i>=0;--i){
            auto& s=states[i];
            if(s.covered || s.invalid || s.unknown)continue;
            if(auto u=book.findUnit(s.uid))free[i]=u->unspentSp;
            else if(!s.ready && nodes[i].end>i+1 && s.investments.empty()){
                int a=i+1,b=nodes[a].end;
                if(b<nodes[i].end && nodes[b].end==nodes[i].end && free[a]>=0 && free[b]>=0)
                    free[i]=(free[a]+free[b])/2;
            }
        }
        return free;
    }
    // Only already-invested points in the very same talent flow through a
    // normal pairing. Never add unused SP, assume a random wild talent, or
    // count points in one evolution tier toward the next tier.
    struct Joint {
        int node=0,left=0,right=0,goal=0,existing=0,a=0,b=0;
        std::wstring input,output;
        struct Part {int index,sp;bool add;uint32_t active=0;};
        std::vector<Part> parts;
        bool protectedSource=false,single=false,newPath=false,direct=false;
        int spare=-1;
        int total()const{return a+b;}
        int gain()const{return direct?total()/2-existing/2:total()-existing;}
        bool suggested()const{return direct?newPath:(total()>existing || newPath) && existing<goal;}
        std::wstring available()const{
            if(direct || protectedSource || spare<=0 || total()>=goal)return {};
            return L"双亲余点预计 "+std::to_wstring(spare)+L" SP，可补 "+std::to_wstring(std::min(spare,goal-total()))+
                L" 点。其他技能也会用到这份余点。";
        }
        std::wstring label()const{
            if(protectedSource)return L"队员可传";
            return single || direct?L"接入技能":L"双亲传递";
        }
        bool touches(int index)const{
            return node==index || std::any_of(parts.begin(),parts.end(),[&](auto p){return p.index==index;});
        }
        std::wstring summary()const{
            if(direct)return L"可沿这一支保留，子代预计 "+std::to_wstring(total()/2)+L" SP";
            const int missing=std::max(0,goal-total());
            if(single)return L"这一支预计可带 "+std::to_wstring(total())+L" / "+std::to_wstring(goal)+L" SP";
            return L"约 "+std::to_wstring(a)+L"+"+std::to_wstring(b)+L" = "+std::to_wstring(total())+
                L"/"+std::to_wstring(goal)+L" SP"+(missing?L" · 差 "+std::to_wstring(missing):L" · 可达标");
        }
    };
    std::vector<Joint> jointSkills(const Book& book,const SkillContext& ctx,const std::vector<Status>& states,
                                   bool explainActive=false)const{
        std::vector<Joint> result;
        if(states.size()!=nodes.size() || !book.hasProfile() || book.waitingForSave || limited)return result;
        struct Flow {int kept=0,possible=0;bool add=false,carries=false,passes=false;uint32_t active=0;};
        std::vector<const Individual*> party;
        if(explainActive)for(const auto& unit:book.units)
            if(unit.needsConsent() && unit.uid)party.push_back(&unit);
        std::vector<Flow> flow(nodes.size());
        auto free=freePoints(book,states);
        auto marked=[&](int j,const auto& key){
            const auto& keep=nodes[j].keep;
            return std::find(keep.begin(),keep.end(),key)!=keep.end();
        };
        for(int i=0;i<int(nodes.size());++i){
            const auto& n=nodes[i];
            if(n.end<=i+1 || states[i].covered || states[i].ready || states[i].invalid)continue;
            const int left=i+1,right=nodes[left].end;
            if(right>=n.end || nodes[right].end!=n.end)continue; // no four-grandparent shortcuts
            for(const auto& key:n.keep){
                auto rule=ctx.talents.find(key);
                if(rule==ctx.talents.end())continue;
                const bool direct=rule->second.kind==SkillNode::random;
                if(!direct && (rule->second.inputs.size()!=1 || rule->second.requiredSp<=0))continue;
                auto passes=[&](int j){
                    if(auto u=book.findUnit(states[j].source()))return u->hasSkill(key);
                    return marked(j,key) && !states[j].unresolved.contains(key);
                };
                if(!direct && (passes(left) || passes(right)))continue;
                const auto& input=direct?key:rule->second.inputs.front();
                for(int j=n.end-1;j>i;--j){
                    const auto& s=states[j];const auto& node=nodes[j];
                    auto& f=flow[j];f={};
                    if(s.covered || s.invalid)continue;
                    f.add=!marked(j,input);
                    if(f.add && node.keep.size()>=3)continue;
                    if(s.ready){
                        if(auto u=book.findUnit(s.uid);u && u->skillSp(input)>=0){
                            f.kept=f.possible=u->skillSp(input);
                            f.carries=f.passes=true; // zero invested is different from not having the talent
                        }
                    }else if(node.end>j+1){
                        const int a=j+1,b=nodes[a].end;
                        if(b>=node.end || nodes[b].end!=node.end)continue;
                        f.possible=(flow[a].possible+flow[b].possible)/2;
                        f.carries=flow[a].carries || flow[b].carries;
                        f.passes=!f.add && (flow[a].passes || flow[b].passes);
                        if(!f.add)f.kept=(flow[a].kept+flow[b].kept)/2;
                    }
                    // An active party member can explain a missing handoff,
                    // but is never selected by a plan or an apply action.
                    if(!f.carries && s.candidate)
                        for(auto u:party)if(u->uid==s.candidate && u->skillSp(input)>f.possible &&
                            std::all_of(node.keep.begin(),node.keep.end(),[&](auto& k){return u->hasSkill(k);})){
                            f.possible=u->skillSp(input);f.active=u->uid;f.carries=true;
                        }
                }
                if(!flow[left].carries && !flow[right].carries)continue;
                Joint offer;
                offer.direct=direct;
                offer.single=!flow[left].carries || !flow[right].carries;
                const int only=flow[left].carries?left:right;
                if(offer.single && (states[only].ready || flow[only].active))continue;
                offer.newPath=(flow[left].carries && !flow[left].passes) || (flow[right].carries && !flow[right].passes);
                offer.node=i;offer.left=left;offer.right=right;offer.output=key;offer.input=input;
                offer.goal=rule->second.requiredSp;
                offer.existing=flow[left].kept+flow[right].kept;
                offer.a=flow[left].possible;offer.b=flow[right].possible;
                if((!flow[left].carries || free[left]>=0) && (!flow[right].carries || free[right]>=0))
                    offer.spare=(flow[left].carries?free[left]:0)+(flow[right].carries?free[right]:0);
                if(offer.total()>offer.existing && !offer.suggested())continue;
                std::set<uint32_t> active;
                for(int j=i+1;j<n.end;){
                    if(!flow[j].carries){j=nodes[j].end;continue;}
                    const auto uid=flow[j].active;
                    if(uid && !active.insert(uid).second){offer.parts.clear();break;}
                    offer.parts.push_back({j,flow[j].possible,flow[j].add,uid});
                    j=states[j].ready || uid?nodes[j].end:j+1;
                }
                offer.protectedSource=!active.empty();
                if(!offer.parts.empty())result.push_back(std::move(offer));
            }
        }
        return result;
    }
    bool carryTogether(const Joint& offer){
        if(!offer.suggested() || offer.protectedSource || offer.parts.empty())return false;
        for(auto& p:offer.parts)if(p.add && (p.index<=offer.node || p.index>=int(nodes.size()) ||
            nodes[p.index].keep.size()>=3))return false;
        for(auto& p:offer.parts)if(p.add){
            auto& keep=nodes[p.index].keep;
            if(std::find(keep.begin(),keep.end(),offer.input)==keep.end())keep.push_back(offer.input);
        }
        return true;
    }
    void joinAvailable(const Book& book,const Snapshot& snap,const field::Pins& pins,
                       const SkillContext& ctx,const HuntAccess& access){
        if(nodes.size()<5 || nodes.front().keep.empty() || !book.hasProfile() || book.waitingForSave)return;
        auto states=check(book,snap,pins,access,&ctx);
        for(auto& offer:jointSkills(book,ctx,states))if(offer.suggested()){
            Trail candidate=*this;
            if(!candidate.carryTogether(offer))continue;
            auto updated=candidate.check(book,snap,pins,access,&ctx);
            bool same=true;
            for(size_t j=0;j<states.size();++j)
                if(states[j].uid!=updated[j].uid || states[j].ready!=updated[j].ready ||
                   updated[j].invalid || (updated[j].unverified && !states[j].unverified)){same=false;break;}
            if(same){nodes=std::move(candidate.nodes);states=std::move(updated);}
        }
    }
    // Move a tier change ahead of a halving only when two concrete parents
    // already share its input. The same UIDs must still satisfy every branch.
    bool advanceEvolutions(const Book& book,const Snapshot& snap,const field::Pins& pins,
                           const SkillContext& ctx,const HuntAccess& access){
        if(nodes.size()<5 || limited || !book.hasProfile() || book.waitingForSave)return false;
        auto states=check(book,snap,pins,access,&ctx);
        bool changed=false;
        for(const auto& offer:jointSkills(book,ctx,states)){
            if(offer.direct || offer.suggested() || offer.protectedSource || offer.total()>=offer.goal ||
               states[offer.node].unresolved.contains(offer.output))continue;
            int best=-1;
            int bestGap=offer.goal-offer.total();
            int bestEarn=std::max(0,bestGap-std::max(0,offer.spare));
            for(const auto& part:offer.parts){
                const int mid=part.index,a=mid+1;
                const auto& m=nodes[mid];
                if(m.end<=a || states[mid].source() || states[mid].covered || states[mid].invalid || m.practice())continue;
                const int b=nodes[a].end;
                if(b>=m.end || nodes[b].end!=m.end || !states[a].uid || !states[b].uid || states[a].uid==states[b].uid)continue;
                const auto* x=book.findUnit(states[a].uid);const auto* y=book.findUnit(states[b].uid);
                if(!x || !y || x->skillSp(offer.input)<0 || y->skillSp(offer.input)<0 ||
                   x->hasSkill(offer.output) || y->hasSkill(offer.output))continue;
                bool legal=true;
                for(int j=mid;j!=offer.node;j=nodes[j].parent){
                    const auto& pass=nodes[j];
                    if(pass.practice() || states[j].source() ||
                       std::find(pass.keep.begin(),pass.keep.end(),offer.input)==pass.keep.end() ||
                       std::find(pass.keep.begin(),pass.keep.end(),offer.output)!=pass.keep.end()){legal=false;break;}
                    // Another requested tree might need the lower tier to survive.
                    for(auto& [key,inputs]:states[pass.parent].inputs)if(key!=offer.output && key!=offer.input)
                        for(auto& [source,input]:inputs)if(source==j && input==offer.input)legal=false;
                }
                if(!legal || std::find(nodes[offer.node].keep.begin(),nodes[offer.node].keep.end(),offer.input)!=
                            nodes[offer.node].keep.end())continue;
                const int gap=std::max(0,offer.goal-x->skillSp(offer.input)-y->skillSp(offer.input));
                ParentPoints pool(x->unspentSp,y->unspentSp);
                for(auto& need:states[mid].investments)
                    pool.spend(need.target-need.spent,need.carriers.size()==2?3:need.carriers.front()==a?1:2);
                const int earn=pool.spend(gap,3).remaining();
                // Don't throw away a richer later partner. With an unknown
                // balance, compare invested points only.
                const bool comparable=offer.spare>=0 && x->unspentSp>=0 && y->unspentSp>=0;
                if(gap>bestGap || (comparable && earn>bestEarn) ||
                   (gap==bestGap && (!comparable || earn>=bestEarn) && (!offer.single || best>=0)))continue;
                best=mid;bestGap=gap;bestEarn=earn;
            }
            if(best<0)continue;
            Trail next=*this;
            for(int j=best;j!=offer.node;j=nodes[j].parent){
                auto& keep=next.nodes[j].keep;
                std::replace(keep.begin(),keep.end(),offer.input,offer.output);
            }
            for(int j=best+1;j<nodes[best].end;j=nodes[j].end){
                auto& keep=next.nodes[j].keep;
                if(keep.size()<3 && std::find(keep.begin(),keep.end(),offer.input)==keep.end())keep.push_back(offer.input);
            }
            auto after=next.check(book,snap,pins,access,&ctx);
            bool valid=after[best].points.contains(offer.output) && after[offer.node].inputs.contains(offer.output);
            for(size_t j=0;j<after.size() && valid;++j){
                if(after[j].source()!=states[j].source() || after[j].ready!=states[j].ready ||
                   after[j].invalid || (after[j].unverified && !states[j].unverified))valid=false;
                for(auto& [key,source]:after[j].unresolved)if(!states[j].unresolved.contains(key))valid=false;
            }
            if(valid){nodes=std::move(next.nodes);states=std::move(after);changed=true;}
        }
        return changed;
    }
    void planTransfers(const Book& book,const Snapshot& snap,const field::Pins& pins,
                       const SkillContext& ctx,const HuntAccess& access){
        joinAvailable(book,snap,pins,ctx,access);
        advanceEvolutions(book,snap,pins,ctx,access);
    }
    std::set<int> trace(const std::vector<Status>& state,int origin,const std::wstring& skill)const{
        std::set<int> path;
        if(nodes.size()!=state.size() || origin<0 || origin>=int(nodes.size()) || skill.empty())return path;
        std::vector<std::pair<int,std::wstring>> pending={{origin,skill}};
        std::set<std::pair<int,std::wstring>> seen;
        while(!pending.empty()){
            auto item=std::move(pending.back());pending.pop_back();
            if(!seen.insert(item).second)continue;
            auto& [idx,key]=item;
            for(int k=idx;k>=origin;k=nodes[k].parent)path.insert(k);
            const auto& inputs=state[idx].inputs;
            if(auto it=inputs.find(key);it!=inputs.end())
                pending.insert(pending.end(),it->second.begin(),it->second.end());
        }
        return path;
    }
    int nextIndex(const std::vector<Status>& state)const{
        int end=nodes[anchor].end;
        if(state[anchor].covered || state[anchor].ready)return anchor;
        for(int i=anchor;i<end;++i)if(state[i].invalid)return i;
        for(int i=anchor;i<end;++i)if(state[i].materials)return i;
        for(int i=anchor;i<end;++i)if(state[i].choosePair)return i;
        for(int i=anchor;i<end;++i)if(state[i].candidate)return i;
        for(int i=anchor;i<end;++i)if(state[i].ready && !state[i].action.empty())return i;
        for(int i=anchor;i<end;++i)if(!state[i].action.empty())return i;
        for(int i=anchor;i<end;++i)if(state[i].checkSkills || state[i].catchable())return i;
        for(int i=anchor;i<end;++i)if(!state[i].covered && !state[i].ready && nodes[i].end==i+1)return i;
        return anchor;
    }
    std::wstring nextStep(const Book& book,const std::vector<Status>& state)const{
        int i=nextIndex(state);
        const auto& st=state[i];
        auto name=book.name(nodes[i].id);
        if(st.covered)return st.deferred?L"上代在出战队 · 请先选择是否使用":L"上代已持有 · 这条分支可跳过";
        if(st.choosePair)return L"确认亲本 "+book.name(nodes[i+1].id)+L" × "+book.name(nodes[nodes[i+1].end].id);
        if(st.materials){
            int a=i+1,b=nodes[a].end;
            return L"核对配种 "+book.name(nodes[a].id)+L" × "+book.name(nodes[b].id);
        }
        if(st.candidate)return L"确认是否用 "+name+L" #"+std::to_wstring(st.candidate)+L" 作亲本";
        if(!st.unavailable.empty())return name+L" · "+st.unavailable;
        if(!st.action.empty())return name+L" · "+st.action;
        if(st.ready)return L"已持有 "+name;
        if(st.catchable())return name+L" · "+st.place;
        return name+L" · "+st.label(nodes[i].end>i+1);
    }
    std::vector<int> visible()const{
        std::vector<int> result;
        for(int i=0;i<int(nodes.size());) {
            result.push_back(i);i=nodes[i].folded?nodes[i].end:i+1;
        }
        return result;
    }
    int anchor=0;
    // Which talents could reach a requested evolution along this path?
    std::set<std::wstring> usefulSkills(int index,const SkillContext& ctx,int distance=0)const{
        std::set<std::wstring> keys;
        for(int j=index;j>=0;j=nodes[j].parent,++distance){
            for(auto key:nodes[j].keep){
                keys.insert(key);
                for(int k=0;k<distance;++k){
                    auto rule=ctx.talents.find(key);
                    if(rule==ctx.talents.end() || rule->second.inputs.size()!=1 || !rule->second.requiredSp)break;
                    key=rule->second.inputs.front();keys.insert(key);
                }
            }
            // A full intermediate can only pass one of its three existing goals.
            if(nodes[j].keep.size()>=3)break;
        }
        return keys;
    }
    const Recipe* flexibleSlot(const Book& book,int index)const{
        if(index<=0 || index>=int(nodes.size()))return nullptr;
        const int parent=nodes[index].parent;
        if(parent<0 || parent>=index || nodes[parent].practice())return nullptr;
        const int a=parent+1,b=nodes[a].end;
        if(b>=nodes[parent].end || nodes[b].end!=nodes[parent].end || (index!=a && index!=b))return nullptr;
        const auto mate=nodes[index==a?b:a].id;
        for(const auto& r:book.entries.at(nodes[parent].id).recipes)
            if((r.parents.empty() || (r.parents.size()==1 && r.parents.front()==mate)) &&
               book.matches(r,nodes[index].id,mate))return &r;
        return nullptr;
    }
    bool practiceMate(int index)const{
        if(index<=0 || index>=int(nodes.size()))return false;
        const int p=nodes[index].parent;
        return p>=0 && nodes[p].practice() && nodes[p+1].end==index && nodes[p+1].id==nodes[p].id;
    }
    bool compatible(const Book& book,int index,Species other)const{
        if(index<=0 || index>=int(nodes.size()) || !book.entries.contains(other) || upstream.contains(other))return false;
        int parent=nodes[index].parent,a=parent+1,b=nodes[a].end;
        if(b>=nodes[parent].end || nodes[b].end!=nodes[parent].end || (index!=a && index!=b))return false;
        if(nodes[parent].practice())return practiceMate(index);
        for(int p=parent;p>=0;p=nodes[p].parent)if(nodes[p].id==other)return false;
        const auto mate=nodes[index==a?b:a].id;
        auto& recipes=book.entries.at(nodes[parent].id).recipes;
        return std::any_of(recipes.begin(),recipes.end(),[&](const Recipe& r){return book.matches(r,other,mate);});
    }
    struct Material {
        Species id=0;
        int owned=0,free=0,points=-1,level=-1;
        uint32_t uid=0;
        std::wstring skill,chance;
    };
    std::vector<Material> alternatives(const Book& book,const Snapshot& snap,const field::Pins& pins,
                                       const SkillContext& ctx,const HuntAccess& access,const std::vector<Status>& states,
                                       const std::wstring& partnerSkill={})const{
        std::vector<Material> options;
        if(focus<=0 || focus>=int(nodes.size()) || nodes.size()!=states.size())return options;
        const auto& n=nodes[focus];
        Supply spare(book,snap,pins,nodes.front().id,nodes.front().practice());
        spare.protect(book,team);
        for(int j=1;j<int(nodes.size());++j)if((j<focus || j>=n.end) && states[j].ready){
            --spare.available[nodes[j].id];
            if(states[j].uid)spare.blocked.insert(states[j].uid);
        }
        const auto relevant=usefulSkills(focus,ctx);
        std::map<Species,Material> candidates;
        for(const auto& [sp,entry]:book.entries)if((sp!=n.id || !partnerSkill.empty()) && compatible(book,focus,sp)){
            auto& m=candidates[sp];m.id=sp;
            if(!book.waitingForSave){
                m.owned=snap.lookup(sp).owned.value_or(0);m.free=std::max(0,spare.available[sp]);
            }
            if(!m.free && !access.estimated && access.places.contains(sp))
                for(const auto& key:relevant)if(randomSource(ctx,sp,key) &&
                    !access.placeFor(sp,{key}).empty()){m.chance=key;break;}
        }
        if(book.hasProfile())for(const auto& unit:book.units){
            auto it=candidates.find(unit.species);
            if(it==candidates.end() || !it->second.free || !spare.usable(unit))continue;
            if(!std::all_of(n.keep.begin(),n.keep.end(),[&](auto& key){return unit.hasSkill(key);}))continue;
            if(!partnerSkill.empty()){
                if(unit.uid==states[focus].source() || unit.skillSp(partnerSkill)<0)continue;
                auto& m=it->second;
                auto rank=[&](const Individual& possible){
                    int invested=possible.skillSp(partnerSkill);
                    return std::tuple(invested+std::max(0,possible.unspentSp),invested,possible.level);
                };
                if(!m.uid || rank(unit)>rank(*book.findUnit(m.uid))){
                    m.uid=unit.uid;m.level=unit.level;m.skill=partnerSkill;m.points=unit.skillSp(partnerSkill);
                }
                continue;
            }
            int sp=-1;
            std::wstring key;
            for(const auto& s:unit.skills)if(relevant.contains(s.name) && s.sp>sp){sp=s.sp;key=s.name;}
            auto& m=it->second;
            if(!m.uid || std::tie(sp,unit.level)>std::tie(m.points,m.level)){
                m.uid=unit.uid;m.level=unit.level;m.points=sp;m.skill=key;
            }
        }
        for(auto& [id,m]:candidates)if(partnerSkill.empty() || m.uid)options.push_back(std::move(m));
        auto rank=[&](const Material& m){
            const bool rare=book.precious(m.id);
            const int tier=m.points>=0?0:m.uid?1:m.free?2:m.owned?5:
                           !access.estimated && access.places.contains(m.id)?3:4;
            return std::tuple(tier+(rare?6:0),-m.points,m.chance.empty(),-m.level,m.id);
        };
        std::sort(options.begin(),options.end(),[&](auto& a,auto& b){return rank(a)<rank(b);});
        return options;
    }
    bool replaceBranch(int index,const Trail& branch){
        if(index<0 || index>=int(nodes.size()) || branch.nodes.empty() || branch.limited)return false;
        const int end=nodes[index].end,parent=nodes[index].parent,depth=nodes[index].depth;
        const int delta=int(branch.nodes.size())-(end-index);
        if(int(nodes.size())+delta>cap)return false;
        for(int p=parent;p>=0;p=nodes[p].parent){
            if(nodes[p].practice() && branch.nodes.size()==1 && branch.nodes.front().id==nodes[p].id)continue;
            if(std::any_of(branch.nodes.begin(),branch.nodes.end(),[&](const Node& n){return n.id==nodes[p].id;}))return false;
        }
        for(int p=parent;p>=0;p=nodes[p].parent)nodes[p].end+=delta;
        for(int j=end;j<int(nodes.size());++j){
            nodes[j].end+=delta;
            if(nodes[j].parent>=end)nodes[j].parent+=delta;
        }
        nodes.erase(nodes.begin()+index,nodes.begin()+end);
        nodes.insert(nodes.begin()+index,branch.nodes.begin(),branch.nodes.end());
        for(int j=index;j<end+delta;++j){
            auto& n=nodes[j];n.depth+=depth;n.end+=index;
            n.parent=j==index?parent:n.parent+index;
        }
        if(anchor>=end)anchor+=delta;
        else if(anchor>=index)anchor=index;
        offset=0;focus=index;
        return true;
    }
    bool save(const std::filesystem::path& path)const{
        if(path.empty())return false;
        auto tmp=path;tmp+=L".tmp";
        std::ofstream out(tmp);
        const bool withTeam=!nodes.empty() && team.active();
        const bool withRemakes=withTeam || std::any_of(nodes.begin(),nodes.end(),[](auto& n){return n.remakeCount>0;});
        const bool withAim=withRemakes || (!nodes.empty() && (!aim.full.empty() || !aim.tree.empty()));
        out<<(withTeam?(team.carrier?"TRAIL6 ":"TRAIL5 "):withRemakes?"TRAIL4 ":withAim?"TRAIL3 ":"TRAIL2 ")<<nodes.size()<<' '<<focus<<' '<<offset<<' '<<anchor<<' '<<estimated<<' '<<limited<<'\n';
        if(withTeam){
            out<<team.size<<' '<<team.keep.size();
            for(auto [uid,id]:team.keep)out<<' '<<uid<<' '<<id;
            out<<'\n';
        }
        if(withAim){
            out<<int(aim.depth)<<' '<<std::quoted(field::Pins::toUtf8(aim.tree))<<' '
               <<std::quoted(field::Pins::toUtf8(aim.move))<<' '<<aim.sp<<' '<<aim.full.size();
            for(const auto& key:aim.full)out<<' '<<std::quoted(field::Pins::toUtf8(key));
            out<<'\n';
        }
        for(auto& n:nodes){
            out<<n.id<<' '<<n.parent<<' '<<n.folded<<' '<<std::quoted(field::Pins::toUtf8(n.note))<<' '
               <<std::quoted(field::Pins::toUtf8(n.place))<<' '<<n.keep.size();
            for(auto& k:n.keep)out<<' '<<std::quoted(field::Pins::toUtf8(k));
            out<<' '<<n.preferred;
            if(withRemakes){
                out<<' '<<n.remakeCount<<' '<<n.priorUnits.size();
                for(auto uid:n.priorUnits)out<<' '<<uid;
            }
            out<<'\n';
        }
        out.close();
        return out && MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING);
    }
    bool load(const std::filesystem::path& path,const Book& b){
        std::ifstream in(path);
        Trail t;std::string tag;int count;
        if(!(in>>tag>>count>>t.focus>>t.offset>>t.anchor>>t.estimated>>t.limited) || (tag!="TRAIL1" && tag!="TRAIL2" && tag!="TRAIL3" && tag!="TRAIL4" && tag!="TRAIL5" && tag!="TRAIL6") ||
           count<0 || count>cap || t.offset<0 || t.offset>count || t.focus<0 || t.anchor<0 ||
           (count?(t.focus>=count || t.anchor>=count):(t.focus || t.anchor)))return false;
        if(tag=="TRAIL5" || tag=="TRAIL6"){
            t.team.carrier=tag=="TRAIL6";
            int n;
            // Four target bodies, plus at most two parents per talent.
            if(!(in>>t.team.size>>n) || unsigned(t.team.size)>2 || unsigned(n)>4+12*2)return false;
            for(int i=0;i<n;++i){
                uint32_t uid;Species id;
                if(!(in>>uid>>id) || !uid || !b.entries.contains(id) || !t.team.keep.emplace(uid,id).second)return false;
            }
            tag="TRAIL4";
        }
        if(tag=="TRAIL3" || tag=="TRAIL4"){
            std::string tree,move;int depthIndex,size;
            if(!count || !(in>>depthIndex>>std::quoted(tree)>>std::quoted(move)>>t.aim.sp>>size) ||
               unsigned(depthIndex)>complete || unsigned(size)>3 || unsigned(t.aim.sp)>9999)return false;
            t.aim.depth=Depth(depthIndex);t.aim.tree=field::Pins::fromUtf8(tree);t.aim.move=field::Pins::fromUtf8(move);
            for(int j=0;j<size;++j){
                std::string key;if(!(in>>std::quoted(key)) || key.empty())return false;
                t.aim.full.push_back(field::Pins::fromUtf8(key));
            }
        }
        for(int i=0;i<count;++i){
            Node n;std::string note,place;int size;
            if(!(in>>n.id>>n.parent>>n.folded>>std::quoted(note)>>std::quoted(place)>>size) ||
                !b.entries.contains(n.id) || size<0 || size>32 || (i?(n.parent<0 || n.parent>=i):n.parent!=-1))return false;
            // A preorder stream cannot re-enter a subtree after its next sibling.
            int ancestor=i-1;
            while(ancestor>n.parent)ancestor=t.nodes[ancestor].parent;
            if(ancestor!=n.parent)return false;
            n.note=field::Pins::fromUtf8(note);n.place=field::Pins::fromUtf8(place);
            for(int j=0;j<size;++j){
                std::string key;if(!(in>>std::quoted(key)))return false;
                auto skill=field::Pins::fromUtf8(key);
                if(skill.empty())return false;
                n.keep.push_back(std::move(skill));
            }
            if(tag!="TRAIL1" && !(in>>n.preferred))return false;
            if(tag=="TRAIL4"){
                int num;
                if(!(in>>n.remakeCount>>num) || unsigned(n.remakeCount)>99999 || unsigned(num)>4096 ||
                   (num && !n.remakeCount) || (n.remakeCount && n.preferred))return false;
                std::set<uint32_t> seen;
                for(int j=0;j<num;++j){
                    uint32_t uid;
                    if(!(in>>uid) || !uid || !seen.insert(uid).second)return false;
                    n.priorUnits.push_back(uid);
                }
            }
            n.end=i+1;n.depth=i?t.nodes[n.parent].depth+1:0;
            t.nodes.push_back(std::move(n));
        }
        if(!(in>>std::ws).eof())return false;
        if(tag=="TRAIL3" || tag=="TRAIL4"){
            const auto& goal=t.nodes.front().keep;
            if((t.aim.depth==speciesOnly && !goal.empty()) ||
               (t.aim.depth==practical && (goal.size()!=1 || goal.front()!=t.aim.tree)) ||
               (t.aim.depth==complete && goal!=t.loadout()) ||
               (t.aim.depth==complete && !t.aim.tree.empty() && std::find(t.loadout().begin(),t.loadout().end(),t.aim.tree)==t.loadout().end()))return false;
        }
        for(int i=count-1;i>0;--i){
            auto& parent=t.nodes[t.nodes[i].parent];
            parent.end=std::max(parent.end,t.nodes[i].end);
        }
        for(int i=0;i<count;++i)if(t.nodes[i].remakeCount && t.nodes[i].end==i+1)return false;
        *this=std::move(t);return true;
    }
    // Keep the exact parents selected by the team search, including its intermediate.
    bool follow(const Book& book,const SkillContext& ctx,Species target,Species middle,
                const std::vector<Individual>& parents,const std::vector<std::wstring>& skills){
        if(parents.size()!=(middle?3u:2u))return false;
        auto valid=[&](Species result,Species a,Species b){
            if(!book.entries.contains(result))return false;
            const auto& recipes=book.entries.at(result).recipes;
            return std::any_of(recipes.begin(),recipes.end(),[&](const Recipe& r){
                return r.condition.empty() && book.matches(r,a,b);
            });
        };
        if(!valid(middle?middle:target,parents[0].species,parents[1].species) ||
           (middle && !valid(target,middle,parents[2].species)))return false;
        Trail t;
        auto append=[&](Species id,int parent,int end){
            auto& n=t.nodes.emplace_back();n.id=id;n.parent=parent;n.end=end;
            n.depth=parent<0?0:t.nodes[parent].depth+1;n.note=L"配种";
        };
        append(target,-1,middle?5:3);t.nodes.front().keep=skills;
        if(middle)append(middle,0,4);
        for(size_t i=0;i<parents.size();++i){
            const auto& u=parents[i];
            append(u.species,middle && i<2?1:0,int(t.nodes.size())+1);
            t.nodes.back().preferred=u.uid;t.nodes.back().note=u.uid?L"使用牧场个体":L"可捕获";
        }
        for(const auto& key:skills){
            auto innate=[&](Species id){
                if(!ctx.talents.contains(key))return false;
                const auto& s=ctx.talents.at(key);
                return s.kind==SkillNode::basic && std::find(s.owners.begin(),s.owners.end(),id)!=s.owners.end();
            };
            if(innate(target))continue;
            if(middle && parents[2].hasSkill(key)){t.nodes[4].keep.push_back(key);continue;}
            if(middle)t.nodes[1].keep.push_back(key);
            if(middle && innate(middle))continue;
            int side=parents[1].hasSkill(key) && (!parents[0].hasSkill(key) ||
                parents[1].skillSp(key)>parents[0].skillSp(key))?1:0;
            if(!parents[side].hasSkill(key))return false;
            t.nodes[(middle?2:1)+side].keep.push_back(key);
        }
        *this=std::move(t);return true;
    }
    // Compare legal pairs as individuals. Two skills on two copies of the same
    // species cannot be credited to a single parent slot.
    bool skilledPair(const Book& book,const Supply& supply,const SkillContext& ctx,
                     Species target,const std::vector<std::wstring>& wanted){
        if(wanted.empty() || wanted.size()>3 || !book.hasProfile())return false;
        const auto& recipes=book.entries.at(target).recipes;
        std::map<Species,std::vector<const Individual*>> byId;
        std::map<std::string,std::vector<const Individual*>> byFamily;
        for(const auto& u:book.units)if(u.species!=target && supply.usable(u) && book.entries.contains(u.species) &&
            supply.available.contains(u.species) && supply.available.at(u.species)>0){
            byId[u.species].push_back(&u);byFamily[book.entries.at(u.species).family].push_back(&u);
        }
        std::optional<std::tuple<int,int,int,int,int,int,int>> best;
        for(size_t ri=0;ri<recipes.size();++ri){
            const auto& r=recipes[ri];
            if((book.chosen.contains(target) && book.chosen.at(target)!=ri) || !r.condition.empty() || r.parents.size()>2)continue;
            const auto& left=r.parents.empty()?byFamily[r.a]:byId[r.parents[0]];
            const auto& right=r.parents.size()==2?byId[r.parents[1]]:byFamily[r.b];
            for(auto a:left)for(auto b:right){
                if(a->uid==b->uid || (a->species==b->species && supply.available.at(a->species)<2) ||
                   !book.matches(r,a->species,b->species))continue;
                std::vector<std::wstring> carry;
                std::map<std::wstring,std::pair<int,unsigned>> needs;
                int direct=0,gap=0,invested=0;bool ok=true;
                auto include=[&](const std::wstring& key){
                    if(std::find(carry.begin(),carry.end(),key)==carry.end())carry.push_back(key);
                };
                for(const auto& key:wanted){
                    const auto it=ctx.talents.find(key);
                    if(it!=ctx.talents.end() && it->second.kind==SkillNode::basic &&
                       std::find(it->second.owners.begin(),it->second.owners.end(),target)!=it->second.owners.end())continue;
                    if(a->hasSkill(key) || b->hasSkill(key)){
                        ++direct;include(key);invested+=std::max(a->skillSp(key),b->skillSp(key));continue;
                    }
                    if(it==ctx.talents.end() || it->second.inputs.empty()){ok=false;break;}
                    const auto& rule=it->second;
                    std::vector<std::pair<int,size_t>> inputs;
                    for(size_t i=0;i<rule.inputs.size();++i){
                        const auto& sub=rule.inputs[i];
                        int x=a->skillSp(sub),y=b->skillSp(sub);
                        if(x<0 && y<0)continue;
                        int need=rule.requiredSp?rule.requiredSp:ctx.talents.contains(sub)?ctx.talents.at(sub).maxSp:0;
                        if(!need)continue;
                        if(rule.inputs.size()==1 && ((x<0 && a->hasSkill(sub)) || (y<0 && b->hasSkill(sub))))continue;
                        int paid=rule.inputs.size()==1 && rule.requiredSp?std::max(0,x)+std::max(0,y):std::max(x,y);
                        inputs.emplace_back(std::max(0,need-paid),i);
                    }
                    size_t count=rule.optionalPair()?2:rule.inputs.size();
                    if(inputs.size()<count || (rule.kind==SkillNode::requiredPair && inputs.front().second!=0)){ok=false;break;}
                    std::sort(inputs.begin()+int(rule.kind==SkillNode::requiredPair),inputs.end());
                    for(size_t i=0;i<count;++i){
                        const auto& input=rule.inputs[inputs[i].second];
                        include(input);
                        const int x=a->skillSp(input),y=b->skillSp(input);
                        const unsigned mask=rule.inputs.size()==1 && rule.requiredSp?
                            unsigned(x>=0)+2u*unsigned(y>=0):(x>=y?1u:2u);
                        auto& need=needs[input];
                        if(!need.second || inputs[i].first>need.first)need={inputs[i].first,mask};
                    }
                }
                if(!ok)continue;
                ParentPoints points(a->unspentSp,b->unspentSp);
                for(unsigned mask=1;mask<=3;++mask)for(const auto& [key,need]:needs)if(need.second==mask){
                    points.spend(need.first,mask);gap+=need.first;
                }
                auto score=std::tuple(-book.materialPenalty(a->species,true)-book.materialPenalty(b->species,true),
                                      -points.total(),-points.peak(),direct,-gap,invested,std::min(10,a->level)+std::min(10,b->level));
                if(best && *best>=score)continue;
                if(follow(book,ctx,target,0,{*a,*b},carry)){
                    nodes.front().keep=wanted;
                    for(const auto& [input,need]:needs)if(need.second==3)for(int j:{1,2}){
                        auto& keep=nodes[j].keep;
                        if(keep.size()<3 && std::find(keep.begin(),keep.end(),input)==keep.end())keep.push_back(input);
                    }
                    best=score;
                }
            }
        }
        return best.has_value();
    }
    // Each bit represents one requested tree. Carry paid points separately
    // from possession so we can rank a pair before committing its hand-offs.
    bool skillChain(const Book& book,const Supply& supply,const SkillContext& ctx,
                    Species goal,const std::vector<std::wstring>& wanted,int budget=4,
                    const std::set<uint32_t>& previouslyUsed={}){
        if(wanted.empty() || wanted.size()>3 || !book.hasProfile())return false;
        constexpr int maxSteps=4;
        budget=std::min(maxSteps,budget);
        if(budget<2)return false;
        struct Candidate {
            unsigned mask=0,direct=0,unknown=0;
            std::vector<Node> path;
            std::array<Species,maxSteps+1> ids{};
            std::array<uint32_t,maxSteps+1> uids{};
            std::array<int,3> paid{},early{-1,-1,-1};
            std::array<int,2> earlyFree{};
            int free=0,penalty=0,earn=0,peak=0,gap=0,score=0,reused=0;
            auto rank()const{return std::tuple(-penalty,!(unknown&~direct),-earn,-peak,-gap,score,reused);}
        };
        using Layer=std::map<Species,std::vector<Candidate>>;
        std::array<Layer,maxSteps+1> pool;
        // Bound the forward search by what could feed the goal in the
        // remaining pairings. Rank and individual checks still happen on join.
        std::array<std::set<Species>,maxSteps> reachable;
        reachable[0].insert(goal);
        for(int d=1;d<budget;++d){
            reachable[d]=reachable[d-1];
            std::set<std::string> families;
            for(auto id:reachable[d-1]){
                const auto& recipes=book.entries.at(id).recipes;
                for(size_t ri=0;ri<recipes.size();++ri){
                    const auto& r=recipes[ri];
                    if(!r.condition.empty() || r.parents.size()>2 || (book.chosen.contains(id) && book.chosen.at(id)!=ri))continue;
                    reachable[d].insert(r.parents.begin(),r.parents.end());
                    if(r.parents.empty())families.insert(r.a);
                    if(r.parents.size()<2)families.insert(r.b);
                }
            }
            for(const auto& [id,e]:book.entries)if(families.contains(e.family))reachable[d].insert(id);
        }
        const unsigned all=(1u<<wanted.size())-1;
        std::map<Species,std::vector<std::wstring>> innate;
        for(const auto& key:wanted){
            auto it=ctx.talents.find(key);if(it==ctx.talents.end())return false;
            const auto& rule=it->second;
            for(const auto& name:{key,rule.inputs.size()==1?rule.inputs[0]:std::wstring{}}){
                if(name.empty() || !ctx.talents.contains(name))continue;
                const auto& talent=ctx.talents.at(name);
                if(talent.kind==SkillNode::basic)for(auto id:talent.owners)innate[id].push_back(name);
            }
        }
        auto learn=[&](Candidate& c,Node& n,const Individual* u){
            for(size_t j=0;j<wanted.size();++j){
                const auto& key=wanted[j];const auto& rule=ctx.talents.at(key);
                auto has=[&](const std::wstring& k){
                    if(u)return u->hasSkill(k);
                    if(!innate.contains(n.id))return false;
                    auto& list=innate.at(n.id);return std::find(list.begin(),list.end(),k)!=list.end();
                };
                if(has(key)){n.keep.push_back(key);c.score+=500;c.direct|=1u<<j;}
                else if(rule.inputs.size()==1 && rule.requiredSp && has(rule.inputs[0])){
                    n.keep.push_back(rule.inputs[0]);
                    if(u){
                        const auto points=u->skillSp(rule.inputs[0]);
                        if(points<0)c.unknown|=1u<<j;
                        c.paid[j]=std::max(0,points);
                    }
                }
                else continue;
                if(u)c.score+=std::max(0,u->skillSp(n.keep.back()));
                c.mask|=1u<<j;
            }
        };
        std::array<int,3> thresholds{};
        for(size_t j=0;j<wanted.size();++j)thresholds[j]=ctx.talents.at(wanted[j]).requiredSp;
        auto price=[&](Candidate& c,const Candidate& a,const Candidate& b){
            const Candidate* sides[]={&a,&b};
            ParentPoints finalPair(a.free,b.free);
            ParentPoints earlyPair[]={ParentPoints(a.earlyFree[0],a.earlyFree[1]),ParentPoints(b.earlyFree[0],b.earlyFree[1])};
            int bill[4]{};
            for(size_t j=0;j<wanted.size();++j){
                unsigned bit=1u<<j;
                if((c.direct&bit) || !thresholds[j])continue;
                const unsigned mask=unsigned((a.mask&bit)!=0)+2u*unsigned((b.mask&bit)!=0);
                if(!mask){c.unknown|=bit;continue;}
                const int late=std::max(0,thresholds[j]-a.paid[j]-b.paid[j]);
                int best=late,who=-1;
                for(int side=0;side<2;++side)if(sides[side]->early[j]>=0){
                    const int gap=std::max(0,thresholds[j]-sides[side]->early[j]);
                    auto now=earlyPair[side],later=finalPair;
                    if((gap<best || (gap==best && mask!=3 && who<0)) &&
                       now.spend(gap,3).remaining()<=later.spend(late,mask).remaining()){
                        best=gap;who=side;
                    }
                }
                if(who>=0){
                    earlyPair[who].spend(best,3);
                    // Only the unused portion can reach a later tier.
                    finalPair.free[who]=(earlyPair[who].free[0]+earlyPair[who].free[1])/2;
                }
                else bill[mask]+=best;
                c.gap+=best;
            }
            for(unsigned mask=1;mask<=3;++mask)finalPair.spend(bill[mask],mask);
            c.earn=finalPair.total()+earlyPair[0].total()+earlyPair[1].total();
            c.peak=std::max({finalPair.peak(),earlyPair[0].peak(),earlyPair[1].peak()});
        };
        auto insert=[](std::vector<Candidate>& group,Candidate c){
            int count=0;Candidate* worst=nullptr;
            for(auto& other:group)if(other.mask==c.mask){
                ++count;if(!worst || other.rank()<worst->rank())worst=&other;
            }
            if(count<3)group.push_back(std::move(c));
            else if(c.rank()>worst->rank())*worst=std::move(c);
        };
        for(const auto& u:book.units)if(u.species!=goal && supply.usable(u) && supply.available.contains(u.species) &&
            supply.available.at(u.species)>0 && book.entries.contains(u.species)){
            Candidate c;Node leaf;leaf.id=u.species;leaf.end=1;leaf.note=L"使用牧场个体";leaf.preferred=u.uid;
            c.ids[0]=u.species;c.uids[0]=u.uid;c.score=std::min(10,u.level);
            c.penalty=book.materialPenalty(u.species,true);
            c.free=std::max(0,u.unspentSp);
            learn(c,leaf,&u);
            for(size_t j=0;j<wanted.size();++j)if((c.mask&~c.direct)&(1u<<j))
                c.gap+=std::max(0,thresholds[j]-c.paid[j]);
            c.earn=std::max(0,c.gap-c.free);
            // Only in the explicit party comparison, rank a second carrier
            // by what it contributes. Prefer a spare when the gain is zero.
            if(u.needsConsent())c.score-=supply.compareParty && !leaf.keep.empty()?1:1000;
            c.reused=previouslyUsed.contains(u.uid);
            c.path.push_back(std::move(leaf));insert(pool[0][u.species],std::move(c));
        }
        if(pool[0].empty())return false;
        for(auto& [id,group]:pool[0])std::stable_sort(group.begin(),group.end(),
            [](const Candidate& a,const Candidate& b){return a.rank()>b.rank();});
        for(int steps=1;steps<=budget;++steps){
            for(const auto& [id,e]:book.entries){
                if((id==goal && steps==1) || !reachable[budget-steps].contains(id) || upstream.contains(id))continue;
                for(size_t ri=0;ri<e.recipes.size();++ri){
                    const auto& r=e.recipes[ri];
                    if(!r.condition.empty() || r.parents.size()>2 || (book.chosen.contains(id) && book.chosen.at(id)!=ri))continue;
                    for(int cost=0;cost<steps;++cost){
                        auto& left=pool[cost];auto& right=pool[steps-1-cost];
                        for(const auto& [x,xs]:left){
                            if(x==id || (r.parents.empty()?book.entries.at(x).family!=r.a:r.parents[0]!=x))continue;
                            for(const auto& [y,ys]:right){
                                if(y==id || !book.matches(r,x,y))continue;
                                for(const auto& a:xs)for(const auto& b:ys){
                                    if(id==goal && !innate.contains(id) && (a.mask|b.mask)!=all)continue;
                                    Candidate c;c.mask=a.mask|b.mask;c.score=a.score+b.score;c.reused=a.reused+b.reused;
                                    Node root;root.id=id;root.end=2*steps+1;root.note=L"配种";
                                    learn(c,root,nullptr);
                                    // The other parent can provide the entire
                                    // loadout. Keep plain parents of the goal
                                    // without expanding every plain ancestry.
                                    if((id==goal && c.mask!=all) || (id!=goal && !c.mask && !reachable[1].contains(id)))continue;
                                    bool valid=true;int k=0;
                                    for(auto p:{&a,&b})for(int j=0;j<=maxSteps && p->uids[j];++j){
                                        if(p->ids[j]==id || std::find(c.uids.begin(),c.uids.end(),p->uids[j])!=c.uids.end() ||
                                           std::count(c.ids.begin(),c.ids.end(),p->ids[j])>=supply.available.at(p->ids[j]))valid=false;
                                        c.ids[k]=p->ids[j];c.uids[k++]=p->uids[j];
                                    }
                                    if(!valid)continue;
                                    c.penalty=a.penalty+b.penalty;
                                    c.direct|=a.direct|b.direct;c.unknown|=a.unknown|b.unknown;
                                    c.free=(a.free+b.free)/2;
                                    if(id==goal)price(c,a,b);
                                    else for(size_t j=0;j<wanted.size();++j){
                                        c.paid[j]=(a.paid[j]+b.paid[j])/2;
                                        if(steps==1 && (a.mask&b.mask&~c.direct&(1u<<j))){
                                            c.early[j]=a.paid[j]+b.paid[j];
                                            c.earlyFree={a.free,b.free};
                                        }
                                    }
                                    if(id==goal)root.keep=wanted;
                                    else for(auto p:{&a,&b})for(const auto& skill:p->path[0].keep)
                                        if(std::find(root.keep.begin(),root.keep.end(),skill)==root.keep.end())root.keep.push_back(skill);
                                    if(root.keep.size()>3)continue;
                                    c.path.push_back(std::move(root));
                                    for(auto p:{&a,&b}){
                                        int start=int(c.path.size());
                                        for(auto node:p->path){
                                            node.parent=node.parent<0?0:start+node.parent;
                                            node.end+=start;++node.depth;c.path.push_back(std::move(node));
                                        }
                                    }
                                    insert(pool[steps][id],std::move(c));
                                }
                            }
                        }
                    }
                }
            }
            if(pool[steps].contains(goal)){
                auto& options=pool[steps].at(goal);
                nodes=std::max_element(options.begin(),options.end(),[](const auto& a,const auto& b){return a.rank()<b.rank();})->path;
                return true;
            }
        }
        return false;
    }
    // A long, partly wild route can still use a confirmed skill carrier. Replace
    // one uncommitted leaf with stock or a single legal pair from spare stock.
    // Keep the existing recipe at its parent and the skill slots on every edge.
    void connectEvolution(const Book& book,const Snapshot& snap,const field::Pins& pins,
                          const SkillContext& ctx,const HuntAccess& access,const std::wstring& wanted){
        std::vector<std::wstring> chain{wanted};
        while(ctx.talents.contains(chain.back())){
            const auto& rule=ctx.talents.at(chain.back());
            if(rule.requiredSp<=0 || rule.inputs.size()!=1)break;
            if(std::find(chain.begin(),chain.end(),rule.inputs.front())!=chain.end())return;
            chain.push_back(rule.inputs.front());
        }
        if(chain.size()<2 || nodes.size()<3 || limited || !book.hasProfile())return;
        const auto state=check(book,snap,pins,access,&ctx);
        if(!state[0].unresolved.contains(wanted))return;
        Supply spare(book,snap,pins,nodes[0].id);
        spare.protect(book,team);
        for(auto id:upstream)spare.available[id]=0;
        for(auto& [id,count]:spare.available)if(book.precious(id))count=0;
        for(int i=1;i<int(nodes.size());++i)if(state[i].ready){
            --spare.available[nodes[i].id];
            if(state[i].uid)spare.blocked.insert(state[i].uid);
        }
        std::map<Species,std::vector<const Individual*>> stock;
        std::vector<bool> known(chain.size());
        for(const auto& unit:book.units){
            if(!spare.usable(unit) || spare.available[unit.species]<=0)continue;
            stock[unit.species].push_back(&unit);
            for(size_t k=0;k<chain.size();++k)if(unit.hasSkill(chain[k]))known[k]=true;
        }
        if(std::none_of(known.begin(),known.end(),[](bool found){return found;}))return;
        // Source search may visit the same candidate at several points in the tree.
        std::map<std::pair<Species,int>,std::vector<Node>> pairs;
        std::vector<Node> best;
        using Cost=std::tuple<int,int,int,int,int>;
        Cost bestCost{INT_MAX,0,0,0,0};
        for(int i=1;i<int(nodes.size());++i){
            const auto& n=nodes[i];
            if(n.end!=i+1 || state[i].covered || !n.keep.empty() || book.chosen.contains(n.id))continue;
            const auto p=n.parent;
            int a=p+1,b=nodes[a].end;
            if(b>=nodes[p].end || nodes[b].end!=nodes[p].end || state[p].invalid || !state[p].condition.empty())continue;
            const auto mate=nodes[i==a?b:a].id;
            auto excluded=ancestors(i);
            const auto& parent=book.entries.at(nodes[p].id);
            for(const auto& [id,entry]:book.entries){
                if(excluded.contains(id) || book.precious(id))continue;
                bool legal=false;
                for(size_t ri=0;ri<parent.recipes.size();++ri){
                    const auto& r=parent.recipes[ri];
                    if(book.chosen.contains(nodes[p].id) && book.chosen.at(nodes[p].id)!=ri)continue;
                    if(r.condition.empty() && book.matches(r,n.id,mate) && book.matches(r,id,mate)){legal=true;break;}
                }
                if(!legal)continue;
                auto consider=[&](const Trail& replacement,int k,int invested){
                    Cost cost{int(replacement.nodes.size()),k,int(state[i].ready),n.depth,-invested};
                    if(cost>=bestCost)return;
                    for(const auto& sub:replacement.nodes)
                        if(excluded.contains(sub.id) || book.precious(sub.id))return;
                    Trail trial=*this;
                    if(!trial.replaceBranch(i,replacement))return;
                    for(int j=p;j>0;j=nodes[j].parent){
                        if(state[j].ready || state[j].invalid || !state[j].condition.empty())return;
                        auto& keep=trial.nodes[j].keep;
                        const auto& skill=chain[std::min(k,nodes[j].depth)];
                        if(std::find(keep.begin(),keep.end(),skill)!=keep.end())continue;
                        if(keep.size()>=3)return;
                        keep.push_back(skill);
                    }
                    auto checked=trial.check(book,snap,pins,access,&ctx);
                    if(checked[0].unresolved.contains(wanted))return;
                    for(int j=i;j>0;j=trial.nodes[j].parent){
                        if(checked[j].invalid || checked[j].unresolved.contains(chain[std::min(k,trial.nodes[j].depth)]))return;
                    }
                    for(int j=i;j<trial.nodes[i].end;++j){
                        const auto uid=trial.nodes[j].preferred;
                        if(uid && (!checked[j].ready || checked[j].uid!=uid))return;
                    }
                    bestCost=cost;best=std::move(trial.nodes);
                };
                for(int k=0;k<=std::min(n.depth,int(chain.size())-1);++k){
                    if(known[k] && stock.contains(id))for(auto u:stock.at(id))if(u->hasSkill(chain[k])){
                        Trail held;auto& leaf=held.nodes.emplace_back();
                        leaf.id=id;leaf.end=1;leaf.note=L"使用牧场个体";leaf.preferred=u->uid;leaf.keep={chain[k]};
                        consider(held,k,u->skillSp(chain[k]));
                    }
                    if(std::get<0>(bestCost)==1 || entry.recipes.empty() ||
                       (!known[k] && (size_t(k+1)>=chain.size() || !known[k+1])))continue;
                    auto [it,fresh]=pairs.try_emplace(std::make_pair(id,k));
                    Trail pairing;
                    if(fresh){
                        if(!pairing.skilledPair(book,spare,ctx,id,{chain[k]}))continue;
                        it->second=pairing.nodes;
                    }else pairing.nodes=it->second;
                    if(!pairing.nodes.empty())consider(pairing,k,0);
                }
            }
        }
        if(!best.empty())nodes=std::move(best);
    }
    // Both upgrade views show the same order, with both materials before their child.
    struct Pairing {Species first,second,child;};
    std::vector<Pairing> pairings()const{
        std::vector<Pairing> steps;
        for(int i=int(nodes.size())-1;i>=0;--i){
            if(nodes[i].end<=i+1)continue;
            int mate=nodes[i+1].end;
            if(mate<nodes[i].end && nodes[mate].end==nodes[i].end)
                steps.push_back({nodes[i+1].id,nodes[mate].id,nodes[i].id});
        }
        return steps;
    }
    bool samePlan(const Trail& other)const{
        return team==other.team && aim==other.aim && std::equal(nodes.begin(),nodes.end(),other.nodes.begin(),other.nodes.end(),[](const auto& a,const auto& b){
            return a.id==b.id && a.end==b.end && a.keep==b.keep && a.preferred==b.preferred && a.note==b.note && a.place==b.place &&
                   a.remakeCount==b.remakeCount && a.priorUnits==b.priorUnits;
        });
    }
    // Build forward from finite stock. Cost is the total number of pairings,
    // including both sides of a balanced tree, not the longest branch.
    static std::vector<Trail> upgrades(const Book& book,const Snapshot& snap,const field::Pins& pins,Species material=0){
        Supply supply(book,snap,pins,0);
        if(material && supply.available[material]<=0)return {};
        struct Path {
            std::array<Species,4> stock{};
            int highest=0;
            std::vector<Node> nodes;
        };
        using Layer=std::map<Species,std::vector<Path>>;
        std::array<Layer,4> layers;
        for(auto [id,count]:supply.available)if(count>0 && book.entries.contains(id)){
            Node leaf;leaf.id=id;leaf.end=1;leaf.note=L"使用牧场个体";
            layers[0][id].push_back({{id},Book::rankScore(book.entries.at(id).rank),{leaf}});
        }
        std::vector<Trail> results;
        std::map<Species,std::pair<size_t,int>> shown;
        for(int steps=1;steps<=3;++steps){
            for(const auto& [target,entry]:book.entries){
                auto rank=Book::rankScore(entry.rank);
                if(rank>9 || rank<=1)continue;
                for(const auto& r:entry.recipes){
                    if(!r.condition.empty() || (r.parents.size()!=1 && r.parents.size()!=2))continue;
                    for(int leftCost=0;leftCost<steps;++leftCost){
                        auto& left=layers[leftCost];auto& right=layers[steps-1-leftCost];
                        if(!left.contains(r.parents.front()))continue;
                        auto join=[&](Species mate){
                            if(!right.contains(mate) || !book.matches(r,r.parents.front(),mate))return;
                            auto& paths=layers[steps][target];
                            for(const auto& a:left.at(r.parents.front()))for(const auto& b:right.at(mate)){
                                if(!material && paths.size()>=16)return;
                                Path p;p.highest=std::max(a.highest,b.highest);
                                if(p.highest>=rank && steps==3)continue;
                                std::copy_n(a.stock.begin(),leftCost+1,p.stock.begin());
                                std::copy_n(b.stock.begin(),steps-leftCost,p.stock.begin()+leftCost+1);
                                std::sort(p.stock.begin(),p.stock.begin()+steps+1);
                                // Keep paths using the requested material even if a cheaper
                                // recipe already reaches this species with unrelated parents.
                                auto uses=[&](const Path& q){
                                    return std::find(q.stock.begin(),q.stock.end(),material)!=q.stock.end();
                                };
                                const bool relevant=!material || uses(p);
                                if(material && steps==3 && !relevant)continue;
                                if(material && paths.size()>=16 && std::count_if(paths.begin(),paths.end(),
                                    [&](const auto& q){return uses(q)==relevant;})>=16)continue;
                                bool valid=true;
                                for(auto id:p.stock)if(id && (id==target || std::count(p.stock.begin(),p.stock.end(),id)>supply.available[id]))valid=false;
                                if(!valid || std::any_of(paths.begin(),paths.end(),[&](const Path& q){return p.stock==q.stock;}))continue;
                                Node root;root.id=target;root.note=L"配种";root.end=steps*2+1;p.nodes.push_back(root);
                                for(auto part:{&a,&b}){
                                    int start=int(p.nodes.size());
                                    for(auto node:part->nodes){
                                        node.parent=node.parent<0?0:start+node.parent;
                                        node.end+=start;++node.depth;p.nodes.push_back(std::move(node));
                                    }
                                }
                                if(relevant && rank>p.highest){
                                    int cost=steps*4;
                                    for(auto id:p.stock)if(id && id!=material)cost+=book.materialPenalty(id,true);
                                    auto [it,fresh]=shown.try_emplace(target,results.size(),cost);
                                    if(fresh)results.emplace_back();
                                    if(fresh || cost<it->second.second){
                                        it->second.second=cost;
                                        results[it->second.first].nodes=p.nodes;
                                    }
                                }
                                paths.push_back(std::move(p));
                            }
                        };
                        if(r.parents.size()==2)join(r.parents[1]);
                        else for(const auto& [id,ways]:right)if(book.entries.at(id).family==r.b)join(id);
                    }
                }
            }
        }
        std::stable_sort(results.begin(),results.end(),[&](const Trail& a,const Trail& b){
            auto score=[&](const Trail& t){
                return std::pair(-Book::rankScore(book.entries.at(t.nodes[0].id).rank),t.nodes.size());
            };
            return score(a)<score(b);
        });
        return results;
    }
    static std::wstring innateEvolution(Species root,const std::vector<std::wstring>& wanted,const SkillContext& ctx){
        for(const auto& key:wanted){
            auto it=ctx.talents.find(key);
            if(it==ctx.talents.end() || it->second.inputs.size()!=1 || it->second.requiredSp<=0)continue;
            auto base=ctx.talents.find(it->second.inputs[0]);
            if(base==ctx.talents.end() || base->second.kind!=SkillNode::basic)continue;
            const auto& ids=base->second.owners;
            if(std::find(ids.begin(),ids.end(),root)!=ids.end())return key;
        }
        return {};
    }
    bool practicePlan(const Book& book,const Snapshot& snap,const field::Pins& pins,const SkillContext& ctx,
                       const HuntAccess& access,Species root,const std::vector<std::wstring>& wanted,bool twins,
                       uint32_t selected=0);
    void buildTeam(const Book& b,const Snapshot& snap,const field::Pins& pins,const SkillContext& ctx,
                   const HuntAccess& access,Species id,const std::vector<std::wstring>& skills,
                   TeamConstraint guards,bool parents,std::set<Species> path={}){
        if(guards.carrier && skills.size()==1 && randomSource(ctx,id,skills.front())){
            auto selected=skills;
            *this={};upstream=std::move(path);estimated=access.estimated;team=std::move(guards);
            auto& leaf=nodes.emplace_back();
            leaf.id=id;leaf.keep=std::move(selected);leaf.end=1;leaf.note=L"手动试抓";
            if(!access.estimated)leaf.place=access.placeFor(id,leaf.keep);
            return;
        }
        auto preview=b;auto goals=pins;
        guards.reserve(preview);goals.counts[id]=1;
        if(skills.empty())goals.monsterSkills.erase(id);
        else goals.monsterSkills[id]=skills;
        preview.dirty=true;preview.refresh(snap,goals,&ctx);
        build(preview,snap,goals,ctx,access,id,parents,std::move(path));
        team=std::move(guards);
    }
    void build(const Book& book,const Snapshot& snap,const field::Pins& pins,const SkillContext& ctx,
               const HuntAccess& access,Species root,bool showParents=false,std::set<Species> path={}){
        *this={};estimated=access.estimated;
        if(!book.entries.contains(root) || path.contains(root))return;
        Supply supply(book,snap,pins,root);
        upstream=path;
        for(auto id:path)supply.available[id]=0;
        if(pins.monsterSkills.contains(root)){
            const auto& wanted=pins.monsterSkills.at(root);
            if(skilledPair(book,supply,ctx,root,wanted)){upstream=std::move(path);return;}
            if(path.empty() && !book.chosen.contains(root) && practicePlan(book,snap,pins,ctx,access,root,wanted,false))return;
            if(skillChain(book,supply,ctx,root,wanted)){planTransfers(book,snap,pins,ctx,access);return;}
        }
        struct Way {int cost=1000000;int recipe=-1;std::vector<Species> parts;};
        std::map<Species,Way> ways;
        // A party member is a possible option, never free stock. Consider it
        // for a matching talent or a fixed species, not as generic cheap fodder.
        std::map<Species,std::vector<const Individual*>> active;
        if(book.hasProfile() && !book.waitingForSave)for(const auto& u:book.units)
            if(u.uid && u.needsConsent() && !supply.blocked.contains(u.uid) &&
               snap.lookup(u.species).owned.value_or(0)>0 && !book.precious(u.species) &&
               !book.reserves.contains(u.species))
                active[u.species].push_back(&u);
        for(const auto& [id,e]:book.entries){
            auto& w=ways[id];
            if(book.chosen.contains(id) || path.contains(id))continue;
            if(auto place=access.places.find(id);place!=access.places.end()){
                // A container encounter or a time window is more restrictive than
                // an ordinary all-day spawn. Unknown stock never counts as owned.
                const auto& label=place->second;
                bool timed=!label.ends_with(L"白天/夜晚") && (label.ends_with(L"白天") || label.ends_with(L"夜晚"));
                w.cost=2+book.materialPenalty(id,false)+(label.find(L"仅限")!=std::wstring::npos?2:timed?1:0);
            }
        }
        // Keep the replacement cost even for owned species. A copy already
        // allocated to a sibling cannot make another branch cheap.
        auto costOf=[&](Species id,int prior=0){
            // A stored recipe decides how to make the next copy. It does
            // not invalidate an individual that was already made.
            if(supply.available[id]>prior)return 1+book.materialPenalty(id,true);
            return ways.at(id).cost;
        };
        auto costOfParts=[&](const std::vector<Species>& ids){
            int cost=0;
            for(auto it=ids.begin();it!=ids.end();++it)
                cost+=costOf(*it,int(std::count(ids.begin(),it,*it)));
            return std::min(cost,1000000);
        };
        // Positive costs make each chosen edge descend. Stop at the fixed point, not generation 8.
        auto parts=[&](const Recipe& rec,Species prefer,Species result,const std::map<Species,int>* bonus=nullptr,
                       const std::set<Species>* chance=nullptr){
            auto ids=rec.parents;
            auto score=[&](Species id,Species mate){
                int c=costOf(id,mate==id || (rec.parents.size()==1 && rec.parents[0]==id));
                if(c>=1000000 && bonus && bonus->contains(id) && active.contains(id))c=5;
                if(c>=1000000 || id==result || path.contains(id))return INT_MIN;
                const int base=(id==prefer?1000000:0)+(bonus && bonus->contains(id)?bonus->at(id):0)-c;
                return base*4+(chance && chance->contains(id)?1:0);
            };
            if(ids.empty()){
                auto [a,b]=book.familyPair(rec,score);
                if(!a || !b)return ids;
                return std::vector<Species>{a,b};
            }
            for(const auto& f:{rec.a,rec.b})if(!f.empty()){
                Species best=0;int high=INT_MIN;
                for(const auto& [id,e]:book.entries)if(e.family==f){
                    int v=score(id,0);
                    if(v>high){high=v;best=id;}
                }
                if(!best)return std::vector<Species>{};
                ids.push_back(best);
            }
            return ids;
        };
        for(size_t pass=0;pass<ways.size();++pass){
            bool changed=false;
            for(const auto& [id,e]:book.entries){
                auto& w=ways.at(id);
                if(w.cost<=4 || path.contains(id))continue;
                for(int j=0;j<int(e.recipes.size());++j){
                    if(book.chosen.contains(id) && book.chosen.at(id)!=size_t(j))continue;
                    auto ids=parts(e.recipes[j],0,id);if(ids.empty())continue;
                    int cost=costOfParts(ids)+(ids.size()==4?12:4);
                    if(cost<w.cost){w={cost,j,std::move(ids)};changed=true;}
                }
            }
            if(!changed)break;
        }
        using Job=Book::BranchNeed;
        auto add=[&](auto&& self,Species id,int parent,int step,std::vector<Job> jobs)->void{
            if(nodes.size()>=cap){limited=true;return;}
            int index=int(nodes.size());
            nodes.emplace_back();
            auto& n=nodes.back();n.id=id;n.parent=parent;n.depth=parent<0?0:nodes[parent].depth+1;n.end=index+1;
            const auto& e=book.entries.at(id);
            if(parent<0 && pins.monsterSkills.contains(id))n.keep=pins.monsterSkills.at(id);
            for(const auto& job:jobs)if(std::find(n.keep.begin(),n.keep.end(),job.carry)==n.keep.end())n.keep.push_back(job.carry);
            if(path.contains(id)){n.note=L"循环配方 · 换配方";return;}
            auto way=ways.at(id);
            const Plan::Step* planned=step>=0?&book.plan.actions.at(step):nullptr;
            bool mustBreed=book.chosen.contains(id);
            for(const auto& job:jobs)if(job.donor!=id)mustBreed=true;
            if(parent<0 && book.goalRoutes.contains(id))for(const auto& [key,route]:book.goalRoutes.at(id))
                for(const auto& [leaf,row]:route.sources)if(row.missing || row.pending() || row.expanded || row.confirmed())mustBreed=true;
            if(parent>=0 && supply.available[id]>0){
                bool usable=n.keep.empty();
                if(!usable)for(auto u:book.unitsOf(id))if(supply.usable(*u) &&
                    std::all_of(n.keep.begin(),n.keep.end(),[&](const auto& key){return u->hasSkill(key);})){
                    supply.blocked.insert(u->uid);usable=true;break;
                }
                if(usable){--supply.available[id];n.note=L"使用牧场个体";return;}
            }
            if(parent>=0 && active.contains(id)){
                auto& choices=active[id];
                auto pick=std::find_if(choices.begin(),choices.end(),[&](auto u){
                    return std::all_of(n.keep.begin(),n.keep.end(),[&](auto& k){return u->hasSkill(k);});
                });
                if(pick!=choices.end()){
                    n.note=L"使用牧场个体";choices.erase(pick);return;
                }
            }
            const bool expand=showParents && parent<0 && !e.recipes.empty();
            if(!mustBreed && !expand && way.recipe<0 && access.places.contains(id)){
                n.place=access.places.at(id);n.note=estimated?L"地点待确认":L"可捕获";
                for(const auto& job:jobs)if(job.random)n.note+=L" · 随机技能需核对";
                return;
            }
            int best=10000000,tie=-1,bestCarry=0;bool connected=false;
            std::map<Species,int> bonus;
            for(const auto& [species,units]:active)for(auto unit:units)for(const auto& key:n.keep){
                if(unit->hasSkill(key))bonus[species]=std::max(bonus[species],24000+std::max(0,unit->skillSp(key)));
                else if(ctx.talents.contains(key))for(auto& k:book.chosenInputs(ctx.talents.at(key)))
                    if(unit->hasSkill(k))bonus[species]=std::max(bonus[species],6000+std::max(0,unit->skillSp(k)));
            }
            std::set<Species> chance;
            const auto relevant=usefulSkills(index,ctx,1);
            if(!access.estimated)for(const auto& key:relevant){
                auto rule=ctx.talents.find(key);
                if(rule==ctx.talents.end() || rule->second.kind!=SkillNode::random)continue;
                for(auto sp:rule->second.owners)if(access.places.contains(sp) && book.entries.contains(sp) &&
                    supply.available[sp]<=0 && !book.precious(sp) && !book.chosen.contains(sp) &&
                    !access.placeFor(sp,{key}).empty())chance.insert(sp);
            }
            for(const auto& u:book.units)if(supply.available[u.species]>0 && supply.usable(u)){
                int value=0;
                for(const auto& key:n.keep){
                    if(u.hasSkill(key))value+=30000+std::max(0,u.skillSp(key));
                    else if(ctx.talents.contains(key))for(const auto& input:book.chosenInputs(ctx.talents.at(key)))
                        if(u.hasSkill(input))value+=12000+std::max(0,u.skillSp(input));
                }
                if(value)bonus[u.species]=std::max(bonus[u.species],value);
            }
            auto select=[&](int j,std::vector<Species> ids,bool original){
                if(ids.empty())return;
                if(ids.size()==2 && !book.matches(e.recipes[j],ids[0],ids[1]))return;
                for(auto pid:ids)if(!pid || path.contains(pid) || pid==id)return;
                int cost=0,carry=0;
                const auto& recipe=e.recipes[j];
                if(parent<0 && upstream.empty() && recipe.condition.empty() && ids.size()==2){
                    for(auto x:recipe.parents){
                        int high=0;
                        for(auto& member:book.units)if(member.species==x && !supply.blocked.contains(member.uid) &&
                            (member.needsConsent() || supply.available[x]>0))
                            high=std::max(high,book.upgradeValue(member,id,n.keep,snap,pins.counts));
                        carry+=high;
                    }
                }
                for(auto it=ids.begin();it!=ids.end();++it){
                    int prior=int(std::count(ids.begin(),it,*it));
                    int c=costOf(*it,prior);
                    if(active.contains(*it) && int(active.at(*it).size())>prior &&
                       (bonus.contains(*it) || std::find(e.recipes[j].parents.begin(),e.recipes[j].parents.end(),*it)!=e.recipes[j].parents.end()))
                        c=std::min(c,5);
                    cost=std::min(1000000,cost+c);
                }
                // Keep an actual skill hand-off ahead of a cheaper but unusable
                // alternative. A plain automatic pick is only a tie breaker.
                if(original){
                    auto found=book.branchNeeds.find(size_t(step));
                    bool transfer=found!=book.branchNeeds.end() &&
                        std::any_of(found->second.begin(),found->second.end(),[](const auto& needs){return !needs.empty();});
                    for(size_t k=0;!transfer && k<ids.size();++k)transfer=!book.transfers(*planned,k).empty();
                    if(transfer)cost-=500;
                }
                if(cost<900000)for(auto pid:ids)if(bonus.contains(pid))cost-=bonus.at(pid);
                for(const auto& job:jobs)if(std::find(ids.begin(),ids.end(),job.donor)!=ids.end())cost-=5000;
                // A random trait may break a tie between equally cheap hunts.
                // It must never displace stock, a confirmed transfer or a cheaper route.
                int preference=original?1:0;
                for(auto pid:ids)if(chance.contains(pid))preference+=2;
                if(carry>bestCarry || (carry==bestCarry && (cost<best || (cost==best && preference>tie)))){
                    best=cost;tie=preference;bestCarry=carry;way={cost,j,std::move(ids)};connected=original;
                }
            };
            for(int j=0;j<int(e.recipes.size());++j){
                if(book.chosen.contains(id) && book.chosen.at(id)!=size_t(j))continue;
                const auto& rec=e.recipes[j];
                auto ids=parts(rec,jobs.empty()?0:jobs.front().donor,id,&bonus,&chance);
                if(planned && planned->recipe==size_t(j)){
                    auto bound=ids;
                    for(size_t k=rec.parents.size();k<bound.size();++k){
                        Species pick=k?planned->right:planned->left;
                        if(pick && costOf(pick)<1000000)bound[k]=pick;
                    }
                    select(j,bound,true);
                    if(bound==ids)continue;
                }
                select(j,std::move(ids),false);
            }
            if(way.recipe<0 || best==10000000 || (best>=900000 && parent>=0 && !connected)){
                if(!mustBreed && access.places.contains(id)){
                    n.place=access.places.at(id);n.note=estimated?L"地点待确认":L"可捕获";
                    return;
                }
                n.note=access.places.contains(id)?L"需另配技能":e.locations.empty()?L"无可用配方 · 核对条件":L"未开放或时段不符";
                if(book.chosen.contains(id) && book.chosen.at(id)<e.recipes.size()){
                    const auto& r=e.recipes[book.chosen.at(id)];
                    if(r.parents.empty())n.note=L"一方须为 "+wide(r.rank)+L" 级，请换材料或配方";
                }
                if(!e.locations.empty())n.place=e.locations.front();
                return;
            }
            const auto& rec=e.recipes[way.recipe];
            n.note=rec.parents.size()==4?L"四祖配种":L"配种";
            if(rec.parents.empty())n.note+=L" · 一方为 "+wide(rec.rank)+L" 级";
            if(!rec.condition.empty())n.note+=L" · "+rec.condition;
            std::array<std::vector<Job>,4> next;
            if(connected && book.branchNeeds.contains(size_t(step)))next=book.branchNeeds.at(size_t(step));
            for(const auto& job:jobs){
                if(job.donor==id)continue;
                auto it=std::find(way.parts.begin(),way.parts.end(),job.donor);
                if(it==way.parts.end()){
                    if(!connected)n.note+=L" · 技能未接入";
                    continue;
                }
                auto child=job;child.carry=job.skill;
                auto& list=next[size_t(it-way.parts.begin())];
                if(std::none_of(list.begin(),list.end(),[&](auto& x){return x.skill==child.skill;}))list.push_back(child);
            }
            if(!connected && parent<0 && mustBreed && !n.keep.empty())n.note+=L" · 重新核对配招";
            path.insert(id);
            for(size_t k=0;k<way.parts.size();++k){
                int child=connected?planned->branch[k]:-1;
                if(connected)for(const auto& tr:book.transfers(*planned,k)){
                    Job j;j.skill=j.carry=tr.skill;j.target=tr.target;j.donor=way.parts[k];next[k].push_back(j);
                }
                self(self,way.parts[k],index,child,std::move(next[k]));
            }
            path.erase(id);nodes[index].end=int(nodes.size());
        };
        int rootStep=-1;
        for(int i=0;i<int(book.plan.actions.size());++i)if(book.plan.actions[i].goal==root && book.plan.actions[i].result==root){rootStep=i;break;}
        add(add,root,-1,rootStep,{});
        if(pins.monsterSkills.contains(root))for(const auto& key:pins.monsterSkills.at(root))
            connectEvolution(book,snap,pins,ctx,access,key);
        planTransfers(book,snap,pins,ctx,access);
        for(auto& node:nodes)for(auto& skill:node.keep){
            if(!ctx.talents.contains(skill))continue;
            const auto& talent=ctx.talents.at(skill);
            if(!node.place.empty() && !WildSkill::regions(node.id,skill).empty())
                node.place=access.placeFor(node.id,node.keep);
            if(talent.kind==SkillNode::random && !node.place.empty() && node.note.find(L"随机")==std::wstring::npos)
                node.note+=L" · 随机技能需核对";
        }
    }
};
}
#include "trail_practice.hpp"
