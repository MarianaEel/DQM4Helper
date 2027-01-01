#pragma once
#include "team_path.hpp"
#include "training.hpp"

namespace hud {
// The tree desk hosts both the saved destination and temporary experiments.
// Switching stages never writes to the saved build or to a monster's wishes.
struct TeamWorkshop {
    TeamBuild draft;
    TeamProgress progress;
    TeamForge forge;
    TeamMaterials supplies;
    TeamPath road;
    std::map<int,TeamPath> visited;
    std::array<uint32_t,4> previous{};
    bool stepsView=false,editing=false;
    int stepOffset=0,stepCapacity=1;
    bool presets=false,benefits=false;
    bool shopping=false;
    int spend=-1;
    int growth=-1;
    std::vector<TeamBuild> drafts;
    bool prepared=false,custom=false;
    int arch=0,tier=0,part=0;
    int edit=-1,cursor=0,capacity=6,ranking=0;
    std::wstring query,note;
    struct Choice {Species id;std::wstring key,description;int sp,order=0;bool owned=false;};
    std::vector<Choice> choices;
    static std::wstring n(int value){return std::to_wstring(value);}
    static std::wstring uid(uint32_t id){return L"#"+std::to_wstring(id);}
    static std::wstring sizeOf(int size){return size==2?L"L":L"S";}
    static constexpr const wchar_t* labels[]={L"底板",L"核心",L"技能二",L"技能三"};
    static constexpr const wchar_t* stages[]={L"开荒",L"中盘",L"后期",L"终盘"};
    static std::wstring moveAt(const Profiles& art,const TeamBuild::Slot& s,int k){
        for(auto& step:art.talentInfo.at(s.trees[k]).steps)if(step.sp==s.threshold(k))return step.effect;
        return {};
    }
    void use(const TeamBuild& team){
        draft=team;arch=team.arch;tier=team.tier;prepared=true;
        road={};visited.clear();stepOffset=0;presets=benefits=false;
        part=0;edit=-1;spend=growth=-1;shopping=false;note.clear();choices.clear();forge={};
    }
    void rememberDraft(){
        if(!prepared || (!drafts.empty() && drafts.back()==draft))return;
        if(drafts.size()>=24)drafts.erase(drafts.begin());
        drafts.push_back(draft);
    }
    void undoDraft(){
        if(drafts.empty())return;
        use(drafts.back());drafts.pop_back();note=L"已撤销预览中的调整，保存目标不变";
    }
    static int distance(const SkillContext& ctx,const std::wstring& before,const std::wstring& after,int depth=0){
        if(before==after)return depth;
        if(depth>=8 || !ctx.talents.contains(after))return 100;
        int best=100;
        for(auto& parent:ctx.talents.at(after).inputs)best=std::min(best,distance(ctx,before,parent,depth+1));
        return best;
    }
    static std::wstring inheritance(const SkillContext& ctx,const TeamBuild::Slot& from,const TeamBuild::Slot& to,int k){
        auto& key=from.trees[k];
        int best=100,index=-1;
        for(int j=0;j<3;++j){
            int diff=distance(ctx,key,to.trees[j]);
            if(diff<best){best=diff;index=j;}
        }
        if(!best)return L"保留同一棵树";
        if(index<0)return L"此方案不再需要";
        const auto& dest=to.trees[index];
        if(best==1 && ctx.talents.at(dest).kind==SkillNode::evolve)
            return L"合计 "+n(ctx.talents.at(dest).requiredSp)+L" SP → "+dest;
        return (best==1?L"可作为前置 → ":L"多次合成 → ")+dest;
    }
    void resetPreset(int kind,int step,const Profiles& art){
        auto next=TeamBuild::preset(std::clamp(kind,0,3),std::clamp(step,0,3),art);
        if(prepared && draft!=next)rememberDraft();
        use(next);
    }
    void refreshBuild(const Book& book,const Profiles& art,int owner=-1,TeamMaterials::Excluded fixed={}){
        progress=TeamProgress::evaluate(draft,book);
        supplies.calculate(draft,progress,book,art,owner,std::move(fixed));
        custom=draft!=TeamBuild::preset(arch,tier,art);
        // A previous stage still in the active party is a useful comparison,
        // even when it is not a parent. Never count it as an ingredient.
        previous={};
        if(book.hasProfile() && !book.waitingForSave){
            auto taken=progress.teammates(draft,-1);
            for(int i=0;i<4;++i){
                const auto& slot=draft.slots[i];
                if(progress.members[i].uid || slot.species!=TeamBuild::preset(arch,slot.tier,i,art).species)continue;
                for(int j=slot.tier-1;j>=0 && !previous[i];--j){
                    const auto old=TeamBuild::preset(arch,j,i,art);
                    if(old.species==slot.species)continue;
                    int high=-1;
                    for(auto& v:book.units){
                        if(!v.synced || !v.uid || v.party!=1 || v.species!=old.species || v.size!=old.size ||
                           taken.contains(v.uid) || (supplies.fixedRow!=i && supplies.fixedStock.contains(v.uid)) ||
                           (supplies.directRows.contains(v.uid) && supplies.directRows.at(v.uid)!=i))continue;
                        int fit=TeamProgress::inspect(v,old).learned;
                        if(fit>high){previous[i]=v.uid;high=fit;}
                    }
                    if(previous[i])taken.emplace(previous[i],old.species);
                }
            }
        }
        road={};visited.clear();
    }
    // A manually pinned complete build is a better starting point than
    // a stage inferred from the last area. Never replace a saved squad.
    static int pinRow(const Trail& pinned,const TeamBuild& team){
        if(pinned.nodes.empty())return -1;
        for(int i=0;i<4;++i)if(TeamPath::matches(pinned,team.slots[i]))return i;
        return -1;
    }
    template<class UI>
    void refreshBuild(UI& u){
        const int owner=u.trailError || !u.frozen?-1:pinRow(u.storedTrail,draft);
        TeamMaterials::Excluded fixed;
        if(owner>=0){
            const auto& t=u.storedTrail;
            auto stock=t.check(u.book,*u.frozen,u.pins,u.trailAccess(),&u.art.skillCtx);
            for(size_t i=1;i<stock.size();++i)if(stock[i].ready && stock[i].uid && !stock[i].covered)
                fixed[stock[i].uid]=t.nodes[i].id;
        }
        refreshBuild(u.book,u.art,owner,std::move(fixed));
    }
    bool resumePinned(const Trail& pinned,const Profiles& art,int kind,int step){
        if(pinned.nodes.empty() || pinned.nodes[0].keep.size()!=3 || pinned.team.carrier)return false;
        for(int i=0;i<4;++i)for(int j=0;j<4;++j){
            auto plan=TeamBuild::preset((kind+i)%4,(step+j)%4,art);
            if(pinRow(pinned,plan)>=0){use(plan);return true;}
        }
        return false;
    }
    int focusPart(int row)const{
        auto& m=progress.members[row];
        if(supplies.first>=0 && row==supplies.first/3){
            int k=supplies.first%3;
            if(m.uid || supplies.rows[row][k].supplied())return k+1;
        }
        if(!m.uid || m.trained==3)return 0;
        if(!m.core)return 1;
        for(int k=1;k<3;++k)if(!m.has[k])return k+1;
        for(int k=1;k<3;++k)if(m.paid[k]<draft.slots[row].threshold(k))return k+1;
        return 0;
    }
    static std::wstring stats(const Profiles& art,Species id){
        if(!art.profiles.contains(id))return {};
        const auto& st=art.profiles.at(id);
        return L"上限   HP "+n(st.cap[0])+L"   攻 "+n(st.cap[2])+L"   智 "+n(st.cap[5])+L"   速 "+n(st.cap[4]);
    }
    static int coreStat(const Profiles& art,const TeamBuild::Slot& s){
        if(art.abilities.contains(s.move))switch(MoveFit::scaling(art.abilities.at(s.move))){
        case MoveFit::Stat::attack:return 2;
        case MoveFit::Stat::wisdom:return 5;
        case MoveFit::Stat::mp:return 1;
        default:break;
        }
        return 4;
    }
    static constexpr const wchar_t* statLabel[]={L"HP",L"MP",L"攻击",L"防御",L"速度",L"智力"};
    static std::wstring compare(const Profiles& art,Species from,Species to){
        if(!art.profiles.contains(from) || !art.profiles.contains(to))return {};
        const auto& before=art.profiles.at(from);const auto& after=art.profiles.at(to);
        std::wstring label=L"上限变化";
        for(int i=0;i<6;++i){
            int diff=after.cap[i]-before.cap[i];
            label+=L"    "+std::wstring(statLabel[i])+(diff>0?L" +":L" ")+n(diff);
        }
        return label;
    }
    static BuildMove synergy(const Profiles& art,const TeamBuild::Slot& s,Species id){
        if(!art.abilities.contains(s.move) || !art.profiles.contains(id))return {};
        return rateMove(art.profiles.at(id),art.abilities.at(s.move),{s.sp,s.move},{s.trees[0],0},s.size==2);
    }
    // One step may include skills already secured on this body. Dropping those
    // silently for the sake of a shorter route would undo the preceding step.
    template<class UI>
    Trail makeRoute(UI& u,int row,int goal,const HuntAccess& access,bool* fromPin=nullptr)const{
        if(unsigned(row)>3 || unsigned(goal)>4 || !draft.valid(u.book,u.art))return {};
        const auto& s=draft.slots[row];
        const auto& m=progress.members[row];
        const int k=goal==4?0:std::max(0,goal-1);
        std::vector<std::wstring> active;
        const auto& picked=supplies.rows[row][k];
        for(int j=0;j<3;++j){
            auto& task=supplies.rows[row][j];
            const bool together=task.state==TeamMaterials::Task::donor && (task.onParent ||
                (picked.state==TeamMaterials::Task::donor && picked.source.first==task.source.first));
            if(goal==4 || (goal && (j==k || m.has[j] || together)))active.push_back(s.trees[j]);
        }
        Trail::TeamConstraint team{s.size,progress.teammates(draft,row)};
        if(row!=supplies.fixedRow)team.keep.insert(supplies.fixedStock.begin(),supplies.fixedStock.end());
        // A second copy with a different build cannot take the first one's
        // bound parent. Unconfirmed material suggestions remain flexible.
        for(auto [id,owner]:supplies.directRows)if(owner!=row){
            const auto& other=supplies.rows[owner];
            if(std::any_of(other.begin(),other.end(),[&](auto& task){return task.onParent && task.source.first==id;}))
                if(auto v=u.book.findUnit(id))team.keep[id]=v->species;
        }
        Snapshot empty{};const auto& snap=u.frozen?*u.frozen:empty;
        Trail route;
        const bool pinned=goal==4 && pinRow(u.storedTrail,draft)==row && !u.trailError;
        // Once a target body exists, try to finish its talents on that
        // individual. A saved species recipe still describes its ancestry.
        if(goal==4 && m.uid && m.learned<3 && (!pinned || (!u.storedTrail.nodes[0].practice() &&
           !u.storedTrail.nodes[0].specified() && !u.storedTrail.nodes[0].remakeCount))){
            auto guard=team;
            if(pinned)guard.keep.insert(u.storedTrail.team.keep.begin(),u.storedTrail.team.keep.end());
            for(int i=0;i<4;++i)if(i!=row)for(auto& task:supplies.rows[i])if(task.supplied())
                for(auto id:{task.source.first,task.source.other})if(auto v=u.book.findUnit(id))guard.keep[id]=v->species;
            auto preview=u.book;guard.reserve(preview);
            if(route.practicePlan(preview,snap,u.pins,u.art.skillCtx,access,s.species,active,false,m.uid)){
                route.team=std::move(guard);
                const auto state=route.check(u.book,snap,u.pins,access,&u.art.skillCtx);
                if(std::none_of(state.begin(),state.end(),[&](auto& st){return st.ready && st.uid==m.uid;}))
                    route={};
            }
        }
        if(route.nodes.empty() && pinned){
            route=u.storedTrail;route.focus=route.offset=0;
            team.keep.insert(route.team.keep.begin(),route.team.keep.end());
            route.team=std::move(team);
            if(fromPin)*fromPin=true;
        }else if(route.nodes.empty())
            route.buildTeam(u.book,snap,u.pins,u.art.skillCtx,access,s.species,active,std::move(team),!goal);
        if(route.nodes.empty())return {};
        if(m.uid && !route.nodes.front().specified())route.nodes.front().preferred=m.uid;
        auto depth=!goal?Trail::speciesOnly:active.size()==1?Trail::practical:Trail::complete;
        route.aim={depth,active.size()==2?active:s.skills(),s.trees[k],moveAt(u.art,s,k),s.threshold(k)};
        return route;
    }
    template<class UI>
    void refreshPath(UI& u,int row){
        if(unsigned(row)>3 || !prepared || u.reserveLoadError){road={};visited.clear();return;}
        // Each of the other three positions may own one preview. Move
        // it back on selection without copying or re-solving the tree.
        if(road.row>=0 && (road.revision!=u.book.revision || road.pin!=u.desk.pinRevision))
            refreshBuild(u);
        if(road.row==row)return;
        stepOffset=0;
        if(road.row>=0)visited.emplace(road.row,std::move(road));
        if(auto saved=visited.extract(row);saved){
            road=std::move(saved.mapped());return;
        }
        road={};road.row=row;road.revision=u.book.revision;road.pin=u.desk.pinRevision;
        auto access=u.trailAccess();
        road.route=makeRoute(u,row,4,access,&road.fixed);
        Snapshot empty{};
        road.compute(u.book,u.art,u.frozen?*u.frozen:empty,u.pins,access,draft.slots[row],progress.members[row]);
        if(!road.current && previous[row]){road.current=previous[row];road.comparison=true;}
    }
    template<class UI>
    void open(UI& u,int row,int goal,int focus=0){
        if(unsigned(row)>3 || unsigned(goal)>4 || u.reserveLoadError)return;
        Trail route;
        if(goal==4){
            refreshPath(u,row);route=road.route;
        }else route=makeRoute(u,row,goal,u.trailAccess());
        if(route.nodes.empty()){note=L"未找到可用路线";return;}
        if(focus>0 && focus<int(route.nodes.size())){
            route.focus=focus;
            for(int j=route.nodes[focus].parent;j>=0;j=route.nodes[j].parent)route.nodes[j].folded=false;
        }
        u.startTrail(std::move(route),false,true);
    }
    template<class UI>
    void queuePoints(UI& u,uint32_t id,Species species,const std::wstring& tree,int goal,const std::wstring& label){
        if(!id || u.book.waitingForSave || u.reserveLoadError || !u.book.hasProfile() ||
           (!u.offline && !u.book.liveRanch)){note=L"请先同步当前存档";return;}
        auto unit=u.book.findUnit(id);
        if(!unit || !unit->synced || unit->species!=species || unit->unspentSp<0 ||
           unit->skillSp(tree)<0 || unit->skillSp(tree)+unit->unspentSp>=goal || goal>200){
            note=L"个体或点数已变化，请核对";return;
        }
        u.syncAdvisor();
        auto& tr=u.trainer;
        tr.sync(u.advisor,u.book,u.art,u.pins,u.directory);
        if(!tr.initialized || tr.error || tr.file.empty()){note=L"代练档案不可用";return;}
        if(std::find(tr.lockedCarries.begin(),tr.lockedCarries.end(),unit->uid)!=tr.lockedCarries.end() ||
           std::any_of(tr.manualTrainees.begin(),tr.manualTrainees.end(),[&](auto& g){return g.uid==unit->uid;}) ||
           tr.manualTrainees.size()>=TrainingPlanner::capacity){note=L"已有代练、带队锁定或队列已满";return;}
        auto& item=tr.manualTrainees.emplace_back();
        item.uid=id;item.species=species;item.kind=TraineeGoal::goalSp;item.targetValue=goal;
        item.manual=true;item.preferFront=true;item.skillTree=tree;item.sourceNote=L"目标队 · "+label;
        tr.persist();
        if(tr.error){tr.manualTrainees.pop_back();note=L"写入失败，代练队列未变";return;}
        tr.alertDismissed=false;tr.sync(u.advisor,u.book,u.art,u.pins,u.directory);
        note=L"已加入代练 · "+uid(id)+L" "+tree+L" "+n(goal)+L" SP";
    }
    template<class UI>
    void queue(UI& u,int row){
        if(unsigned(row)>3 || unsigned(part-1)>2)return;
        auto& s=draft.slots[row];const auto& m=progress.members[row];int k=part-1;
        if(TeamProgress::evaluate(draft,u.book).members[row].uid!=m.uid){note=L"个体已变化，请重新选择";return;}
        queuePoints(u,m.uid,s.species,s.trees[k],s.threshold(k),moveAt(u.art,s,k));
    }
    void refreshForge(const Book& book,const Profiles& art,int row){
        if(!forge.active() || unsigned(row)>3 || unsigned(part-1)>2)return;
        auto taken=supplies.excluding(draft,progress,row,part-1);
        forge.refresh(book,art,taken,draft.slots[row].threshold(part-1),progress.members[row].uid);
        const auto& task=supplies.rows[row][part-1];
        if(forge.path.size()==1 && task.state==TeamMaterials::Task::donor)forge.page.current=task.source;
    }
    template<class UI>
    void ingredient(UI& u,int row,int i){
        if(!forge.active() || unsigned(i)>=forge.page.owners.size())return;
        auto id=forge.page.owners[i];
        const auto& key=forge.page.key;
        if(!u.art.skillCtx.talents.contains(key) || unsigned(row)>3 || unsigned(part-1)>2)return;
        refreshBuild(u);
        Trail::TeamConstraint team{0,supplies.excluding(draft,progress,row,part-1),true};
        Snapshot empty{};const auto& snap=u.frozen?*u.frozen:empty;
        Trail route;route.buildTeam(u.book,snap,u.pins,u.art.skillCtx,u.trailAccess(),id,{key},std::move(team),false);
        if(route.nodes.empty()){note=L"没有可用路线";return;}
        route.aim={Trail::complete,{key},key,{},0};
        u.startTrail(std::move(route),false,true);
    }
    // A source in the ranch is a clue, never a completed transfer.
    std::wstring source(const Book& book,const Profiles& art,int row,int k,const std::wstring& key)const{
        const auto& s=draft.slots[row];
        if(auto v=book.findUnit(progress.members[row].uid);v && v->hasSkill(key))return L"底板已携带 · "+uid(v->uid);
        if(art.innateSkill.contains(s.species) && art.innateSkill.at(s.species)==key)return L"底板固有 · 配种时选留";
        if(key==s.trees[k]){
            const auto& task=supplies.rows[row][k];
            if(task.state==TeamMaterials::Task::precursor)return L"前置 · "+TeamForge::describe(book,task.source);
            if(task.state==TeamMaterials::Task::contested)return L"其他格子已占用这份材料，另备一份";
            if(task.source.first)return TeamForge::describe(book,task.source);
        }else{
            auto candidate=TeamForge::carriers(book,supplies.excluding(draft,progress,row,k),key,0);
            if(candidate.first)return TeamForge::describe(book,candidate);
        }
        if(!art.skillCtx.talents.contains(key))return L"来源待核对";
        const auto& skill=art.skillCtx.talents.at(key);
        if(!skill.inputs.empty())return skill.kind==SkillNode::evolve?skill.inputs.front()+L" · "+skill.requirement:
            skill.kind==SkillNode::requiredPair?skill.inputs.front()+L" + 另一项，均点满":
            skill.kind==SkillNode::pair?L"任选两项前置，均点满":TrailWork::join(skill.inputs)+L" 点满";
        if(skill.owners.empty())return skill.sourceLabel()+L" · "+skill.requirement;
        return skill.sourceLabel()+L" · "+book.name(skill.owners.front())+(skill.owners.size()>1?L" 等":L"");
    }
    template<class UI>
    void catalogue(UI& u,int row){
        if(edit<0 || unsigned(row)>3)return;
        choices.clear();
        auto term=UI::skillSearchText(query);
        const auto& member=draft.slots[row];
        std::set<Species> ranch;
        std::set<std::wstring> talents;
        if(u.book.hasProfile() && !u.book.waitingForSave)for(auto& v:u.book.units)if(v.synced && v.uid){
            if(v.size==member.size)ranch.insert(v.species);
            for(auto& sk:v.skills)talents.insert(sk.name);
        }
        if(!edit){
            for(auto& [id,e]:u.book.entries)if(term.empty() || u.fits(id,e,term,member.size)){
                if(ranking==4 && !ranch.contains(id))continue;
                auto info=wide(e.rank)+L" 级";
                int stat=ranking==1?2:ranking==2?5:ranking==3?4:coreStat(u.art,member);
                int score=0;
                if(u.art.profiles.contains(id)){
                    auto& st=u.art.profiles.at(id);
                    auto fit=synergy(u.art,member,id);
                    score=st.cap[stat];
                    info+=L" · "+std::wstring(statLabel[stat])+L"上限 "+n(score);
                    if(!fit.trait.empty()){
                        info+=L" · "+fit.trait;
                        if(!ranking || ranking==4)score+=2000;
                    }else if(u.art.innateSkill.contains(id))info+=L" · 固有 "+u.art.innateSkill.at(id);
                }
                choices.push_back({id,u.book.name(id),info,0,score,ranch.contains(id)});
            }
        }else if(edit<=3){
            for(auto& key:u.art.talentOrder){
                auto& talent=u.art.talentInfo.at(key);
                if(talent.steps.empty())continue;
                if(std::find(member.trees.begin(),member.trees.end(),key)!=member.trees.end() && member.trees[edit-1]!=key)continue;
                auto& steps=talent.steps;
                auto found=std::find_if(steps.begin(),steps.end(),[&](auto& move){return UI::skillSearchText(move.effect).find(term)!=std::wstring::npos;});
                if(found==steps.end() && UI::skillSearchText(key).find(term)==std::wstring::npos)continue;
                const bool held=talents.contains(key);
                if(ranking==4 && !held)continue;
                auto match=steps.end();
                if(ranking>0 && ranking<4){
                    for(auto it=steps.begin();it!=steps.end();++it)if(u.art.abilities.contains(it->effect)){
                        const auto& ab=u.art.abilities.at(it->effect);
                        if(ab.tags.contains(L"下回合") || ab.tags.contains(L"被动") || ab.cost==L"全部 MP")continue;
                        if((ranking==1 && ab.tags.contains(L"攻击") && ab.target==L"敌方全体") ||
                           (ranking==2 && ab.tags.contains(L"攻击") && ab.target==L"敌方单体") ||
                           (ranking==3 && ab.tags.contains(L"回血") && (ab.target==L"我方单体" || ab.target==L"我方全体"))){
                            match=it;if(ranking==3 && ab.target==L"我方全体")break;
                        }
                    }
                    if(match==steps.end())continue;
                }
                auto same=std::find_if(steps.begin(),steps.end(),[&](auto& v){return v.effect==member.move;});
                if(edit==1 && match==steps.end())match=same;
                if(edit==1 && match==steps.end()){
                    int best=0;
                    for(auto it=steps.begin();it!=steps.end();++it)if(u.art.abilities.contains(it->effect) && u.art.profiles.contains(member.species)){
                        int score=rateMove(u.art.profiles.at(member.species),u.art.abilities.at(it->effect),*it,{key,0},member.size==2).value;
                        if(score>best){best=score;match=it;}
                    }
                }
                const auto& hit=found!=steps.end() && !term.empty()?*found:match!=steps.end()?*match:steps.back();
                auto innate=u.art.innateSkill.contains(member.species) && u.art.innateSkill.at(member.species)==key;
                int score=(held?8:0)+(innate?10:0)+(edit==1 && same!=steps.end()?18:0);
                if(key==member.trees[edit-1])score+=32;
                if(edit>1 && distance(u.art.skillCtx,member.trees[edit-1],key)==1)score+=24;
                std::wstring desc=hit.effect+L" · "+n(hit.sp)+L" SP";
                if(innate)desc+=L" · 固有";
                else if(!u.art.skillCtx.talents.at(key).inputs.empty())desc+=L" · 合成";
                choices.push_back({0,key,desc,hit.sp,score,held});
            }
        }else{
            auto& tree=member.trees[edit-4];
            for(auto& step:u.art.talentInfo.at(tree).steps){
                if(!term.empty() && UI::skillSearchText(step.effect).find(term)==std::wstring::npos)continue;
                auto ab=u.art.abilities.find(step.effect);
                auto info=ab==u.art.abilities.end()?tree:ab->second.target+L" · "+ab->second.cost;
                choices.push_back({0,step.effect,info,step.sp});
            }
        }
        if(edit<4)std::stable_sort(choices.begin(),choices.end(),[](auto& left,auto& right){return left.order>right.order;});
        if(!term.empty())std::stable_partition(choices.begin(),choices.end(),[&](auto& c){return UI::skillSearchText(c.key)==term;});
        cursor=std::clamp(cursor,0,std::max(0,int(choices.size())-1));
    }
    void select(int row,int index,const Profiles& art){
        if(edit<0 || edit>6 || unsigned(row)>3 || unsigned(index)>=choices.size())return;
        rememberDraft();
        auto& s=draft.slots[row];const auto& c=choices[index];
        if(!edit){s.species=c.id;part=0;}
        else{
            int k=(edit-1)%3;
            if(edit<=3)s.trees[k]=c.key;
            if(!k){s.sp=c.sp;s.move=moveAt(art,s,k);}
            else s.extra[k-1]=c.sp;
            part=k+1;
        }
        edit=-1;note.clear();
    }
};
}
