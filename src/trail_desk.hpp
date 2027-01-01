#pragma once
#include "advisor.hpp"
#include "trail.hpp"
#include "trail_picker.hpp"
#include "trail_work.hpp"
#include "trail_progress.hpp"
#include "trail_party.hpp"
#include "trail_pan.hpp"
#include "trail_inherit.hpp"
#include "trail_stock.hpp"
#include "trail_plans.hpp"
#include "training.hpp"
#include "lineup_page.hpp"

namespace hud {
// The book owns inventory and saved goals. All edits are previews until
// the player saves a loadout or explicitly pins a route.
struct TrailDesk {
    LineupPage lineup;
    enum Command { leave,goal,saved,pin,redo,solo,progress,root,locate,fit,minus,plus,
                   selectNode,fold,section,inspect,skill,back,scrollUp,scrollDown,showPlan,skillPlan,matchSkills,
                   editor,changeSkill,applySkills,undo,chooseRecipe,swapParent,swapList,
                   browse,cancelBrowse,pickGroup,pickRank,pickTarget,pickPage,clearFind,clearSeed,
                   resumeRecent,openInspected,fromMaterial,expandParents,returnResults,resumeCurrent,
                   browseRanch,browseTeam,manageRanch,manageTeam,ranchAdvice,teamMode,teamStyle,teamTier,
                   teamScene,teamBudget,teamHunt,pickMember,freeOnly,checkStock,
                   buildRow,buildPart,buildRoute,buildNext,buildSize,buildGrowth,buildApply,buildUndo,buildQueue,buildSource,
                   buildEdit,buildPage,buildFilter,buildSelect,buildCommit,buildRestore,
                   forgePick,forgeBack,forgeTrain,forgePage,buildPoints,buildStep,buildSupply,supplyItem,
                   buildEditing,buildPreset,buildBenefits,buildDo,buildStepPage,buildTrainer,refreshTeam,
                   testRole,testLock,testOption,testTrain,testUse,
                   aimMenu,changeDepth,chooseCore,chooseStep,seeUnits,pickUnit,protectUnit,
                   openCatch,useCatch,replanBranch,applyPreview,discardPreview,showTasks,taskFilter,
                   taskPage,openTask,endTrace,highlight,queueTraining,viewTraining,
                   progressBreed,progressStory,setProgressTime,setProgressLimit,progressRegion,
                   progressArea,progressAll,progressGuess,progressPage,cancelProgress,applyProgress,
                   preferPair,preferStock,shareSkill,practiceHere,practiceTwins,editKeep,toggleKeep,reviewKeep,
                   selectHeld,selectPair,replaceHeld,releaseUnit,shorterRoute,
                   managePlan,removePlan,removeBoth,undoPlan,planMore,planLess,planPriority,dismissPlan,allPlans,pinBranch,
                   myParty,partyToggle,partyMode,partyDefault,cancelParty,applyParty,earlyUpgrade,journal };
    struct Link {Box rect;Command cmd;int index;std::wstring key;};
    struct Page {
        int tab=0,scroll=0;Species other=0;std::wstring talent;
        std::vector<std::wstring> selection;
        std::wstring partnerSkill;
    };
    Page page;
    std::vector<Page> history;
    HWND window=nullptr;
    HWND filter=nullptr;
    HWND finder=nullptr;
    bool restoringFinder=false;
    TrailPicker picker;
    TrailPlans plans;
    WNDPROC editProc=nullptr;
    std::wstring term,message,progressNotice;
    struct Revision {
        Trail tree;
        float scale,dx,dy;
        int width,height,origin;
        bool fit,reset;
    };
    std::vector<Revision> revisions;
    bool originalFixed=false;
    void remember(const Trail& t,bool fixed){
        if(revisions.empty())originalFixed=fixed;
        if(revisions.size()>=12){revisions.erase(revisions.begin());originalFixed=false;}
        revisions.push_back({t,scale,dx,dy,view.w,view.h,view.y,autoFit,resetView});
    }
    template<class UI>
    bool sameBuild(const UI& u,const Trail& route)const{
        if(route.nodes.empty())return false;
        const auto& n=route.nodes.front();
        auto it=u.pins.monsterSkills.find(n.id);
        return it==u.pins.monsterSkills.end()?route.loadout().empty():it->second==route.loadout();
    }
    template<class UI>
    bool changed(const UI& u)const{
        return !u.pins.counts.contains(u.itinerary.nodes.front().id) || !sameBuild(u,u.itinerary);
    }
    float dpi=1,scale=1,dx=0,dy=0;
    bool resetView=true,dragging=false,autoFit=true;
    bool pressed=false;
    int pressX=0,pressY=0,pressedCard=-1;
    float panStartX=0,panStartY=0,cacheX=0,cacheY=0;
    TrailSurface pan;
    int mx=-1,my=-1,scrollMax=0,leftScroll=0,leftMax=0,wheel=0;
    Box view{};
    std::vector<Link> links;
    std::vector<Trail::Status> checks;
    std::vector<Trail::Joint> joint;
    std::map<int,StockShortcut> shortcuts;
    StockRoute shorter;
    std::optional<Trail> earlier;
    HuntAccess checkedAccess;
    TrailWork planWork;
    bool tasksOpen=false;
    int taskKind=-1,taskOffset=0,taskCapacity=1;
    std::wstring traceKey;
    int traceFrom=0;
    struct Preview {
        Trail route;
        std::wstring title;
        std::vector<Trail::Status> states;
        TrailWork work;
        Page previous;
        int start=0;
        std::wstring barrier;
        std::wstring together,estimate,spare;
        bool editingKeep=false;
        std::wstring impact;
        int pair=-1;
        std::map<int,uint32_t> consent;
        bool fromStock=false,early=false;
    };
    std::optional<Preview> pendingEdit;
    std::optional<TrailProgress> progressPanel;
    std::optional<TrailParty> partyPanel;
    uint64_t checkedRevision=0;
    bool noMatch=false,alternative=false;
    bool proposal=false;
    uint64_t pinRevision=0;
    uint64_t nextSession=0,returnSession=0;
    // Keep the graph, edits and exact reading position together for each open target.
    // These are session-only. Only an explicit pin writes a route to disk.
    struct Session {
        Trail tree;
        Page page;
        std::vector<Page> history;
        std::vector<Revision> revisions;
        std::wstring term;
        float scale=1,dx=0,dy=0;
        bool autoFit=true,fixed=false,originalFixed=false,alternative=false,proposal=false;
        int trial=0;
        uint64_t pinRevision=0,number=0,origin=0,search=0;
    };
    std::vector<Session> recent;
    int previousTree()const{
        if(returnSession)for(int i=0;i<int(recent.size());++i)if(recent[i].number==returnSession)return i;
        return -1;
    }
    template<class UI>
    void park(UI& u){
        if(u.itinerary.nodes.empty())return;
        const auto id=u.itinerary.nodes.front().id;
        std::erase_if(recent,[&](const Session& s){return s.tree.nodes.front().id==id;});
        if(recent.size()>=8)recent.pop_back();
        recent.insert(recent.begin(),Session{std::move(u.itinerary),std::move(page),std::move(history),
            std::move(revisions),term,scale,dx,dy,autoFit,u.trailFixed,originalFixed,alternative,proposal,u.trailTrial,
            pinRevision,++nextSession,returnSession,picker.returnable?picker.searchNumber:0});
    }
    template<class UI>
    void resume(UI& u,int index){
        if(index<0 || index>=int(recent.size()))return;
        auto s=std::move(recent[index]);recent.erase(recent.begin()+index);
        park(u);reset();
        u.itinerary=std::move(s.tree);u.trailTrial=s.trial;u.trailView=true;
        const bool stillPinned=s.pinRevision==pinRevision && !u.storedTrail.nodes.empty() &&
                               u.itinerary.nodes[0].id==u.storedTrail.nodes[0].id;
        u.trailFixed=s.fixed && stillPinned;
        term=std::move(s.term);
        if(filter)SetWindowTextW(filter,term.c_str());
        page=std::move(s.page);history=std::move(s.history);revisions=std::move(s.revisions);
        scale=s.scale;dx=s.dx;dy=s.dy;autoFit=s.autoFit;resetView=false;
        originalFixed=s.originalFixed && stillPinned;alternative=s.alternative;proposal=s.proposal;
        returnSession=s.origin;picker.returnable=s.search && s.search==picker.searchNumber;
        present(u,false);
    }
    std::vector<Point> points;
    std::vector<int> visible;
    // This is view state, never a change to the saved genealogy. If a
    // previously finished parent disappears, its ingredients return.
    std::set<std::pair<Species,uint32_t>> expandedStock;
    std::vector<Species> unfinished;
    std::vector<bool> collapsed;
    static constexpr int cardW=216,cardH=134,gap=42;
    int spanW=0,spanH=0;
    static bool inside(Box b,int x,int y){return x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h;}
    void add(Box b,Command cmd,int index=0,std::wstring key={}){
        links.push_back({b,cmd,index,std::move(key)});
    }
    const Link* hit(int x,int y)const{
        for(auto it=links.rbegin();it!=links.rend();++it)if(inside(it->rect,x,y))return &*it;
        return nullptr;
    }
    void endPan(){
        bool refresh=dragging;
        pressed=dragging=false;pressedCard=-1;pan.clear();
        if(window && GetCapture()==window)ReleaseCapture();
        if(refresh && window)InvalidateRect(window,nullptr,FALSE);
    }
    void reset(){
        endPan();
        lineup.visible=lineup.returnHere=false;
        plans.managing=0;
        pendingEdit.reset();progressPanel.reset();partyPanel.reset();tasksOpen=false;taskKind=-1;taskOffset=0;traceKey.clear();traceFrom=0;
        planWork={};shorter={};earlier.reset();shortcuts.clear();
        expandedStock.clear();collapsed.clear();unfinished.clear();
        returnSession=0;
        page={};history.clear();links.clear();resetView=autoFit=true;
        checks.clear();noMatch=alternative=proposal=false;picker.active=picker.returnable=false;
        revisions.clear();term.clear();message.clear();progressNotice.clear();
        if(filter){ShowWindow(filter,SW_HIDE);SetWindowTextW(filter,L"");}
        if(finder)ShowWindow(finder,SW_HIDE);
        mx=my=-1;wheel=leftScroll=0;
    }
    template<class UI>
    void review(UI& u,Trail next,std::wstring title,int start=0){
        // Some commands return directly after opening the preview, bypassing
        // invoke's final repaint. Never leave the old tree without hit boxes.
        if(window)InvalidateRect(window,nullptr,FALSE);
        if(next.nodes.empty() || next.limited){message=L"无法生成完整方案，保留原路线";return;}
        if(!u.itinerary.nodes.empty() && u.itinerary.nodes.front().id==next.nodes.front().id)
            next.team=u.itinerary.team;
        auto& p=pendingEdit.emplace();
        p.route=std::move(next);p.title=std::move(title);p.previous=page;p.start=start;
        tasksOpen=false;links.clear();refreshReview(u);
        if(filter)ShowWindow(filter,SW_HIDE);
    }
    template<class UI>
    void refreshReview(UI& u){
        if(!pendingEdit)return;
        auto& p=*pendingEdit;
        Snapshot empty{};auto& snap=u.frozen?*u.frozen:empty;
        auto access=u.trailAccess();
        const Book& stock=u.book;
        p.states=p.route.check(stock,snap,u.pins,access,&u.art.skillCtx);
        p.work.refresh(stock,u.art,p.route,p.states,access);
        p.barrier.clear();
        for(const auto& st:p.states)if(st.invalid){p.barrier=L"配方或技能数量不符，请换其他方案";break;}
        auto& n=p.route.nodes[p.start];
        if((n.note==L"手动直抓" || n.note==L"手动试抓") && (access.estimated || access.placeFor(n.id,n.keep).empty()))
            p.barrier=L"当前进度或时段已变化，请重新核对地点";
        if(n.specified() && p.states[p.start].uid!=n.preferred)
            p.barrier=L"该个体已被占用或技能不符，请重新选择";
        p.estimate.clear();p.spare.clear();p.impact.clear();p.pair=-1;
        if(p.editingKeep && p.start<int(u.itinerary.nodes.size())){
            const auto& old=u.itinerary;
            const auto before=old.check(u.book,snap,u.pins,access,&u.art.skillCtx);
            auto label=[](const auto& list){return list.empty()?L"未指定":TrailWork::join(list);};
            p.estimate=L"本代保留  "+label(old.nodes[p.start].keep)+L" → "+label(n.keep);
            const auto menu=InheritanceMenu::choices(u,old,before,access,p.start);
            for(auto& k:n.keep)if(!menu.includes(k))p.barrier=k+L" 来源已变化，请重新选择。";
            for(int j=n.parent;j>=0 && p.impact.empty();j=p.route.nodes[j].parent)
                for(auto& [key,where]:p.states[j].unresolved)if(!before[j].unresolved.contains(key)){
                    p.impact=u.book.name(p.route.nodes[j].id)+L" 将失去 "+key+L" 的来源，需另找材料。";break;
                }
            if(p.states[p.start].tryWild)p.impact=L"需要抓到实际携带 "+TrailWork::missingWild(u.art,n)+L" 的个体，可能要多抓几只。";
            if(before[p.start].covered && p.impact.empty())p.impact=L"这条分支原本可跳过。采用后将保留现有个体，另配上代。";
            if(!p.start)p.spare=L"改动的是最终配招。采用后还需保存配招，才会更新追踪。";
            else p.spare=L"只修改这一代。上代目标、其他分支与追踪配招保持不变。";
        }else if(!p.together.empty()){
            for(const auto& offer:p.route.jointSkills(u.book,u.art.skillCtx,p.states))
                if(offer.node==p.start && offer.output==p.together && !offer.suggested()){
                    p.estimate=offer.input+L"  ·  "+offer.summary();
                    p.spare=offer.available();
                }
            if(p.estimate.empty())p.barrier=L"双亲或技能已变化，请重新核对这条分支";
            const auto before=u.itinerary.check(u.book,snap,u.pins,access,&u.art.skillCtx);
            if(before.size()!=p.states.size())p.barrier=L"路线已变化，请重新预览";
            else for(size_t j=0;j<before.size();++j){
                if(before[j].uid!=p.states[j].uid || before[j].ready!=p.states[j].ready){
                    p.barrier=L"会改变已选材料，请先核对牧场个体";break;
                }
            }
        }else if(n.practice()){
            for(int i=int(p.route.nodes.size())-1;i>=0;--i){
                auto& node=p.route.nodes[i];auto& st=p.states[i];
                if(!node.practice() || st.covered || st.ready)continue;
                if(st.unverified){p.barrier=L"技能来源已变化，请重新核对双亲";break;}
                for(auto& k:node.keep)if(auto it=u.art.skillCtx.talents.find(k);
                    it!=u.art.skillCtx.talents.end() && it->second.inputs.size()==1){
                    const auto& base=it->second.inputs.front();
                    if(!st.inputs.contains(k) || st.inputs.at(k).front().second!=base)continue;
                    p.pair=i;
                    int paid=0;bool confirmed=false;
                    for(int j=i+1;j<node.end;j=p.route.nodes[j].end)
                        if(auto carrier=stock.findUnit(p.states[j].uid);carrier && carrier->skillSp(base)>=0){
                            paid+=carrier->skillSp(base);confirmed=true;
                        }
                    p.estimate=base+L" → "+k+L"  ·  "+(st.points.contains(k)?st.points.at(k):confirmed?
                        L"已确认 "+number(paid)+L"/"+number(it->second.requiredSp)+L" SP，另一方待确认":
                        L"双亲需合计 "+number(it->second.requiredSp)+L" SP");
                    break;
                }
                if(!p.estimate.empty())break;
            }
            if(p.work.sp && !p.work.unknownSp)p.spare=L"当前双亲需投 "+number(p.work.sp)+
                L" SP，计入各自可用的余点后还需赚 "+number(p.work.earn)+L" SP。";
        }else if(u.frozen){
            // Compare the actual individual with a proposed new birth. Unknown
            // or random talents are not evidence of inherited points.
            for(int j=p.start;j>=0;j=p.route.nodes[j].parent){
                const auto& node=p.route.nodes[j];
                if(!node.remakeCount || j>=int(u.itinerary.nodes.size()) ||
                   u.itinerary.nodes[j].id!=node.id || u.itinerary.nodes[j].remakeCount)continue;
                const auto prior=u.itinerary.check(u.book,snap,u.pins,access,&u.art.skillCtx);
                auto current=u.book.findUnit(prior[j].uid);
                if(!current)continue;
                const int after=p.route.freePoints(u.book,p.states)[j];
                if(current->unspentSp>=0)p.spare=L"未分配点数  ·  现有 "+number(current->unspentSp)+L" SP"+
                    (after>=0?L" → 另配约 "+number(after)+L" SP，未计升级和弃技返还。":L" · 另配后的余点需等双亲确认。");
                auto relevant=u.itinerary.usefulSkills(j,u.art.skillCtx);
                for(const auto& s:current->skills)if(s.sp>0 && relevant.contains(s.name)){
                    p.estimate=s.name+L"  ·  现有 "+number(s.sp)+L" SP";
                    const int a=j+1,b=p.route.nodes[a].end;
                    if(b<node.end && p.route.nodes[b].end==node.end){
                        auto left=u.book.findUnit(p.states[a].uid),right=u.book.findUnit(p.states[b].uid);
                        if(left && right && (left->skillSp(s.name)>0 || right->skillSp(s.name)>0)){
                            int inherited=(std::max(0,left->skillSp(s.name))+std::max(0,right->skillSp(s.name)))/2;
                            p.estimate+=L"  →  另配若保留该技能，约 "+number(inherited)+L" SP";
                        }else p.estimate+=L"  ·  新双亲尚无已确认的投入";
                    }
                    break;
                }
                break;
            }
        }
        std::wstring mainNames;
        for(auto& [slot,uid]:p.consent){
            if(slot>=int(p.states.size()) || p.states[slot].uid!=uid)
                p.barrier=L"这组亲本已变化，请重新选择";
        }
        if(!p.consent.empty())p.pair=p.start;
        for(int j=1;j<int(p.route.nodes.size());++j){
            const auto& selected=p.route.nodes[j];
            if(!selected.mainAllowed() || p.states[j].covered)continue;
            const auto* unit=stock.findUnit(selected.preferred);
            if(!unit || unit->locked() || p.states[j].uid!=selected.preferred){
                p.barrier=L"指定的出战队员已不可用，请重新选择";break;
            }
            if(unit->party==1 && (p.consent.contains(j) || p.start==j ||
               std::none_of(u.itinerary.nodes.begin(),u.itinerary.nodes.end(),[&](auto& old){
                   return old.mainAllowed() && old.preferred==unit->uid;
               })))
                mainNames+=(mainNames.empty()?L"":L"、")+stock.name(unit->species)+L" #"+number(unit->uid);
        }
        if(!mainNames.empty() && p.impact.empty())p.impact=L"将出战队员 "+mainNames+L" 列为亲本。实际配种会消耗所选个体。";
        if(!p.previous.partnerSkill.empty() && p.start>0 && n.specified()){
            const int parent=n.parent;
            if(!p.route.livePair(parent,p.states) || p.states[parent].unverified)
                p.barrier=L"换料后无法确认原有技能，请重新核对双亲";
            for(const auto& payment:p.work.payments)if(payment.node==parent && payment.skill==p.previous.partnerSkill){
                p.estimate=payment.skill+L"  ·  双亲 "+number(payment.paid)+L"/"+number(payment.target)+L" SP";
                if(!p.work.unknownSp)p.spare=L"当前亲本合计还要练 "+number(p.work.earn)+L" SP。点「技能规划」查看分摊。";
            }
        }
        if(p.early){
            auto current=u.itinerary;
            if(!current.advanceEvolutions(stock,snap,u.pins,u.art.skillCtx,access) || !current.samePlan(p.route))
                p.barrier=L"双亲或点数已变化，请重新比较";
            p.impact=L"保留原来的亲本，把进化提前到双亲都能加点的这一代。";
        }
        if(p.fromStock){
            const bool same=p.work.cost.pairs==planWork.cost.pairs;
            if(p.work.cost.decisions || p.work.cost.rare>planWork.cost.rare ||
               p.work.cost.pairs>planWork.cost.pairs || (same && !StockRoute::needsRepair(planWork.cost,checks)) ||
               StockRoute::needsRepair(p.work.cost,p.states))
                p.barrier=L"库存或技能已变化，请重新比较";
            for(auto& offer:p.route.jointSkills(stock,u.art.skillCtx,p.states)){
                if(offer.node || offer.direct || offer.suggested())continue;
                p.estimate+=(p.estimate.empty()?L"最终配种前预计  ":std::wstring(L" · "))+offer.input+L" "+
                            number(offer.total())+L"/"+number(offer.goal)+L" SP";
            }
            p.spare=same?L"配种次数相同，材料改用现有个体。请核对等级和下一代的加点需求。":
                         L"只比较配种次数。子代出生后再看升级与加点需求，少配不一定省 SP。";
            for(int i=1;i<int(p.states.size());++i){
                auto& child=p.states[i];
                if(child.ready && child.uid && child.level>=0 && child.level<child.levelGoal){
                    p.spare=stock.name(p.route.nodes[i].id)+L" #"+number(child.uid)+L"  先练至 Lv."+
                        number(child.levelGoal)+L"。子代出生后仍需核对加点。";
                    break;
                }
            }
        }
        if(p.early || p.fromStock){
            std::wstring costOfPair;
            for(auto& payment:p.work.payments)if(payment.shares.size()==2){
                if(p.pair<0)p.pair=payment.node;
                if(payment.node!=p.pair)continue;
                costOfPair+=(costOfPair.empty()?stock.name(p.route.nodes[p.pair].id)+L"  ·  ":std::wstring(L"  ·  "))+payment.skill+
                    L" "+number(payment.paid)+L"/"+number(payment.target);
            }
            if(!costOfPair.empty())p.estimate=std::move(costOfPair);
            if(p.pair>=0 && p.work.sp && !p.work.unknownSp){
                p.spare=L"双亲补 "+number(p.work.sp)+L" SP，余点抵扣后再练 "+number(p.work.earn)+L" SP。";
                for(const auto& unit:p.states)if(unit.uid && unit.level>=0 && unit.level<unit.levelGoal){
                    p.spare+=L" #"+number(unit.uid)+L" 先练至 Lv."+number(unit.levelGoal)+L"。";break;
                }
                p.spare+=L"在「技能规划」查看分摊。";
            }
        }
    }
    template<class UI>
    void replace(UI& u,Trail branch,const std::wstring& title,bool makeNew=false){
        auto next=u.itinerary;
        int index=next.focus;
        if(!next.replaceBranch(index,branch)){message=L"分支循环或过长，请换其他材料";return;}
        if(u.frozen){
            // Editing a grey ancestor must actually use the new pair, without
            // banning existing stock from unrelated branches of the tree.
            const auto before=u.itinerary.check(u.book,*u.frozen,u.pins,u.trailAccess(),&u.art.skillCtx);
            for(int j=makeNew?index:next.nodes[index].parent;j>=0;j=next.nodes[j].parent)
                if(before[j].ready || before[j].candidate || before[j].covered)next.breedAgain(j,u.book,*u.frozen);
        }
        review(u,std::move(next),title,index);
    }
    template<class UI>
    void setDepth(UI& u,Trail::Depth depth,std::wstring key={},int sp=0){
        auto& t=u.itinerary;
        auto a=TrailWork::goal(u.art,t);
        if(!key.empty()){
            auto it=u.art.talentInfo.find(key);
            if(it==u.art.talentInfo.end())return;
            auto selected=std::find_if(it->second.steps.begin(),it->second.steps.end(),[&](auto& s){return s.sp==sp;});
            if(selected==it->second.steps.end())return;
            if(std::find(a.full.begin(),a.full.end(),key)==a.full.end()){
                if(a.full.empty())a.full.push_back(key);
                else if(depth!=Trail::practical)return;
            }
            a.tree=key;a.move=selected->effect;a.sp=selected->sp;
        }
        if(depth!=Trail::speciesOnly && a.full.empty()){message=L"先在调整配招中选择技能";return;}
        if(depth==Trail::complete && a.depth!=Trail::complete && a.tree!=a.full.front()){
            a.tree=a.full.front();a.move.clear();a.sp=0;
        }
        a.depth=depth;
        std::vector<std::wstring> wanted;
        if(depth==Trail::practical)wanted={a.tree};
        else if(depth==Trail::complete)wanted=a.full;
        auto id=t.nodes.front().id;
        Trail next;
        if(wanted==t.nodes.front().keep && (depth!=Trail::speciesOnly || t.nodes.size()==1))next=t;
        else{
            auto previewBook=u.book;auto goals=u.pins;
            t.team.reserve(previewBook);
            if(depth==Trail::speciesOnly)previewBook.chosen.erase(id);
            Snapshot empty{};const auto& snap=u.frozen?*u.frozen:empty;
            if(t.team.active() || !goals.counts.contains(id))goals.counts[id]=1;
            if(wanted.empty())goals.monsterSkills.erase(id);
            else goals.monsterSkills[id]=wanted;
            previewBook.dirty=true;previewBook.refresh(snap,goals,&u.art.skillCtx);
            auto access=u.trailAccess();
            Trail::Node leaf;leaf.id=id;leaf.keep=wanted;leaf.end=1;
            if(!previewBook.chosen.contains(id) && !access.estimated && access.places.contains(id) &&
               !previewBook.precious(id) && TrailWork::missingWild(u.art,leaf).empty()){
                leaf.note=L"可捕获";leaf.place=access.places.at(id);next.nodes.push_back(leaf);
                next.upstream=t.upstream;
            }else next.build(previewBook,snap,goals,u.art.skillCtx,access,id,false,t.upstream);
        }
        if(next.nodes.empty()){message=L"未找到可用路线";return;}
        next.aim=std::move(a);next.focus=0;
        next.aim=TrailWork::goal(u.art,next);
        review(u,std::move(next),std::wstring(L"培养目标  ·  ")+Trail::depthNames[depth]);
    }
    template<class UI>
    void material(UI& u,const Link& l,int index=-1){
        auto& t=u.itinerary;
        if(index<0)index=t.focus;
        if(index>=int(t.nodes.size()))return;
        const auto& n=t.nodes[index];
        if(l.cmd==useCatch){
            auto access=u.trailAccess();
            auto place=access.placeFor(n.id,n.keep);
            if(access.estimated || place.empty()){message=L"请先确认该技能的捕获地区和时段";return;}
            const bool chance=TrailWork::canTryWild(u.art,n);
            if(!chance && !TrailWork::missingWild(u.art,n).empty()){message=L"野外个体不能保证这条技能路线";return;}
            Trail branch;auto& leaf=branch.nodes.emplace_back();
            leaf.id=n.id;leaf.end=1;leaf.note=chance?L"手动试抓":L"手动直抓";leaf.keep=n.keep;leaf.place=std::move(place);
            replace(u,std::move(branch),(chance?L"尝试捕获  ·  ":L"改为直接捕获  ·  ")+u.book.name(n.id));
            return;
        }
        const auto uid=static_cast<uint32_t>(l.index);
        auto unit=u.book.findUnit(uid);
        if(!unit || !uid || unit->species!=n.id || u.book.waitingForSave)return;
        if(l.cmd==protectUnit){
            if(u.reserveLoadError || u.directory.empty() || !u.book.hasProfile()){
                message=L"保留记录不可用，请先确认档案";return;
            }
            bool on=!unit->reserved;
            u.book.setUnitReserved(*unit,on);
            if(!u.book.saveReserves(u.directory)){
                u.book.setUnitReserved(*unit,!on);u.reserveSaveError=true;
                message=L"保留写入失败，已恢复原状态";return;
            }
            u.reserveSaveError=false;u.book.dirty=true;u.populate();
            message=on?L"已保护，规划不再消耗该个体":L"已解除保护";checks.clear();return;
        }
        if(t.team.protectedUnit(*unit)){message=L"这只已分给其他目标队员，请另选个体";return;}
        if(!index && t.team.mismatch(*unit)){message=L"体型与目标队底板不符";return;}
        if(index && unit->reserved){message=L"该个体已保护，解除保护后才能指定";return;}
        if(index && unit->locked()){
            message=unit->lineup?L"「我的队伍」已保留此个体，只能用于已确认的传承":L"请先检查牧场保留和出战保护";return;
        }
        if(!std::all_of(n.keep.begin(),n.keep.end(),[&](auto& k){return unit->hasSkill(k);})){
            message=L"此个体缺少所需技能";return;
        }
        auto next=t;
        next.focus=index;
        next.nodes[index].choose(*unit);
        review(u,std::move(next),L"使用 "+u.book.name(n.id)+L"  #"+std::to_wstring(uid),index);
    }
    template<class UI>
    Trail planBranch(UI& u,Species id,const std::vector<std::wstring>& skills,std::set<Species> excluded){
        auto book=u.book;auto goals=u.pins;
        u.itinerary.team.reserve(book);
        Snapshot empty{};const auto& snap=u.frozen?*u.frozen:empty;
        goals.counts[id]=1;
        if(skills.empty())goals.monsterSkills.erase(id);
        else goals.monsterSkills[id]=skills;
        book.dirty=true;book.refresh(snap,goals,&u.art.skillCtx);
        Trail result;
        result.build(book,snap,goals,u.art.skillCtx,u.trailAccess(),id,true,std::move(excluded));
        result.team=u.itinerary.team;
        if(!u.itinerary.nodes.empty() && u.itinerary.nodes[0].id!=id){result.team.size=0;result.team.carrier=false;}
        return result;
    }
    template<class UI>
    void adjust(UI& u,const Link& l){
        auto& t=u.itinerary;
        const auto& n=t.nodes[t.focus];
        auto root=t.nodes[0].id;
        auto book=u.book;auto goals=u.pins;
        Snapshot empty{};const auto& snap=u.frozen?*u.frozen:empty;
        bool skills=l.cmd==changeSkill;
        auto target=skills?root:l.cmd==swapParent?Species(l.index):n.id;
        auto wanted=skills?t.loadout():n.keep;
        if(skills){
            auto it=std::find(wanted.begin(),wanted.end(),l.key);
            if(it!=wanted.end())wanted.erase(it);
            else if(wanted.size()>=3){message=L"已有三项，请先移除一项";return;}
            else if(u.art.talentInfo.contains(l.key))wanted.push_back(l.key);
            else return;
            book.chosen.erase(root);
        }else if(l.cmd==chooseRecipe)book.chosen[target]=size_t(l.index);
        else if(l.cmd==replanBranch || l.cmd==expandParents)book.chosen.erase(target);
        else if(l.cmd==swapParent && !t.compatible(book,t.focus,target))return;
        t.team.reserve(book);
        goals.counts[target]=skills && !t.team.active() && goals.counts.contains(root)?goals.counts.at(root):1;
        if(wanted.empty())goals.monsterSkills.erase(target);
        else goals.monsterSkills[target]=wanted;
        book.dirty=true;book.refresh(snap,goals,&u.art.skillCtx);
        Trail result;
        uint32_t available=0;
        if(l.cmd==swapParent){
            const auto access=u.trailAccess();
            const auto states=t.check(u.book,snap,u.pins,access,&u.art.skillCtx);
            for(auto& m:t.alternatives(u.book,snap,u.pins,u.art.skillCtx,access,states,page.partnerSkill))
                if(m.id==target)available=m.uid;
            if(page.tab==6 && !page.partnerSkill.empty()){
                if(!available){message=L"双亲已变化，请重新比较";return;}
                if(std::find(wanted.begin(),wanted.end(),page.partnerSkill)==wanted.end()){
                    if(wanted.size()>=3){message=L"这一代没有空余技能栏";return;}
                    wanted.push_back(page.partnerSkill);
                }
            }
        }
        if(available){
            auto& leaf=result.nodes.emplace_back();leaf.id=target;leaf.keep=wanted;leaf.end=1;
            leaf.preferred=available;leaf.note=L"使用牧场个体";
            if(page.tab==6 && !page.partnerSkill.empty())leaf.choose(*u.book.findUnit(available));
        }else result.build(book,snap,goals,u.art.skillCtx,u.trailAccess(),target,l.cmd==expandParents,
                          skills?t.upstream:t.ancestors(t.focus));
        if(result.nodes.empty() || ((l.cmd==chooseRecipe || l.cmd==expandParents) && result.nodes.size()==1)){
            message=L"当前条件下无法展开这条配方";return;
        }
        if(!skills){
            replace(u,std::move(result),l.cmd==swapParent?L"换用 "+book.name(target):
                    l.cmd==expandParents?L"展开配种方案":l.cmd==replanBranch?L"重新规划  ·  "+book.name(target):
                    L"切换配方  ·  "+book.name(target),l.cmd==expandParents || l.cmd==chooseRecipe);
            return;
        }
        if(!t.aim.tree.empty() && std::find(wanted.begin(),wanted.end(),t.aim.tree)!=wanted.end()){
            result.aim=t.aim;result.aim.full=wanted;result.aim.depth=Trail::complete;
        }
        remember(t,u.trailFixed);t=std::move(result);u.trailFixed=false;traceKey.clear();tasksOpen=false;
        alternative=skills;noMatch=false;checks.clear();links.clear();resetView=true;
        page={};history.clear();message.clear();
        if(skills)page.tab=5;
        term.clear();if(filter)SetWindowTextW(filter,L"");
    }
    bool completedBranch(const Trail& t,int i)const{
        return i>0 && checks.size()==t.nodes.size() && t.nodes[i].end>i+1 &&
               checks[i].ready && checks[i].uid && !checks[i].covered;
    }
    // If the ranch now contains the result of a branch we were working
    // on, move the cursor out of its spent ingredients. Explicitly opened
    // ancestry and skill traces stay visible. Never rewrite the saved tree.
    void followCompleted(Trail& t){
        if(unfinished.size()!=t.nodes.size() || pendingEdit || dragging || pressed ||
           !traceKey.empty() || unsigned(t.focus)>=t.nodes.size())return;
        for(int i=t.nodes[t.focus].parent;i>0;i=t.nodes[i].parent){
            if(unfinished[i]!=t.nodes[i].id || !completedBranch(t,i) ||
               expandedStock.contains({t.nodes[i].id,checks[i].uid}))continue;
            t.focus=i;resetView=true;page={};history.clear();
            break;
        }
    }
    void layout(const Trail& t){
        visible.clear();collapsed.assign(t.nodes.size(),false);points.resize(t.nodes.size());
        for(int i=0;i<int(t.nodes.size());){
            auto& n=t.nodes[i];visible.push_back(i);
            const bool examining=i<t.focus && t.focus<n.end;
            collapsed[i]=n.folded || (completedBranch(t,i) && !examining &&
                !expandedStock.contains({n.id,checks[i].uid}));
            i=collapsed[i]?n.end:i+1;
        }
        // Pack adjacent subtrees by their actual contour at each depth.
        // A lone parent alongside a deep branch stays near their child.
        using Column=std::pair<int,int>;
        std::vector<std::vector<Column>> bounds(t.nodes.size());
        const int space=cardH+22;
        for(auto it=visible.rbegin();it!=visible.rend();++it){
            int i=*it;auto& n=t.nodes[i];auto& band=bounds[i];
            auto& p=points[i];p.X=n.depth*(cardW+gap);p.Y=0;
            if(!collapsed[i] && n.end>i+1){
                int last=0;
                for(int c=i+1;c<n.end;c=t.nodes[c].end){
                    auto& other=bounds[c];
                    int shift=0;
                    for(size_t k=0;k<std::min(band.size(),other.size());++k)
                        shift=std::max(shift,band[k].second+space-other[k].first);
                    for(size_t k=0;k<other.size();++k){
                        if(k==band.size())band.emplace_back(other[k].first+shift,other[k].second+shift);
                        else band[k].second=other[k].second+shift;
                    }
                    std::vector<Column>().swap(other);
                    last=shift;points[c].Y=shift;
                }
                int middle=last/2;
                for(int c=i+1;c<n.end;c=t.nodes[c].end)points[c].Y-=middle;
                for(auto& [lo,hi]:band){lo-=middle;hi-=middle;}
            }
            band.insert(band.begin(),{0,0});
        }
        for(int i:visible)if(i)points[i].Y+=points[t.nodes[i].parent].Y;
        // Wide ancestry can push both immediate parents off the first screen.
        // Bring just the first pair towards the gap between their descendants.
        // Later columns keep their contour, and the two connector ranges stay disjoint.
        if(!t.nodes.empty() && !collapsed[0] && t.nodes[0].end>1){
            const int a=1,b=t.nodes[a].end,half=110;
            if(b<t.nodes[0].end && t.nodes[b].end==t.nodes[0].end &&
               points[b].Y-points[a].Y>2*half && !collapsed[a] && !collapsed[b] &&
               a+1<b && b+1<t.nodes[b].end){
                int last=a+1;
                while(t.nodes[last].end<b)last=t.nodes[last].end;
                int middle=(points[last].Y+points[b+1].Y)/2;
                points[0].Y=middle;points[a].Y=middle-half;points[b].Y=middle+half;
            }
        }
        int lo=points.empty()?0:points.front().Y,hi=lo;spanW=0;
        for(int i:visible){
            auto& p=points[i];
            lo=std::min(lo,int(p.Y));hi=std::max(hi,int(p.Y));
            spanW=std::max(spanW,int(p.X)+cardW);
        }
        for(int i:visible)points[i].Y-=lo;
        spanH=hi-lo+cardH;
    }
    void center(int index){
        dx=(view.w-cardW*scale)*.5f-points[index].X*scale;
        dy=(view.h-cardH*scale)*.5f-points[index].Y*scale;
        autoFit=false;
    }
    void frame(int index,bool all){
        float factor=std::min(float(view.w-52)/spanW,float(view.h-44)/spanH);
        scale=std::min(1.12f,factor);
        if(!all && scale<.62f){
            float columns=view.w>=638?3.f:2.f;
            scale=std::clamp((view.w-42.f)/((cardW+gap)*columns-gap),.72f,.97f);
            center(index);
            if(!index)dx=20;
        }else{
            dx=(view.w-spanW*scale)*.5f;dy=(view.h-spanH*scale)*.5f;
            autoFit=true;
        }
    }
    void zoomAt(float factor,int x,int y){
        float target=std::clamp(scale*factor,std::min(.2f,scale),2.f);
        dx=x-view.x-(x-view.x-dx)*target/scale;
        dy=y-view.y-(y-view.y-dy)*target/scale;
        scale=target;autoFit=false;
    }
    Box card(int i)const{
        return {view.x+int(std::lround(dx+points[i].X*scale)),view.y+int(std::lround(dy+points[i].Y*scale)),
                std::max(1,int(cardW*scale)),std::max(1,int(cardH*scale))};
    }
    // Preserve the point the player is working on even when the replacement
    // changes the size of a subtree. Whole-goal replans can still be reframed.
    void adopt(Trail& t,Preview& edit){
        const int slot=edit.start;
        const bool local=slot>0 || edit.editingKeep || !edit.consent.empty() || !edit.together.empty();
        const bool anchored=local && !resetView && view.w>0 && slot>=0 && slot<int(t.nodes.size()) &&
            points.size()==t.nodes.size() && slot<int(edit.route.nodes.size()) &&
            std::find(visible.begin(),visible.end(),slot)!=visible.end();
        const auto old=anchored?card(slot):Box{};
        t=std::move(edit.route);
        if(!anchored){resetView=true;return;}
        layout(t);
        const auto next=card(slot);
        dx+=old.x-next.x;dy+=old.y-next.y;autoFit=false;
    }
    void restore(Trail& t){
        auto& old=revisions.back();
        t=std::move(old.tree);
        dx=old.dx+(view.w-old.width)*.5f;dy=old.dy+(view.h-old.height+old.origin-view.y)*.5f;
        scale=old.scale;autoFit=old.fit;resetView=old.reset || !old.width || !old.height;
        revisions.pop_back();
    }
    RECT canvasRect()const{
        return {std::lround(view.x*dpi),std::lround(view.y*dpi),
                std::lround((view.x+view.w)*dpi),std::lround((view.y+view.h)*dpi)};
    }
    // A click selects the card. Crossing the movement threshold pans from
    // either a card or the empty canvas without changing which monster is selected.
    void pressCanvas(int x,int y,int index){
        pressed=true;dragging=false;pressedCard=index;pressX=x;pressY=y;
        panStartX=dx;panStartY=dy;
    }
    bool moveCanvas(int x,int y){
        if(!pressed)return false;
        if(!dragging && std::abs(x-pressX)<4 && std::abs(y-pressY)<4)return false;
        dragging=true;autoFit=false;
        dx=panStartX+x-pressX;dy=panStartY+y-pressY;
        return true;
    }
    template<class UI>
    bool paintPan(UI& u,HDC dest,const RECT& dirty){
        const RECT r=canvasRect();
        if(!dragging || dirty.left<r.left || dirty.top<r.top || dirty.right>r.right || dirty.bottom>r.bottom ||
           resetView || picker.active || progressPanel || partyPanel || pendingEdit || tasksOpen ||
           checks.empty() || checks.size()!=u.itinerary.nodes.size() || checkedRevision!=u.book.revision)return false;
        const int w=r.right-r.left,h=r.bottom-r.top;
        const int padX=std::clamp(view.w/3,148,384),padY=std::clamp(view.h/3,116,280);
        const int px=int(std::ceil(padX*dpi)),py=int(std::ceil(padY*dpi));
        int x=px+int(std::lround((cacheX-dx)*dpi)),y=py+int(std::lround((cacheY-dy)*dpi));
        if(!pan.dc || x<0 || y<0 || x+w>pan.w || y+h>pan.h){
            if(!pan.size(w+2*px,h+2*py))return false;
            cacheX=dx;cacheY=dy;x=px;y=py;
            const bool ok=pan.render(dpi,[&](Graphics& g){
                configure(g);g.Clear(Color(0xff0e1623));
                const auto old=view;
                const int mouseX=mx,mouseY=my;
                view={0,0,int(std::ceil(pan.w/dpi)),int(std::ceil(pan.h/dpi))};
                dx+=padX;dy+=padY;mx=my=-10000;
                const auto count=links.size();
                graph(u,g,checks);
                links.resize(count);
                view=old;dx=cacheX;dy=cacheY;mx=mouseX;my=mouseY;
            });
            if(!ok){pan.clear();return false;}
        }
        return BitBlt(dest,r.left,r.top,w,h,pan.dc,x,y,SRCCOPY)!=FALSE;
    }
    static std::wstring number(int n){return std::to_wstring(n);}
    void button(Graphics& g,Box b,const std::wstring& title,Command cmd,int index=0,bool active=false){
        bool hot=inside(b,mx,my);
        pill(g,b,active?gold:hot?0xff304663:panelBlue,active?gold:hot?skyBlue:edgeBlue);
        Font f(L"Microsoft YaHei",14.f,active?FontStyleBold:FontStyleRegular,UnitPixel);
        StringFormat fmt;fmt.SetAlignment(StringAlignmentCenter);fmt.SetLineAlignment(StringAlignmentCenter);
        fmt.SetFormatFlags(StringFormatFlagsNoWrap);fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        SolidBrush ink{Color(active?journalInk:white)};
        g.DrawString(title.c_str(),-1,&f,RectF(REAL(b.x),REAL(b.y),REAL(b.w),REAL(b.h)),&fmt,&ink);
        add(b,cmd,index);
    }
    template<class UI>
    std::wstring occupied(const UI& u,uint32_t uid)const{
        if(!u.trailTrial || !uid)return {};
        Species target=u.itinerary.nodes[0].id;
        for(auto& [k,v]:u.book.parentIds)if(k.first!=target && std::find(v.begin(),v.end(),uid)!=v.end())
            return u.book.name(k.first);
        for(auto& [k,r]:u.book.skillRoutes)for(auto& [leaf,row]:r.sources)
            for(auto& p:row.picks)if(p.uid==uid && p.goal!=target)return p.goal?u.book.name(p.goal):L"技能目标";
        return {};
    }
    template<class UI>
    void graph(UI& u,Graphics& g,const std::vector<Trail::Status>& states){
        auto& t=u.itinerary;
        const auto traced=t.trace(states,traceFrom,traceKey);
        auto clip=g.Save();g.SetClip(Rect(view.x,view.y,view.w,view.h),CombineModeIntersect);
        SolidBrush dot{Color(0xff223044)};
        for(int x=view.x+int(dx)%24;x<view.x+view.w;x+=24)
            for(int y=view.y+int(dy)%24;y<view.y+view.h;y+=24)g.FillRectangle(&dot,x,y,2,2);
        for(int i:visible)if(i){
            int p=t.nodes[i].parent;
            auto a=card(p),b=card(i);
            if(b.x<view.x || a.x>view.x+view.w)continue;
            bool path=traced.empty()?i<=t.focus && t.focus<t.nodes[i].end:traced.contains(i) && traced.contains(p);
            Pen stroke{Color(path?(traced.empty()?gold:mint):traced.empty()?0xff526d89:0xff27374c),path?2.6f:1.7f};
            int x=a.x+a.w,X=b.x,y=a.y+a.h/2,Y=b.y+b.h/2,m=(x+X)/2;
            Point line[]={{x,y},{m,y},{m,Y},{X,Y}};
            g.DrawLines(&stroke,line,4);
        }
        for(int i:visible){
            auto& n=t.nodes[i];auto& st=states[i];Box b=card(i);
            if(b.x+b.w<view.x || b.x>=view.x+view.w || b.y+b.h<view.y || b.y>=view.y+view.h)continue;
            bool hot=inside(b,mx,my),chosen=t.focus==i,branch=n.end>i+1;
            auto accent=st.invalid?blossom:st.covered?soft:st.materials || (st.ready && st.action.empty())?mint:gold;
            auto savedState=g.Save();g.TranslateTransform(float(b.x),float(b.y));g.ScaleTransform(scale,scale);
            const bool onPath=traced.contains(i);
            pill(g,{0,0,cardW,cardH},onPath?0xff193b40:chosen?0xff283b50:hot?0xff25364b:st.covered?0xff182130:0xff1b293c,
                 chosen?gold:onPath?mint:hot?skyBlue:st.invalid?blossom:edgeBlue);
            add(b,selectNode,i);
            if(scale>=.28f){
                u.art.icon(g,n.id,10,9,44);
                text(g,u.book.name(n.id),61,9,148,16,st.covered?soft:white,true);
                const auto& e=u.book.entries.at(n.id);
                text(g,wide(e.rank)+L"  ·  "+Book::family(e.family)+(st.source()?L"   #"+std::to_wstring(st.source()):L""),
                     62,33,148,12,soft);
                std::wstring status=u.trailFixed && t.anchor==i?L"★  ":L"";
                auto conflict=occupied(u,st.uid);
                status+=!conflict.empty()?conflict+L" 占用":st.label(branch);
                if(i && (!branch || st.ready) && !st.covered && u.book.precious(n.id))status+=L" · 稀有";
                if(st.ready && i && n.mainAllowed() && st.action.empty())
                    if(auto unit=u.book.findUnit(st.uid);unit && unit->party==1)status=L"已选用 · 出战";
                if(auto it=planWork.budgets.find(i);it!=planWork.budgets.end() && it->second.certain &&
                   st.action.starts_with(L"差 ") && conflict.empty()){
                    const auto& due=it->second;
                    status=due.earn?L"分摊 · 再练 "+number(due.earn)+L" SP":
                           due.used?L"分摊 · 用余点 "+number(due.used):L"本只无需补点";
                }
                if(st.level>=0 && st.action.empty() && (!n.keep.empty() || n.mainAllowed()))status+=L"   Lv."+number(st.level);
                text(g,status,12,55,192,14,conflict.empty()?accent:blossom,true);
                const Trail::Joint* extra=nullptr;
                int share=0;
                for(const auto& offer:joint)if(offer.suggested() && !extra){
                    for(auto part:offer.parts)if(part.index==i && part.add){extra=&offer;share=part.sp;break;}
                }
                const auto* carrier=i && st.ready && st.uid?u.book.findUnit(st.uid):nullptr;
                const auto pass=carrier?TrailWork::handoffs(t,states,i,carrier):std::vector<TrailWork::Handoff>{};
                if(auto it=shortcuts.find(i);it!=shortcuts.end()){
                    const auto& o=it->second;
                    auto action=o.species==n.id?L"#"+number(o.uid)+L" 可直传":L"可换 "+u.book.name(o.species);
                    text(g,action+L"  ›",12,78,195,13,mint,true);
                    add({b.x,b.y+int(76*scale),b.w,int(23*scale)},replaceHeld,i,std::to_wstring(it->second.uid));
                }else if(!pass.empty() && !extra){
                    std::wstring label=L"传 ";
                    for(auto& h:pass)label+=(&h==&pass.front()?L"":L"、")+h.tree;
                    if(label.size()>14 && pass.size()>1)label=L"传 "+pass.front().tree+L" 等 "+number(int(pass.size()))+L" 项";
                    text(g,label,12,78,194,13,mint,true);
                    add({b.x,b.y+int(76*scale),b.w,int(23*scale)},selectNode,i);
                }else if((st.candidate || (st.ready && i && n.keep.empty())) && !st.actualBonus.empty()){
                    const auto& goals=t.nodes[n.parent].keep;
                    const bool direct=std::find(goals.begin(),goals.end(),st.actualBonus)!=goals.end();
                    text(g,(direct?L"可直传 ":L"已带 ")+st.actualBonus,12,78,195,13,mint,true);
                    add({b.x,b.y+int(76*scale),b.w,int(23*scale)},selectNode,i);
                }else if(extra){
                    text(g,(extra->protectedSource?L"队员可传 ":L"建议留 ")+extra->input+L" · "+number(share)+L" SP",12,78,195,13,extra->protectedSource?gold:mint,true);
                    add({b.x,b.y+int(76*scale),b.w,int(23*scale)},locate,extra->node);
                }else if(!st.wildOptions.empty() && (st.tryWild || n.keep.empty())){
                    text(g,L"随机 · "+st.wildOptions.front()+L"  ›",12,78,194,13,gold,true);
                    add({b.x,b.y+int(76*scale),b.w,int(23*scale)},openCatch,i);
                }else if(!n.keep.empty()){
                    std::wstring line=L"留 ";
                    for(size_t k=0;k<n.keep.size();++k)line+=(k?L"/":L"")+n.keep[k];
                    if(line.size()>15){
                        line=L"留 "+n.keep.front();
                        if(n.keep.size()>1)line+=L" 等 "+number(int(n.keep.size()))+L" 项 ›";
                    }
                    text(g,line,12,78,194,line.size()>13?12:13,st.covered?soft:skyBlue,true);
                    add({b.x,b.y+int(76*scale),b.w,int(23*scale)},showPlan,i);
                }else{
                    auto unit=u.book.findUnit(st.uid);
                    auto detail=!st.actualBonus.empty()?L"已带 "+st.actualBonus:
                        unit?(unit->level<0?std::wstring(L"等级未确认"):L"Lv."+number(unit->level))+L"   "+Individual::partyLabel(unit->party):
                        st.covered?L"可另配这条分支":n.remakeCount?L"按选择另配":!st.place.empty()?st.place:!n.place.empty()?L"查看捕获地点":n.note;
                    text(g,detail,12,78,194,13,soft);
                }
                auto role=TrailWork::role(u.book,t,states,i);
                if(!u.trailTrial && (t.flexibleSlot(u.book,i) || t.practiceMate(i))){
                    pill(g,{10,100,92,25},0xff1c3449,skyBlue);
                    text(g,L"换材料  ›",25,102,74,13,skyBlue,true);
                    add({b.x+int(9*scale),b.y+int(99*scale),int(95*scale),int(28*scale)},swapList,i);
                }else text(g,role,12,104,93,13,onPath?mint:!n.keep.empty()?skyBlue:soft,true);
                auto hint=checkedAccess.hints.find(n.id);
                if(st.candidate && !u.trailTrial){
                    pill(g,{111,100,94,25},0xff143f40,mint);
                    text(g,L"用这只  ›",129,102,77,13,mint,true);
                    add({b.x+int(109*scale),b.y+int(99*scale),int(98*scale),int(28*scale)},selectHeld,i,std::to_wstring(st.candidate));
                }else if(completedBranch(t,i)){
                    text(g,collapsed[i]?L"看血统  ›":L"收起血统",122,102,78,13,skyBlue,true);
                    add({b.x+int(109*scale),b.y+int(99*scale),int(87*scale),int(28*scale)},fold,i);
                }else if(hint!=checkedAccess.hints.end() && !st.covered && !st.ready && !n.practice()){
                    const auto& h=hint->second;
                    bool rare=u.book.precious(n.id);
                    DWORD ink=!h.available()?soft:rare || h.state==HuntAccess::Hint::limited?gold:mint;
                    pill(g,{111,100,94,25},h.available() && ink==mint?0xff143f40:0xff172335,ink);
                    text(g,h.label(rare)+L"  ›",120,102,84,13,ink,true);
                    add({b.x+int(109*scale),b.y+int(99*scale),int(98*scale),int(28*scale)},openCatch,i);
                }
                if(!traced.empty() && !onPath && !chosen && !hot){
                    SolidBrush veil{Color(0x970d1521)};g.FillRectangle(&veil,0,0,cardW,cardH);
                }
            }
            g.Restore(savedState);
            if(branch && scale>=.4f){
                int s=std::max(21,int(24*scale));
                button(g,{b.x+b.w-s/2,b.y+(b.h-s)/2,s,s},collapsed[i]?L"+":L"−",fold,i,collapsed[i]);
            }
        }
        g.Restore(clip);
    }
    template<class UI>
    void inspector(UI& u,Graphics& g,int width,int height,const std::vector<Trail::Status>& states,const HuntAccess& access){
        auto& t=u.itinerary;auto& n=t.nodes[t.focus];auto& st=states[t.focus];
        auto& book=u.book;auto& art=u.art;
        Species id=page.tab==7?t.nodes.front().id:page.other?page.other:n.id;const auto& e=book.entries.at(id);
        int x=view.x+view.w+17,w=width-x-17,startY=198,bottom=height-43;
        art.icon(g,id,x,73,61);
        const bool edit=!page.other && !u.trailTrial && page.tab!=7;
        text(g,book.name(id),x+72,75,w-72-(edit?94:0),20,white,true);
        const auto* carrier=n.parent>=0 && st.ready && st.uid?book.findUnit(st.uid):nullptr;
        if(edit)button(g,{x+w-92,74,92,32},carrier?L"选材要求":L"留技能 "+number(int(n.keep.size()))+L"/3",editKeep,t.focus,page.tab==9);
        text(g,e.number+L"   "+wide(e.rank)+L" 级   "+Book::family(e.family),x+73,108,w-73,14,soft);
        const wchar_t* tabs[]={L"路线",L"图鉴",L"技能",L"配方",L"地点"};
        for(int k=0;k<5;++k)button(g,{x+k*(w+5)/5,148,(w+5)/5-5,33},tabs[k],section,k,
            page.talent.empty() && k==page.tab);
        bool picking=!pendingEdit && page.talent.empty() && (page.tab==5 || page.tab==6);
        if(picking){
            pill(g,{x,191,w,34},panelBlue,edgeBlue);
            if(filter && !progressPanel && !partyPanel && !plans.managing){
                SetWindowPos(filter,nullptr,int((x+8)*dpi),int(197*dpi),int((w-16)*dpi),int(23*dpi),
                             SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
            }
            startY+=37;
        }else if(filter && IsWindowVisible(filter))ShowWindow(filter,SW_HIDE);
        if(!message.empty()){
            bool ok=message.starts_with(L"配招已保存") || message.starts_with(L"已");
            text(g,message,x,startY,w,13,ok?mint:blossom,true);startY+=26;
        }
        if(!history.empty()){
            button(g,{x,startY,w,30},L"‹  返回上一级    Esc",back);
            startY+=36;
        }
        int y=startY-page.scroll;
        auto clip=g.Save();g.SetClip(Rect(x-2,startY,w+4,bottom-startY),CombineModeIntersect);
        auto line=[&](const std::wstring& s,DWORD color=white,int size=14,bool bold=false){
            if(s.empty())return;
            // Wrap long conditions and move descriptions instead of truncating a requirement.
            for(size_t j=0;j<s.size();){
                int used=0;size_t a=j;
                while(j<s.size() && used+(s[j]<128?size*3/4:size+1)<w-6){
                    used+=s[j]<128?size*3/4:size+1;
                    if(s[j++]==L'\n')break;
                }
                // Never split an individual number, level or SP fraction in
                // the middle when the detail column shrinks.
                auto token=[](wchar_t c){return (c>=L'0' && c<=L'9') || (c>=L'A' && c<=L'Z') ||
                    (c>=L'a' && c<=L'z') || c==L'#' || c==L'/' || c==L'.';};
                if(j<s.size() && token(s[j])){
                    auto word=j;
                    while(word>a && token(s[word-1]))--word;
                    if(word>a)j=word;
                }
                if(j==a)++j;
                if(y+size+8>startY && y<bottom)text(g,s.substr(a,j-a),x,y,w,size,color,bold);
                y+=size+8;
            }
            y+=3;
        };
        auto buildHint=[&](const std::vector<std::wstring>& trees){
            const auto note=MoveFit::groupHint(art,trees);
            if(!note.empty())line(note,gold,13);
            else if(std::find(trees.begin(),trees.end(),L"气息")!=trees.end() ||
                    (trees.empty() && art.innateSkill.contains(id) && art.innateSkill.at(id)==L"气息"))
                line(L"吐息伤害不依赖智力或攻击力。气息练到 100 SP 后可配种进化为吐息至尊。",skyBlue,13);
        };
        auto title=[&](const std::wstring& s){
            y+=6;line(s,mint,14,true);
        };
        auto link=[&](const std::wstring& label,Command cmd,int idx=0,const std::wstring& key=L""){
            Box b{x,y,w,32};
            if(y+32>startY && y<bottom){
                bool hot=inside(b,mx,my);
                pill(g,b,hot?0xff2e4665:0xff1f3046,hot?skyBlue:edgeBlue);
                text(g,label,x+10,y+5,w-36,14,skyBlue,true);
                text(g,L"›",x+w-23,y+1,18,19,skyBlue,true);
                int a=std::max(startY,y),z=std::min(bottom,y+32);
                add({x,a,w,z-a},cmd,idx,key);
            }
            y+=38;
        };
        auto talent=[&](const std::wstring& k,const std::wstring& prefix=L""){
            link(prefix+k,skill,0,k);
        };
        auto monster=[&](Species sp,const std::wstring& prefix=L""){
            if(book.entries.contains(sp))link(prefix+wide(book.entries.at(sp).rank)+L"   "+book.name(sp),inspect,int(sp));
        };
        auto& talents=art.skillCtx.talents;
        auto rules=[&](const SkillNode& s){
            if(s.kind==SkillNode::requiredPair)return std::wstring(L"第一项必选，再选一项，两项都要点满");
            if(s.kind==SkillNode::pair)return std::wstring(L"任选两项，各自点满");
            if(s.kind==SkillNode::combine)return std::wstring(L"所有前置技能均需点满");
            return s.requiredSp?L"双亲合计投入 "+number(s.requiredSp)+L" SP":s.requirement;
        };
        auto kept=[&](bool overview=false){
            if(!overview && carrier && !page.other){
                const auto pass=TrailWork::handoffs(t,states,t.focus,carrier);
                if(!pass.empty()){
                    title(L"传给 "+book.name(t.nodes[n.parent].id));
                    for(auto& h:pass){
                        link(h.label(),skill,0,h.tree);
                        if(auto it=st.points.find(h.tree);it!=st.points.end())line(it->second,h.tree==h.goal?soft:gold,13);
                        else{
                            int sp=carrier->skillSp(h.tree);
                            line(sp<0?L"投入待核对":L"已投入 "+number(sp)+L" SP",soft,13);
                        }
                    }
                }
                bool more=false;
                for(auto& tree:carrier->skills){
                    if(std::any_of(pass.begin(),pass.end(),[&](auto& h){return h.tree==tree.name;}))continue;
                    if(!more){title(pass.empty()?L"这只已携带":L"另有 · 本次未选");more=true;}
                    link(tree.name+(tree.sp<0?L"  ·  点数待核对":L"  ·  "+number(tree.sp)+L" SP"),skill,0,tree.name);
                }
                if(!more && pass.empty())line(L"技能待核对",soft,13);
                return;
            }
            title(overview?planWork.payments.empty()?L"技能规划  ·  点目标技能看传递路径":L"目标技能  ·  点选查看传递路径":
                  n.parent<0?L"目标配招":L"这一代要保留");
            if(n.keep.empty())line(overview?L"当前路线只要求物种，未指定要继承的技能。":
                st.source()?L"未限定，点「留技能」指定要传的技能。":L"未指定技能",soft);
            for(auto& k:n.keep){
                if(overview)link(k,highlight,0,k);
                else talent(k);
                if(auto it=st.unresolved.find(k);it!=st.unresolved.end() && it->second!=t.focus)
                    link(L"去核对来源 · "+book.name(t.nodes[it->second].id),overview?showPlan:locate,it->second);
                else if(st.sources.contains(k))line(st.sources.at(k),st.unresolved.contains(k)?gold:soft,13);
                if(st.points.contains(k)){line(st.points.at(k),gold,13);continue;}
                if(overview && !st.unresolved.contains(k)){
                    auto estimate=std::find_if(joint.begin(),joint.end(),[&](const Trail::Joint& o){
                        return !o.node && o.output==k && !o.direct && !o.suggested() && !o.protectedSource;
                    });
                    if(estimate!=joint.end()){
                        int deficit=std::max(0,estimate->goal-estimate->total());
                        line(L"预计 "+number(estimate->total())+L"/"+number(estimate->goal)+L" SP"+
                             (deficit?L" · 差 "+number(deficit)+L" SP":L" · 可达标"),deficit?gold:mint,13,true);
                        continue;
                    }
                }
                if(talents.contains(k) && st.sources.contains(k) && !st.sources.at(k).starts_with(L"继承自") &&
                        !st.sources.at(k).starts_with(L"可从队员直接继承") &&
                        st.sources.at(k)!=L"本种固有技能"){
                    auto& r=talents.at(k);
                    line((r.inputs.size()==1?r.inputs[0]+L"   ":L"")+rules(r),gold,13);
                }
            }
        };
        auto showShortcut=[&](int slot){
            auto it=shortcuts.find(slot);
            if(it==shortcuts.end() || page.other)return;
            const auto& o=it->second;
            line((o.main?L"出战 ":L"已有 ")+book.name(o.species)+L" #"+number(o.uid)+L" 可直传 "+o.key,mint,14,true);
            auto label=o.species==t.nodes[slot].id?L"预览改用 #"+number(o.uid)+L" 直传":
                L"预览用 "+book.name(o.species)+L" 换 "+book.name(t.nodes[slot].id);
            link(label,replaceHeld,slot,std::to_wstring(o.uid));
        };
        if(page.tab==10 && page.talent.empty()){
            if(earlier)link(L"比较提前进化 · 双亲一起凑 SP",earlyUpgrade);
            if(shorter.offered() && revisions.empty())link(L"比较现有亲本 · "+shorter.label(),shorterRoute);
            if(!planWork.payments.empty()){
                title(states.front().ready?L"技能规划  ·  目标加点":L"技能规划  ·  当前亲本加点");
                line(L"需补 "+number(planWork.sp)+L" SP · "+
                    (planWork.unknownSp?L"余点待核对":planWork.earn?L"其中再练 "+number(planWork.earn)+L" SP":
                     std::wstring(L"现有余点足够")),planWork.unknownSp || planWork.earn?gold:mint,14,true);
                int parent=-1;
                for(const auto& pay:planWork.payments){
                    if(parent!=pay.node){
                        parent=pay.node;
                        if(!states[parent].ready)link(L"配出 "+book.name(t.nodes[parent].id)+L" 前",showPlan,parent);
                        auto showBudget=[&](int j){
                            auto it=planWork.budgets.find(j);
                            if(it==planWork.budgets.end() || !it->second.certain)return;
                            const auto& due=it->second;
                            const auto& src=states[j];
                            std::wstring label=book.name(t.nodes[j].id)+L" #"+number(src.uid);
                            if(due.used)label+=L"  用余点 "+number(due.used);
                            label+=due.earn?L"  再练 "+number(due.earn)+L" SP":due.used?L" SP":L"  无需补点";
                            line(label,due.earn?gold:mint,13,true);
                            if(j && src.level>=0 && src.level<src.levelGoal)
                                line(L"    还需练到 Lv."+number(src.levelGoal),soft,13);
                        };
                        if(states[parent].ready)showBudget(parent);
                        else for(int j=parent+1;j<t.nodes[parent].end;j=t.nodes[j].end)showBudget(j);
                    }
                    const bool both=pay.shares.size()==2;
                    line(pay.skill+L"  "+number(pay.paid)+L"/"+number(pay.target)+L" · 差 "+number(pay.target-pay.paid)+L" SP",white,13,true);
                    for(auto& part:pay.shares){
                        const auto& src=states[part.node];
                        line(book.name(t.nodes[part.node].id)+L" #"+number(src.uid)+L"  "+number(part.paid)+
                             (part.add()?L" + "+number(part.add())+L" → "+number(part.paid+part.add()):L"")+L" SP",skyBlue,13,true);
                    }
                    if(!pay.certain)line(L"未读到全部余点，请先核对再分配。",gold,13);
                    if(!both && !states[parent].ready){
                        bool shared=false;
                        for(const auto& out:t.nodes[parent].keep)if(auto it=talents.find(out);it!=talents.end()){
                            auto& rule=it->second;
                            if(rule.inputs.size()==1 && rule.inputs[0]==pay.skill && rule.requiredSp==pay.target)shared=true;
                        }
                        const int a=parent+1,other=a==pay.shares.front().node?t.nodes[a].end:a;
                        if(shared && other<t.nodes[parent].end && !u.trailTrial && t.nodes[other].keep.size()<3){
                            line(L"只有一边带这项前置，另一边的余点用不上。",gold,13);
                            link(L"替换"+book.name(t.nodes[other].id)+L" · 找同技能亲本",swapList,other,pay.skill);
                        }else line(shared?L"当前只有一边能补这项。":L"这项前置需单独点满。",gold,13);
                    }
                }
                if(planWork.payments.size()>1)line(L"已投 + 建议补点 → 目标。每只的余点只算一次。",soft,13);
                if(!u.trailTrial && !planWork.trainable.empty() && !u.trailPath.empty() && !u.reserveLoadError && !u.book.waitingForSave)
                    link(L"加入代练  ·  "+number(int(planWork.trainable.size()))+L" 只",queueTraining);
            }
            kept(true);
            if(!u.trailTrial){
                if(t.loadout()!=n.keep)link(L"查看完整配招与培养目标",aimMenu);
                link(t.loadout().empty()?L"选择目标技能":L"调整目标配招",editor);
            }
            bool first=true;
            // Show actual hand-offs even for stock parents with no explicit keep list.
            for(int j=int(t.nodes.size())-1;j>0;--j){
                const auto& node=t.nodes[j];const auto& state=states[j];
                if(state.covered)continue;
                auto keys=node.keep;
                for(const auto& [output,inputs]:states[node.parent].inputs)
                    for(const auto& [source,key]:inputs)if(source==j && std::find(keys.begin(),keys.end(),key)==keys.end())
                        keys.push_back(key);
                if(keys.empty())continue;
                if(first){title(L"逐代留技  ·  点材料核对技能");first=false;}
                auto unit=book.findUnit(state.source());
                link(book.name(node.id)+(unit?L" #"+number(unit->uid):L"")+L" → "+book.name(t.nodes[node.parent].id),showPlan,j);
                for(const auto& key:keys){
                    int sp=unit?unit->skillSp(key):-1;
                    line(key+(sp>=0?L"  "+number(sp)+L" SP":L"")+
                         (state.candidate?L" · 队员待选":state.unresolved.contains(key)?L" · 来源待核对":L""),
                         state.candidate || state.unresolved.contains(key)?gold:soft,13);
                    if(!state.source() && state.points.contains(key))line(state.points.at(key),gold,13);
                }
            }
        }else if(page.tab==9 && page.talent.empty()){
            const auto choices=InheritanceMenu::choices(u,t,states,access,t.focus);
            auto& chosen=page.selection;
            title((choices.existing?L"指定这只要有的技能":choices.caught?L"要求捕获时携带":t.focus?L"这一代要保留":L"最终目标要保留")+
                  std::wstring(L"  ·  ")+number(int(chosen.size()))+L" / 3");
            if(chosen!=n.keep)link(L"比较这次调整",reviewKeep,t.focus);
            if(st.covered)line(L"当前分支可跳过。调整后将保留现有个体，另配上代。",gold,13,true);
            if(choices.existing){
                line(t.focus?L"这里限定材料需要携带的技能。要决定子代继承哪几项，请改子代。":
                     L"按这只的实际技能选择，不会改动游戏内个体。",soft,13);
                if(t.focus && chosen==n.keep)link(L"改子代 "+book.name(t.nodes[n.parent].id)+L" 的留技",editKeep,n.parent);
            }
            else if(choices.caught)line(L"固有技能之外可要求一项随机技能。",soft,13);
            else line(L"点左边选择或取消，点右边查技能。进化需要先满足条件。",soft,13);
            for(auto& option:choices.options){
                bool on=std::find(chosen.begin(),chosen.end(),option.key)!=chosen.end();
                if(y+54>startY && y<bottom){
                    Box b{x,y,w-57,32};
                    pill(g,b,on?0xff183e3c:inside(b,mx,my)?0xff304663:panelBlue,on?mint:edgeBlue);
                    text(g,(on?L"✓  ":L"＋  ")+option.key,x+8,y+5,w-74,14,on?mint:white,true);
                    int a=std::max(startY,y),z=std::min(bottom,y+32);
                    if(z>a){
                        add({b.x,a,b.w,z-a},toggleKeep,t.focus,option.key);
                        text(g,L"详情 ›",x+w-49,y+6,49,13,skyBlue,true);
                        add({x+w-55,a,55,z-a},skill,0,option.key);
                    }
                }
                y+=35;line(option.source,option.conditional?gold:soft,13);y+=5;
            }
            if(choices.options.empty())line(L"暂时没有已确认的技能，请先核对双亲或牧场个体。",gold,13);
            if(chosen!=n.keep && choices.options.size()>4)link(L"比较这次调整",reviewKeep,t.focus);
            if(!st.covered && choices.existing && n.end>t.focus+1)link(L"保留这只，改看另配的双亲",preferPair);
        }else if(page.tab==7 && page.talent.empty()){
            auto a=TrailWork::goal(art,t);
            title(L"这次准备练到哪一步？");
            auto option=[&](Trail::Depth depth){
                auto label=std::wstring(t.depth()==depth?L"✓  ":L"")+Trail::depthNames[depth];
                link(label,changeDepth,depth);
            };
            option(Trail::speciesOnly);
            line(L"只要这只怪，优先利用库存或开放地点。",soft,13);
            if(!a.full.empty()){
                option(Trail::practical);
                line(a.tree+(a.sp?L"  ·  "+number(a.sp)+L" SP  "+a.move:L"  ·  核对关键招式"),mint,14,true);
                option(Trail::complete);
                line(TrailWork::join(a.full),soft,13);
                if(a.sp && art.innateSkill.contains(id)){
                    const auto& innate=art.innateSkill.at(id);
                    if(innate!=a.tree && art.talentInfo.contains(innate)){
                        for(const auto& point:art.talentInfo.at(innate).steps)if(point.effect==a.move){
                            title(L"同一招式也能用固有技能学会");
                            link(innate+L"  "+number(point.sp)+L" SP · "+a.move,chooseStep,point.sp,innate);
                            line(L"比较不传入「"+a.tree+L"」的实战路线。",soft,13);
                        }
                    }
                }
                title(L"点技能选择关键招式");
                for(auto& tree:a.full)link(tree,chooseCore,0,tree);
                line(L"追踪保留配招，固定时保存培养目标。",soft,13);
            }else{
                link(L"添加配招或选择招式",editor);
                if(art.innateSkill.contains(id))link(L"从固有技能选择 · "+art.innateSkill.at(id),chooseCore,0,art.innateSkill.at(id));
            }
        }else if(page.tab==8 && page.talent.empty()){
            title(L"按游戏中的位置、等级和技能辨认");
            if(u.offline)line(L"离线快照，操作前请和游戏核对。",gold,13);
            for(auto unit:book.unitsOf(n.id)){
                bool selected=unit->uid==st.uid;
                line((selected?L"本次  ":L"")+TrailWork::identify(book,*unit,true),selected?mint:white,14,true);
                std::vector<std::wstring> details;
                for(auto& k:unit->skills)details.push_back(k.name+L" "+(k.sp<0?L"?":number(k.sp)));
                line(L"#"+std::to_wstring(unit->uid)+L"   "+TrailWork::join(details),soft,13);
                if(t.focus && unit->needsConsent())line(states[t.focus].uid==unit->uid?
                    L"主力进阶 · 配种时记得选留目标技能":L"出战队员 · 需要时可单次选用",gold,13);
                if(t.team.protectedUnit(*unit))line(L"已分给其他目标队员",gold,13);
                else if(!t.focus && t.team.mismatch(*unit))line(L"不是目标体型",gold,13);
                else if(unit->reserved)line(L"已保护 · 自动规划会避开",gold,13);
                else if(t.focus && unit->lineup)line(n.succession() && selected?L"本次传承已选用":L"主力或计划用料 · 已保留",gold,13);
                else if(t.focus && unit->locked())link(L"出战保护中 · 去调整",myParty);
                else if(!selected && !u.trailTrial){
                    bool ok=std::all_of(n.keep.begin(),n.keep.end(),[&](auto& k){return unit->hasSkill(k);});
                    if(ok)link(L"比较使用这只的方案",pickUnit,int(unit->uid));
                    else line(L"缺少本代需要保留的技能",gold,13);
                }
                if(!u.trailTrial && !u.reserveLoadError && !u.directory.empty())
                    link(unit->reserved?L"解除个体保护":L"保护此个体 · 不作材料",protectUnit,int(unit->uid));
                y+=10;
            }
        }else if(!page.talent.empty()){
            auto& key=page.talent;
            line(key,gold,19,true);
            const auto& build=t.loadout();
            if(!page.other && std::find(n.keep.begin(),n.keep.end(),key)!=n.keep.end()){
                link(L"看完整传递路径",highlight,t.focus,key);
                if(traceKey==key){
                    auto path=t.trace(states,t.focus,key);
                    if(path.size()>1){
                        std::wstring via;
                        for(auto it=path.rbegin();it!=path.rend();++it){
                            if(via.size()>96){via+=L" …";break;}
                            via+=(via.empty()?L"":L" · ")+book.name(t.nodes[*it].id);
                        }
                        line(L"涉及  "+via,mint,13);
                    }
                }
            }
            if(!u.trailTrial && art.talentInfo.contains(key)){
                bool has=std::find(build.begin(),build.end(),key)!=build.end();
                if(has || build.size()<3)link(has?L"从目标配招移除":L"加入目标配招并预览",changeSkill,0,key);
                else link(L"已有三项，前往调整目标配招",editor);
            }
            if(!page.other && st.sources.contains(key))line(st.sources.at(key),soft);
            if(!page.other && st.points.contains(key))line(st.points.at(key),mint);
            if(talents.contains(key)){
                const auto& s=talents.at(key);
                line(s.sourceLabel()+(s.maxSp?L"   ·   满级 "+number(s.maxSp)+L" SP":L""),skyBlue);
                line(rules(s),gold);
                for(auto& sub:s.inputs){
                    int cap=talents.contains(sub)?talents.at(sub).maxSp:0;
                    talent(sub,!s.requiredSp && cap?number(cap)+L" SP   ":L"前置   ");
                }
            }
            if(art.talentInfo.contains(key)){
                const auto& info=art.talentInfo.at(key);
                for(auto& [name,r]:talents)if(std::find(r.inputs.begin(),r.inputs.end(),key)!=r.inputs.end())
                    talent(name,L"可进化或合成   ");
                title(L"投入 SP 与招式效果");
                bool selectable=!u.trailTrial && (std::find(build.begin(),build.end(),key)!=build.end() ||
                    (build.empty() && art.innateSkill.contains(t.nodes.front().id) && art.innateSkill.at(t.nodes.front().id)==key));
                if(selectable)line(L"点招式设为实战目标，先比较路线。",soft,13);
                for(int j=0;j<int(info.steps.size());++j){
                    const auto& step=info.steps[j];auto effect=art.stepEffect(info,j);
                    auto label=number(step.sp)+L"   "+step.effect+L"   "+effect.cost;
                    if(selectable)link(label,chooseStep,step.sp,key);
                    else line(label,white,14,true);
                    line(effect.description,soft,13);
                }
                if(info.steps.empty())line(info.summary);
                line(info.evo,gold,13);
                if(!info.owners.empty()){
                    title(L"来源怪物");for(auto sp:info.owners)monster(sp);
                }
            }else line(L"暂无招式资料",soft);
        }else if(page.tab==5){
            const auto& build=t.loadout();
            line(L"目标配招   "+number(int(build.size()))+L" / 3",mint,15,true);
            buildHint(build);
            line(L"选技能会自动重算整树，忽略目标指定配方。保存后更新追踪配招。",soft,13);
            for(auto& k:build)link(L"−   "+k,changeSkill,0,k);
            title(term.empty()?L"可选技能 · 固有和进化优先":L"搜索结果");
            auto query=UI::skillSearchText(term);
            int found=0;
            std::set<std::wstring> shown(build.begin(),build.end());
            auto offer=[&](const std::wstring& k){
                if(!shown.insert(k).second || !art.talentInfo.contains(k))return;
                auto& info=art.talentInfo.at(k);
                if(!query.empty() && UI::skillSearchText(k+L" "+info.summary).find(query)==std::wstring::npos)return;
                ++found;
                if(build.size()<3)link(L"＋   "+k,changeSkill,0,k);
                else talent(k,L"查看   ");
            };
            if(art.innateSkill.contains(id))offer(art.innateSkill.at(id));
            for(auto& [name,rule]:talents)for(auto& sub:rule.inputs)
                if(std::find(build.begin(),build.end(),sub)!=build.end() ||
                   (art.innateSkill.contains(id) && sub==art.innateSkill.at(id)))offer(name);
            for(auto unit:book.unitsOf(id))for(auto& s:unit->skills)offer(s.name);
            for(auto& k:art.talentOrder)offer(k);
            if(!found)line(L"未找到其他匹配技能",soft);
        }else if(page.tab==6){
            title(L"更换 "+book.name(n.id));
            if(page.partnerSkill.empty())showShortcut(t.focus);
            else line(L"仅列出持有「"+page.partnerSkill+L"」的可用个体。",mint,13,true);
            if(t.practiceMate(t.focus)){
                line(L"子代选回 "+book.name(t.nodes[n.parent].id)+L"，搭档不限系别。请核对要传的技能。",white,14,true);
            }else if(auto rule=t.flexibleSlot(book,t.focus)){
                line(book.describe(*rule),white,14,true);
                const int a=n.parent+1,mate=a==t.focus?t.nodes[a].end:a;
                line(L"保留 "+book.name(t.nodes[mate].id)+L"，可换"+Book::family(e.family)+
                     (rule->parents.empty() && book.entries.at(t.nodes[mate].id).rank!=rule->rank?
                       L"中的 "+wide(rule->rank)+L" 级怪物。":L"的其他怪物。"),soft,13);
            }else line(L"只列出能与另一方配成上代的怪物。",soft,13);
            if(st.covered)line(L"换料后另配"+book.name(t.nodes[n.parent].id)+L"，保留现有个体。",gold,13,true);
            int count=0;Snapshot empty{};
            const auto query=UI::skillSearchText(term);
            for(auto& m:t.alternatives(book,u.frozen?*u.frozen:empty,u.pins,art.skillCtx,access,states,page.partnerSkill)){
                const auto sp=m.id;
                const auto& entry=book.entries.at(sp);
                auto label=wide(entry.rank)+L"   "+book.name(sp);
                if(!query.empty() && UI::skillSearchText(label+Book::family(entry.family)+m.skill+m.chance).find(query)==std::wstring::npos)continue;
                if(!page.partnerSkill.empty())label+=L" #"+number(m.uid)+L"  已投 "+number(m.points)+L" SP";
                else if(m.points>=0)label+=L"  "+m.skill+L" "+number(m.points)+L" SP";
                else if(m.uid)label+=m.level>0?L"  Lv."+number(m.level)+L" 可用":L"  可用";
                else if(m.free)label+=L"  核对个体";
                else if(m.owned)label+=L"  已占用或受保护";
                if(book.precious(sp))label+=L" · 稀有";
                else if(!m.chance.empty())label+=L" · 可抓 · 随机"+m.chance;
                else if(!m.owned && !access.estimated && access.places.contains(sp))label+=L" · 可直抓";
                link(label,swapParent,int(sp));++count;
            }
            if(!count)line(page.partnerSkill.empty()?L"没有符合条件的替代材料，可在上代切换配方。":
                L"暂无可用的同技能亲本。可检查队伍保护，或换上代配方。",gold);
        }else if(page.tab==0){
            line(st.label(n.end>t.focus+1),st.materials || (st.ready && st.action.empty())?mint:gold,16,true);
            if(st.unknown && st.availablePairs && !st.unverified)
                line(L"本种数量未确认，已核对下方双亲的材料。",soft,13);
            if(st.source())line(L"#"+std::to_wstring(st.source())+(st.level>=0?L"  ·  Lv."+number(st.level):L""),soft,14);
            if(st.choosePair && !page.other && !u.trailTrial){
                const auto a=t.focus+1,b=t.nodes[a].end;
                line(book.name(t.nodes[a].id)+L" #"+number(states[a].source())+L" × "+
                     book.name(t.nodes[b].id)+L" #"+number(states[b].source()),mint,14,true);
                link(L"预览用这两只作亲本",selectPair,t.focus,
                     std::to_wstring(states[a].source())+L"/"+std::to_wstring(states[b].source()));
            }
            showShortcut(t.focus);
            for(int j=t.focus+1;j<n.end;j=t.nodes[j].end)showShortcut(j);
            if(!t.focus && !page.other && shorter.offered())
                link(L"预览使用队员的路线 · "+shorter.label(),shorterRoute);
            if(!page.other && (st.candidate || st.alternative)){
                if(auto unit=book.findUnit(st.candidate?st.candidate:st.alternative)){
                    for(auto& k:t.nodes[n.parent].keep)if(unit->hasSkill(k))
                        line(L"可直接传 "+k+L"，不用再从前置进化。",mint,14,true);
                    line(st.alternative?L"已为你保留原双亲方案，也可以改用队里这只。":L"这是出战队员。想让它参与这次配种，选用这只即可。",soft,13);
                    if(!u.trailTrial)link(L"预览选用 #"+number(unit->uid)+L" 作亲本",pickUnit,int(unit->uid));
                }
            }
            if(!st.unavailable.empty() && !st.candidate && !st.ready)
                line(L"持有 "+number(st.owned)+L" 只 · "+st.unavailable+L"。需另找可用个体。",gold,13);
            if(n.mainAllowed() && st.uid){
                auto unit=book.findUnit(st.uid);
                if(unit && unit->party==1)line(L"已指定出战队员作亲本。实际配种会消耗这只怪。",gold,13);
            }
            if(n.specified() && !u.trailTrial && !st.covered)
                link(L"取消指定 #"+number(n.preferred)+L"，恢复自动选材",releaseUnit,t.focus);
            if(!page.other && !t.focus && !st.ready && !u.trailTrial){
                auto goalKey=Trail::innateEvolution(id,n.keep,art.skillCtx);
                if(!goalKey.empty()){
                    const auto& rule=talents.at(goalKey);
                    title(rule.inputs[0]+L" → "+goalKey);
                    line(L"本种自带 "+rule.inputs[0]+L"。双亲合计 "+number(rule.requiredSp)+
                         L" SP 后配种，子代选回本种，再选进化技能。",white,14,true);
                    for(auto unit:book.unitsOf(id))if(unit->party==1 && !unit->locked() && !t.team.protectedUnit(*unit) && unit->skillSp(rule.inputs.front())>=0){
                        const int paid=unit->skillSp(rule.inputs.front());
                        line(L"出战 #"+number(unit->uid)+L" 已投 "+number(paid)+L" SP，双亲还差 "+
                            number(std::max(0,rule.requiredSp-paid))+L" 点（未算搭档）。",gold,13);
                        link(L"预览用 #"+number(unit->uid)+L" 继续培养",practiceHere,int(unit->uid));
                        break;
                    }
                    link(L"用现有个体继续培养",practiceHere);
                    link(L"比较两只"+book.name(id)+L"配种",practiceTwins);
                    if(n.practice())line(L"双亲都会消耗。每次选回本种，保留卡片上的技能。",gold,13);
                }
            }
            auto confirmed=[](const Trail::Joint& o){return !o.node && !o.direct && !o.suggested() && !o.protectedSource;};
            const bool together=!page.other && !t.focus && std::count_if(joint.begin(),joint.end(),confirmed)>1;
            if(together){
                title(L"最后一代 · 预计投入与缺口");
                for(const auto& offer:joint)if(confirmed(offer)){
                    const auto missing=std::max(0,offer.goal-offer.total());
                    link(offer.input+L"  "+number(offer.total())+L"/"+number(offer.goal)+L" SP"+
                         (missing?L" · 差 "+number(missing):L" · 已达标"),highlight,0,offer.output);
                    for(auto& part:offer.parts)if(!states[part.index].ready){
                        std::wstring source;
                        for(auto& via:offer.parts)if(t.nodes[via.index].parent==part.index)
                            source+=(source.empty()?L"":L" + ")+book.name(t.nodes[via.index].id)+L" "+number(via.sp);
                        if(!source.empty())line(source+L" → 约 "+number(part.sp)+L" SP",skyBlue,13);
                    }
                }
                line(L"按每代折半估算，未算余点和后续升级。点技能可看传递路径。",soft,13);
            }
            if(!page.other)for(const auto& offer:joint){
                if(together && confirmed(offer))continue;
                if(offer.direct && !offer.suggested())continue;
                if(!offer.touches(t.focus) && (t.focus || !offer.suggested()))continue;
                title((offer.protectedSource?L"队员有这项技能  ·  ":offer.single?L"沿途可传  ·  ":offer.suggested()?L"双亲可一起传  ·  ":L"双亲合计  ·  ")+offer.input);
                line(book.name(t.nodes[offer.left].id)+L" × "+book.name(t.nodes[offer.right].id)+
                     L" → "+book.name(t.nodes[offer.node].id),white,14,true);
                line(offer.summary(),mint,14,true);
                if(offer.protectedSource){
                    for(auto part:offer.parts)if(part.active)
                        line(L"出战 "+book.name(t.nodes[part.index].id)+L" #"+number(part.active)+L" 仅试算，尚未选用",gold,13,true);
                }else if(offer.suggested())link(L"预览"+offer.label()+(offer.gain()>0?
                    L"  ·  多 "+number(offer.gain())+L" SP":offer.direct?L"  ·  保留本技能":L"  ·  需继续加点"),shareSkill,offer.node,offer.output);
                line(offer.available(),skyBlue,13);
                if(offer.node!=t.focus)link(L"定位到 "+book.name(t.nodes[offer.node].id),locate,offer.node);
                if(offer.node==t.focus || offer.suggested()){
                    for(const auto& part:offer.parts){
                        const int j=part.index;
                        if(states[j].ready)continue;
                        std::wstring source;
                        for(auto via:offer.parts)if(t.nodes[via.index].parent==j)
                            source+=(source.empty()?L"":L" + ")+book.name(t.nodes[via.index].id)+L" "+number(via.sp);
                        if(!source.empty())line(source+L" → "+book.name(t.nodes[j].id)+L" 约 "+number(part.sp)+L" SP",skyBlue,13);
                    }
                    line(L"每代按已投点数的一半估算。余点和升级不计入已投点数，配种前核对实数。",soft,13);
                }
                if(!t.focus)break;
            }
            auto conflict=occupied(u,st.uid);
            if(!conflict.empty())line(L"试算借用了「"+conflict+L"」的个体",blossom);
            if(!page.other && !st.wildOptions.empty()){
                line(L"野外可能带 "+TrailWork::join(st.wildOptions),gold,14,true);
                line(st.tryWild?L"这条路线需要抓到带该技能的个体。没带时可重抓或换来源。":
                     L"抓到后核对技能。有就可以沿树传递，没带也能按原配方使用。",soft,13);
                link(L"看捕获地点与技能条件",section,4);
            }
            if(!page.other && !st.actualBonus.empty())talent(st.actualBonus,L"这只已带  ·  ");
            const bool hasChildren=n.end>t.focus+1;
            const auto* requirement=st.plusPlan?&*st.plusPlan:
                n.parent>=0 && states[n.parent].plusPlan?&*states[n.parent].plusPlan:nullptr;
            if(requirement && !st.covered){
                const auto& p=*requirement;
                auto subject=st.plusPlan?id:t.nodes[n.parent].id;
                line(book.name(subject)+L"  ·  子代至少 +"+number(p.gate),p.phase==BreedLevels::met?mint:skyBlue,14,true);
                line(p.detail(),p.phase==BreedLevels::met?mint:gold,14);
                if(p.phase==BreedLevels::training){
                    line(p.left==p.right?L"建议两只各练至 Lv."+number(p.left)+L"。":
                        L"建议双亲等级  Lv."+number(p.left)+L" × Lv."+number(p.right),white);
                }else if(p.phase==BreedLevels::preparing && !p.base)
                    line(L"例如两只各练至 Lv."+number(p.first/2)+L"，也可一高一低，每只至少 Lv.10。",soft,13);
            }
            const bool atBench=hasChildren && !st.ready && states[t.focus+1].ready &&
                t.nodes[t.focus+1].end<n.end && t.nodes[t.nodes[t.focus+1].end].end==n.end &&
                states[t.nodes[t.focus+1].end].ready;
            auto parents=[&](){
                title(atBench?L"配种前核对双亲":L"本次配种材料");
                for(int j=t.focus+1;j<n.end;j=t.nodes[j].end){
                    auto& child=t.nodes[j];
                    const auto uid=states[j].source();
                    link(book.name(child.id)+(uid?L"  #"+std::to_wstring(uid):L"")+L"    "+states[j].label(child.end>j+1),locate,j);
                    if(auto unit=book.findUnit(states[j].uid)){
                        line(TrailWork::identify(book,*unit,true),unit->party==2?gold:soft,13);
                        if(unit->party==1)line(L"会消耗出战队员",gold,13);
                        else if(unit->party==2)line(L"会消耗替补队员",gold,13);
                        if(book.precious(unit->species))line(L"会消耗稀有个体",gold,13);
                    }
                }
                if(atBench){
                    if(!n.keep.empty())line(L"子代保留  "+TrailWork::join(n.keep),mint,14,true);
                    if(!st.materials && st.plusPlan && st.plusPlan->phase==BreedLevels::training)
                        link(L"查看练级任务",taskFilter,TrailWork::train);
                    else if(!st.materials)line(L"条件未齐，请核对等级和继承要求。",gold,13);
                    else line(L"游戏中预览产物和继承项，核对后再确认。",soft,13);
                }
            };
            if(atBench)parents();
            if(!t.focus){
                const auto& use=planWork.cost;
                if(use.pairs || use.unknown || use.hunts){
                    auto summary=L"配种 "+number(use.pairs)+L" 次";
                    if(use.stock)summary+=L" · 已选 "+number(use.stock)+L" 只";
                    if(use.hunts)summary+=L" · 补抓 "+number(use.hunts)+L" 只";
                    if(use.unknown)summary+=L" · 未确认 "+number(use.unknown)+L" 只";
                    if(use.decisions)summary+=L" · 队员待选 "+number(use.decisions)+L" 只";
                    line(summary,soft,13);
                }
                if(planWork.levels || planWork.sp){
                    std::wstring costs=L"现有个体  ·  ";
                    if(planWork.levels)costs+=L"共练 "+number(planWork.levels)+L" 级  ";
                    if(planWork.sp)costs+=L"需投 "+number(planWork.sp)+L" SP";
                    line(costs,soft,13);
                }
                if(!planWork.progress.empty())line(planWork.progress,planWork.achieved?mint:gold,14,true);
                auto aim=TrailWork::goal(art,t);
                if(aim.depth!=Trail::speciesOnly && aim.sp && !u.trailTrial)
                    link(L"核心  "+aim.move+L"  ·  "+number(aim.sp)+L" SP",aimMenu);
                else if(!u.trailTrial && !t.aim.full.empty())link(L"查看实战目标和完整配招",aimMenu);
                if(use.rare)link(L"含稀有材料 "+number(use.rare)+L" 只 · 去核对",locate,use.firstRare);
                if(!tasksOpen && planWork.counts[TrailWork::verify])
                    link(L"需确认 "+number(planWork.counts[TrailWork::verify])+L" 项  ·  查看原因",taskFilter,TrailWork::verify);
            }else if((n.end==t.focus+1 || st.ready) && !st.covered && book.precious(id)){
                line(st.ready?L"会消耗已持有的稀有个体。配种前请核对是否要保留。":
                    L"金属身躯的怪物较难捕获。可以先查其他配方或更换材料。",gold,13);
            }
            if(!st.covered && !u.trailTrial && !book.unitsOf(id).empty())
                link(L"核对个体与保护  ·  "+number(int(book.unitsOf(id).size()))+L" 只",seeUnits);
            if(!st.covered && hasChildren && !n.practice() && access.hints.contains(id)){
                const auto& h=access.hints.at(id);
                link(h.label(book.precious(id))+L"  ·  查看地点",section,4);
            }
            if(!page.other && !t.focus)buildHint(n.keep);
            if(auto unit=book.findUnit(st.source())){
                std::wstring label=TrailWork::identify(book,*unit,true);
                if(unit->unspentSp>=0)label+=L"   余 "+number(unit->unspentSp)+L" SP";
                line(label,soft);
                if(unit->party==2 && n.parent>=0)line(L"这次会消耗替补队员",gold,13);
                for(auto& task:planWork.tasks)if(task.kind==TrailWork::invest && task.node==t.focus)
                    line(task.detail,gold,14,true);
            }
            if(st.covered){
                int owner=n.parent;
                while(owner>0 && states[owner].covered)owner=t.nodes[owner].parent;
                if(owner>=0)line(L"已有 "+book.name(t.nodes[owner].id)+
                    (states[owner].source()?L" #"+number(states[owner].source()):L"")+L"，目前不消耗这只材料。",soft);
            }
            else if(!st.ready && !st.candidate){
                if(st.checkSkills)link(L"已有同种怪，查看技能差异",section,2);
                if(!st.recipe.empty())line(st.recipe,white,14,true);
                if(!st.condition.empty() && !st.plusPlan)line(st.condition,gold);
                if(!st.place.empty())line(st.place,mint);
                else if(!n.place.empty())line(L"地点线索  "+n.place,soft);
                if(!n.practice() && !st.candidate && (st.recipe.empty() || st.unverified))
                    line(n.note,soft,13);
            }
            kept();
            if(!u.trailTrial && n.parent>=0 && (!t.nodes[n.parent].practice() || t.practiceMate(t.focus))){
                if(auto rule=t.flexibleSlot(book,t.focus)){
                    line(book.describe(*rule),soft,13);
                    link(st.covered?L"换材料并另配上代":L"更换这只材料",swapList,t.focus);
                }else if(!st.covered)link(L"查看可替换材料",swapList,t.focus);
                if(!st.covered)link(L"仅重算这条分支",replanBranch);
            }
            if(!u.trailTrial && !page.other && hasChildren && !st.covered){
                if(n.remakeCount && !st.ready)link(L"改用已有个体",preferStock);
                else if(st.ready || st.candidate)link(L"保留现有个体，按下方双亲另配",preferPair);
            }
            if(!u.trailTrial && !page.other && !hasChildren && !e.recipes.empty() && !st.covered)
                link(st.ready || st.candidate?L"另配一只  ·  比较双亲与消耗":L"展开配种方案",expandParents);
            if(!t.focus && !u.trailTrial && book.chosen.contains(id)){
                if(alternative)line(L"正在看备选路线，原指定配方未变。",mint,13);
                else if(!u.trailFixed && revisions.empty() && u.frozen && !st.ready && u.pins.monsterSkills.contains(id)){
                    line(L"已指定配方。试算会保留其他目标的材料。",soft,13);
                    link(L"按配招另选材料",matchSkills);
                    if(noMatch)line(L"未找到符合全部配招的可用组合，可单独试算。",gold,13);
                }
            }
            if(hasChildren && !atBench && !st.ready && !st.covered && !st.candidate && !st.choosePair)parents();
            if(n.parent>=0)link(L"用于   "+book.name(t.nodes[n.parent].id),locate,n.parent);
            if(!u.trailTrial && !u.trailPath.empty() && t.focus && !page.other && (!u.trailFixed || t.anchor!=t.focus))
                link(u.storedTrail.nodes.empty()?L"固定这条分支":L"将固定路线换成这条分支",pinBranch,t.focus);
            if(revisions.empty() && (!u.trailTrial || u.pins.monsterSkills.contains(t.nodes[0].id)))
                link(!u.trailTrial?L"单独试算此目标":u.trailTrial==1?L"只看物种试算":L"带配招试算",solo);
        }else if(page.tab==1){
            if(id!=t.nodes[0].id && !t.upstream.contains(id))
                link(page.other?L"以它为目标看合成树":L"单独查看这条分支",openInspected,int(id));
            if(u.frozen && u.frozen->lookup(id).owned.value_or(0)>0)link(L"用它作材料升阶",fromMaterial,int(id));
            if(art.innateSkill.contains(id))talent(art.innateSkill.at(id),L"固有   ");
            line(e.notice,gold);
            if(art.profiles.contains(id)){
                const auto& profile=art.profiles.at(id);
                title(L"基础能力上限");
                const wchar_t* labels[]={L"HP",L"MP",L"攻击",L"防御",L"速度",L"智慧"};
                for(int k=0;k<6;++k){
                    int bar=w-111;
                    text(g,labels[k],x,y,53,13,soft,true);
                    SolidBrush bg{Color(edgeBlue)},fill{Color(skyBlue)};
                    g.FillRectangle(&bg,x+50,y+8,bar,5);
                    g.FillRectangle(&fill,x+50,y+8,bar*profile.cap[k]/std::max(1,art.maxCap[k]),5);
                    text(g,number(profile.cap[k]),x+w-49,y,49,14,white,true);y+=24;
                }
                for(int k=0;k<6;++k){
                    if(k%3==0)title(k?L"L 型追加特性":L"基础特性");
                    const auto& tr=profile.traits[k];
                    line(L"Lv."+number(Profiles::traitLevel[k])+L"   "+tr,white,14,true);
                    if(art.traitDesc.contains(tr))line(art.traitDesc.at(tr),soft,13);
                }
            }else line(L"暂无能力数据",soft);
        }else if(page.tab==2){
            if(!page.other){
                if(!t.focus)buildHint(n.keep);
                if(st.checkSkills){
                    title(L"同种个体 · 需要核对");
                    for(auto unit:book.unitsOf(id)){
                        std::wstring missing;
                        for(auto& k:n.keep)if(!unit->hasSkill(k))missing+=(missing.empty()?L"":L"、")+k;
                        line(L"#"+std::to_wstring(unit->uid)+L"  "+Individual::partyLabel(unit->party)+
                            (missing.empty()?L"  核对数量和占用":L"  缺 "+missing),gold,13);
                        for(auto& k:unit->skills)talent(k.name,k.sp<0?L"SP 未知   ":number(k.sp)+L" SP   ");
                    }
                }
                kept();
                if(auto unit=book.findUnit(st.source())){
                    title(L"个体 #"+std::to_wstring(st.source())+L" 已学"+(st.candidate?L" · 队员待选":L""));
                    for(auto& k:unit->skills)talent(k.name,k.sp<0?L"SP 未知   ":number(k.sp)+L" SP   ");
                }
            }
            title(L"本种固有技能");
            if(art.innateSkill.contains(id))talent(art.innateSkill.at(id));else line(L"暂无记录",soft);
            if(art.randomSkills.contains(id)){
                title(L"随机技能 · 请核对实际个体");
                for(auto& k:art.randomSkills.at(id)){
                    auto areas=WildSkill::regions(id,k);
                    talent(k,areas.empty()?L"":std::wstring(areas)+L" · ");
                }
            }
        }else if(page.tab==3){
            line(e.notice,gold);
            if(e.recipes.empty())line(L"暂无合成配方",soft);
            for(int j=0;j<int(e.recipes.size());++j){
                const auto& r=e.recipes[j];auto label=book.describe(r);
                title(!page.other && st.recipe==label?L"本路线配方":L"配方 "+number(j+1));
                line(label);line(r.condition,gold);
                if(r.childPlusMin){
                    auto p=BreedLevels::plan(r.childPlusMin,false,-1,-1,-1,-1);
                    line(L"两只均为 +0 时，"+p.goal()+L"，每只至少 Lv.10。",soft,13);
                }
                if(!page.other && !u.trailTrial)link(L"用此配方重算本分支",chooseRecipe,j);
                for(auto sp:r.parents)monster(sp);
            }
            if(!e.children.empty()){
                title(L"可作为指定材料合成");
                for(auto sp:e.children)monster(sp);
            }
        }else{
            if(access.estimated)line(L"尚未确认游戏进度，地点仅供预览。",gold);
            else if(access.places.contains(id)){
                const auto place=page.other?access.places.at(id):access.placeFor(id,n.keep);
                if(!place.empty())line(L"可直接捕获  ·  "+place,mint,15,true);
                else line(L"已开放地点抓不到所需随机技能，核对「技能」页的地区。",gold,14,true);
                if(book.precious(id))line(L"稀有材料，遇到和捕获都可能费时。",gold,13);
                if(!page.other && !st.covered){
                    if(!st.wildOptions.empty())line(L"留意 "+TrailWork::join(st.wildOptions)+L" · 随机携带，抓到后核对个体。",gold,14,true);
                    for(auto& task:planWork.tasks)if(task.kind==TrailWork::hunt && task.node==t.focus && task.quantity>1)
                        line(L"此处合计需抓 "+number(task.quantity)+L" 只，分给不同材料位。",mint,14,true);
                    auto extra=TrailWork::missingWild(art,n);
                    if(st.candidate)line(L"队内已有 #"+number(st.candidate)+L"，在「路线」中选用后无需补抓。",mint,14,true);
                    if(st.ready)line(L"已有可用个体，无需补抓。",soft);
                    else if(!extra.empty()){
                        line(L"直抓不保证带有「"+extra+L"」。建议保留技能来源。",gold,14,true);
                        if(!place.empty() && !u.trailTrial && n.end>t.focus+1 && TrailWork::canTryWild(art,n))
                            link(L"比较试抓带该技能的个体",useCatch);
                        link(L"检查这代需要传递的技能",section,2);
                    }else if(!st.ready && !u.trailTrial && n.end>t.focus+1)
                        link(L"比较改为直接捕获",useCatch);
                    else if(st.unknown)line(L"先核对库存，避免重复捕获。",soft);
                }
            }else if(access.hints.contains(id)){
                const auto& h=access.hints.at(id);
                line(h.label(book.precious(id))+L"  ·  "+h.place,gold);
                if(h.state==HuntAccess::Hint::story)line(L"需要先通关原木地区。",soft);
                if(h.state==HuntAccess::Hint::timeWindow)line(L"在游戏进度中确认时段。",soft);
            }
            else line(L"未找到符合当前进度和时段的地点。",gold);
            title(L"图鉴记录");line(e.notice,gold);
            if(e.locations.empty())line(L"暂无捕获地点",soft);
            for(auto& place:e.locations)line(place);
            link(L"设置游戏进度",progress);
        }
        g.Restore(clip);
        scrollMax=std::max(0,y+page.scroll-bottom);
        if(scrollMax){
            int h=bottom-startY,len=std::max(22,h*h/(h+scrollMax));
            SolidBrush bar{Color(0xff637d9b)};
            g.FillRectangle(&bar,width-8,startY+int((h-len)*double(page.scroll)/scrollMax),3,len);
            text(g,L"滚轮浏览详情",x,bottom+10,w-100,13,soft);
            button(g,{width-98,bottom+5,38,30},L"↑",scrollUp);
            button(g,{width-55,bottom+5,38,30},L"↓",scrollDown);
        }
    }
    template<class UI>
    void taskList(UI& u,Graphics& g){
        const int x=view.x+14,y=view.y+10,w=view.w-28;
        const int col=w/6;
        for(int k=-1;k<TrailWork::kinds;++k){
            int count=k<0?int(planWork.tasks.size()):planWork.counts[k];
            button(g,{x+(k+1)*col,y,col-5,32},std::wstring(k<0?L"全部":TrailWork::labels[k])+L" "+number(count)+(k==TrailWork::hunt?L"只":L""),
                   taskFilter,k,k==taskKind);
        }
        std::vector<int> rows;
        for(int i=0;i<int(planWork.tasks.size());++i)
            if(taskKind<0 || taskKind==planWork.tasks[i].kind)rows.push_back(i);
        taskCapacity=std::max(1,(view.h-103)/66);
        int total=int(rows.size());
        taskOffset=std::clamp(taskOffset/taskCapacity,0,std::max(0,(total-1)/taskCapacity))*taskCapacity;
        if(!total){
            text(g,planWork.achieved?L"本阶段已完成":L"这一类暂时没有任务",x+8,y+64,w-24,17,mint,true);
            text(g,planWork.achieved?planWork.progress:L"切换到「全部」查看其他可推进的步骤",x+8,y+99,w-24,14,soft);
        }
        for(int j=taskOffset;j<std::min(total,taskOffset+taskCapacity);++j){
            auto& item=planWork.tasks[rows[j]];
            auto id=u.itinerary.nodes[item.node].id;
            Box cardBox{x,y+43+(j-taskOffset)*66,w,59};
            int rowY=cardBox.y;
            const bool hot=inside(cardBox,mx,my);
            DWORD ink=item.kind==TrailWork::verify?gold:item.kind==TrailWork::breed?mint:skyBlue;
            pill(g,cardBox,hot?0xff233d53:0xff192739,hot?skyBlue:edgeBlue);
            u.art.icon(g,id,x+10,rowY+9,40);
            text(g,TrailWork::labels[item.kind],x+61,rowY+18,52,14,ink,true);
            text(g,item.title,x+118,rowY+6,w-157,15,white,true);
            auto detail=item.detail;
            if(item.kind==TrailWork::breed && item.node>0)
                detail=L"用于 "+TrailWork::purpose(u.book,u.itinerary,item.node)+(u.itinerary.nodes[item.node].keep.empty()?L"":L"  ·  "+item.detail);
            text(g,detail,x+118,rowY+31,w-157,13,soft);
            text(g,L"›",x+w-23,rowY+13,20,21,ink);
            add(cardBox,openTask,rows[j]);
        }
        int by=view.y+view.h-43;
        if(total>taskCapacity){
            if(taskOffset)button(g,{x,by,74,32},L"上一页",taskPage,-1);
            if(taskOffset+taskCapacity<total)button(g,{x+w-74,by,74,32},L"下一页",taskPage,1);
            text(g,number(taskOffset/taskCapacity+1)+L" / "+number((total+taskCapacity-1)/taskCapacity),
                 x+w/2-19,by+5,104,14,soft);
        }else text(g,L"点击任务回到对应节点。未确认的库存不计入补抓。",x+3,by+6,w-10,13,soft);
    }
    template<class UI>
    void confirmParents(UI& u,Graphics& g,int width,int height){
        const auto& p=*pendingEdit;
        const auto& n=p.route.nodes[p.start];const auto& s=p.states[p.start];
        const int w=std::min(width-50,676),h=std::min(height-24,486),x=(width-w)/2,y=(height-h)/2;
        pill(g,{x,y,w,h},0xff162334,0xff4d647a);
        text(g,p.title,x+24,y+17,w-48,21,white,true);
        text(g,L"只改合成树预览。请在游戏内核对配种结果后再操作。",x+25,y+51,w-48,14,soft);
        const int card=(w-86)/2;
        int column=0;
        for(auto [j,uid]:p.consent){
            const int left=x+24+column++*(card+38);
            pill(g,{left,y+84,card,145},0xff1c2c42,edgeBlue);
            if(auto unit=u.book.findUnit(uid);unit && p.states[j].uid==uid){
                u.art.icon(g,unit->species,left+12,y+95,44);
                text(g,u.book.name(unit->species)+L"  #"+number(uid),left+65,y+95,card-72,16,white,true);
                text(g,TrailWork::identify(u.book,*unit,true),left+66,y+119,card-74,13,unit->party==1?gold:soft);
                int row=y+148;
                for(const auto& k:unit->skills){
                    if(row>y+202)break;
                    const bool match=std::find(n.keep.begin(),n.keep.end(),k.name)!=n.keep.end();
                    text(g,(match?L"✓  ":L"")+k.name,left+14,row,card-108,14,match?mint:soft,match);
                    text(g,k.sp>=0?number(k.sp)+L" SP":L"未登记",left+card-75,row,70,14,match?mint:soft,match);
                    row+=24;
                }
            }else text(g,L"个体已变化，请重新选择",left+15,y+141,card-22,14,gold,true);
        }
        text(g,L"×",x+w/2-9,y+140,30,24,soft,true);
        u.art.icon(g,n.id,x+25,y+243,41);
        text(g,L"子代   "+u.book.name(n.id),x+77,y+250,w-276,17,white,true);
        text(g,s.label(true),x+w-199,y+251,178,15,s.materials?mint:gold,true);
        int row=y+292;
        for(auto& key:n.keep){
            int paid=0;bool known=true;std::wstring donors;
            for(auto [j,uid]:p.consent)if(auto parent=u.book.findUnit(uid);parent && parent->hasSkill(key)){
                donors+=(donors.empty()?L"":L"、")+u.book.name(parent->species);
                int sp=parent->skillSp(key);
                if(sp<0)known=false;
                else paid+=sp;
            }
            std::wstring detail;
            if(!donors.empty())detail=donors+L" 直传"+(known?L"  ·  子代约 "+number(paid/2)+L" SP":L"  ·  投入待确认");
            else if(s.points.contains(key))detail=s.points.at(key);
            else if(s.sources.contains(key))detail=s.sources.at(key);
            else detail=L"请核对来源";
            text(g,L"留  "+key,x+28,row,202,14,skyBlue,true);
            text(g,detail,x+234,row,w-258,14,s.unresolved.contains(key)?gold:white);row+=25;
        }
        if(n.keep.empty())text(g,L"未指定子代技能，可在节点的「留技能」中调整。",x+27,row,w-54,14,soft);
        rule(g,x+24,y+h-110,w-48);
        text(g,!p.barrier.empty()?p.barrier:p.impact.empty()?L"实际配种会消耗两只亲本。":p.impact,
             x+26,y+h-96,w-52,14,gold,true);
        button(g,{x+w-286,y+h-56,110,36},L"取消  Esc",discardPreview);
        if(p.barrier.empty())button(g,{x+w-165,y+h-56,139,36},L"选为亲本",applyPreview,0,true);
    }
    template<class UI>
    void compare(UI& u,Graphics& g,int width,int height){
        auto& p=*pendingEdit;
        links.clear();
        SolidBrush shade{Color(0xb2080e18)};g.FillRectangle(&shade,0,0,width,height);
        if(!p.consent.empty()){confirmParents(u,g,width,height);return;}
        int w=std::min(692,width-68),h=std::min(574,height-30),x=(width-w)/2,y=(height-h)/2;
        pill(g,{x,y,w,h},0xff162334,0xff4d647a);
        text(g,p.title,x+25,y+17,w-52,21,white,true);
        text(g,L"只调整预览。原追踪和固定路线保持不变。",x+26,y+53,w-52,14,soft);
        auto& a=planWork;auto& b=p.work;
        int rowY=y+88;
        auto row=[&](const std::wstring& key,int from,int to){
            text(g,key,x+32,rowY,232,14,soft);
            text(g,number(from),x+272,rowY,98,15,white,true);
            text(g,number(to),x+413,rowY,98,15,white,true);
            text(g,to==from?L"—":(to>from?L"+":L"")+number(to-from),x+564,rowY,86,15,
                 to==from?soft:to>from?gold:mint,true);rowY+=25;
        };
        text(g,L"剩余工作",x+31,rowY,228,14,skyBlue,true);
        text(g,L"当前",x+271,rowY,98,14,skyBlue,true);text(g,L"调整后",x+413,rowY,98,14,skyBlue,true);
        text(g,L"变化",x+564,rowY,86,14,skyBlue,true);
        rowY+=28;rule(g,x+24,rowY-4,w-48);
        row(L"配种次数",a.cost.pairs,b.cost.pairs);
        row(L"补抓数量",a.cost.hunts,b.cost.hunts);
        row(L"未确认的材料数量",a.cost.unknown,b.cost.unknown);
        row(L"需确认的任务",a.counts[TrailWork::verify],b.counts[TrailWork::verify]);
        row(L"稀有材料",a.cost.rare,b.cost.rare);
        row(L"已选用的现有个体",a.cost.stock,b.cost.stock);
        row(L"已知亲本还要练的等级",a.levels,b.levels);
        auto pendingSP=[](const TrailWork& work){
            return work.sp?nullptr:work.cost.decisions?L"待选亲本":work.cost.hunts?L"抓到后算":work.cost.unknown?L"待确认":nullptr;
        };
        if(pendingSP(a) || pendingSP(b)){
            text(g,L"当前双亲还需投入的 SP",x+32,rowY,232,14,soft);
            text(g,pendingSP(a)?pendingSP(a):number(a.sp),x+272,rowY,118,14,white,true);
            text(g,pendingSP(b)?pendingSP(b):number(b.sp),x+413,rowY,118,14,white,true);
            text(g,L"—",x+564,rowY,86,15,soft);rowY+=25;
        }else row(L"当前双亲还需投入的 SP",a.sp,b.sp);
        rule(g,x+24,rowY+1,w-48);rowY+=11;
        auto& n=p.route.nodes[p.start];
        const auto aim=TrailWork::goal(u.art,p.route);
        auto id=n.id;
        auto& st=p.states[p.start];
        std::wstring summary;
        if(p.pair>=0){
            const auto& pair=p.route.nodes[p.pair];
            summary=p.consent.empty()?(p.states[p.pair].materials?L"可配  ":L"准备  "):L"选用  ";
            for(int j=p.pair+1;j<pair.end;j=p.route.nodes[j].end){
                if(j>p.pair+1)summary+=L" × ";
                summary+=u.book.name(p.route.nodes[j].id);
                if(p.states[j].uid)summary+=L" #"+number(p.states[j].uid);
            }
            summary+=L" → "+u.book.name(pair.id);
        }else if(st.uid){
            if(auto unit=u.book.findUnit(st.uid))summary=u.book.name(id)+L" · "+TrailWork::identify(u.book,*unit);
        }else if(n.end>p.start+1){
            for(int j=p.start+1;j<n.end;j=p.route.nodes[j].end)
                summary+=(summary.empty()?L"":L" × ")+u.book.name(p.route.nodes[j].id);
            summary+=L" → "+u.book.name(id);
        }else summary=u.book.name(id)+L" · "+(st.place.empty()?n.note:st.place);
        text(g,summary,x+27,rowY,w-55,15,white,true);rowY+=26;
        std::wstring target=aim.depth==Trail::speciesOnly?L"只要求物种，不保证配招。":
            L"本次目标  "+TrailWork::join(p.route.nodes.front().keep);
        text(g,target,x+27,rowY,w-55,14,skyBlue,true);rowY+=25;
        if(!p.estimate.empty())
            text(g,p.estimate,x+27,rowY,w-55,14,mint,true);
        else if(aim.depth!=Trail::speciesOnly && aim.sp)
            text(g,L"关键招式  "+aim.tree+L"  "+number(aim.sp)+L" SP  ·  "+aim.move,x+27,rowY,w-55,14,soft);
        rowY+=25;
        std::vector<std::wstring> omitted;
        const auto& active=p.route.nodes.front().keep;
        for(auto& key:aim.full)if(std::find(active.begin(),active.end(),key)==active.end())omitted.push_back(key);
        std::wstring caution;
        if(p.fromStock){
            for(int j=1;j<int(p.states.size());++j)if(p.route.livePair(j,p.states)){
                const int first=j+1,second=p.route.nodes[first].end;
                auto name=[&](int k){return u.book.name(p.route.nodes[k].id);};
                auto step=name(first)+L" × "+name(second)+L" → "+name(j);
                if(caution.size()+step.size()>44)break;
                caution+=(caution.empty()?L"":L"    ·    ")+step;
            }
        }else if(!p.together.empty())caution=L"本代目标  "+p.together+L"  ·  只调整继承选择，双亲和配方不变。";
        else if(p.editingKeep && p.start)caution=L"上代仍需  "+TrailWork::join(p.route.nodes[n.parent].keep);
        else if(n.practice())caution=L"双亲都会消耗。每代子代选回 "+u.book.name(n.id)+
            (p.pair>=0?L"。先留 "+TrailWork::join(p.route.nodes[p.pair].keep):L"。");
        else if(auto it=std::find_if(p.route.nodes.begin(),p.route.nodes.end(),[](const auto& item){return item.remakeCount>0;});
                it!=p.route.nodes.end())caution=L"另配 "+u.book.name(it->id)+L"  ·  这一步保留原有个体，新配出的个体可接续路线。";
        else if(!omitted.empty())caution=L"暂不要求  "+TrailWork::join(omitted)+L"  ·  后续补齐可能需要再配种";
        else if(!p.route.nodes[p.start].keep.empty() && p.start)
            caution=L"本代保留  "+TrailWork::join(p.route.nodes[p.start].keep);
        if(!caution.empty())text(g,caution,x+27,rowY,w-55,14,gold,true);
        rowY+=24;
        std::wstring risk;
        int teamCount=0;
        for(int i=1;i<int(p.states.size());++i)if(auto unit=u.book.findUnit(p.states[i].uid)){
            if(unit->party==2 || unit->party==1)++teamCount;
        }
        auto issue=std::find_if(p.states.begin(),p.states.end(),[](auto& state){return state.unverified;});
        if(issue!=p.states.end() && !issue->unresolved.empty()){
            auto& [key,index]=*issue->unresolved.begin();
            risk=key+L" 来源未确认 · 请核对"+u.book.name(p.route.nodes[index].id)+L"的技能";
        }else if(b.cost.rare)risk=L"将使用稀有材料，请确认愿意消耗这些个体。";
        else if(!st.condition.empty() && !st.plusPlan)risk=L"需核对 "+st.condition;
        else if(teamCount)risk=L"会消耗 "+number(teamCount)+L" 只队员，配种前请核对个体。";
        else if(b.cost.unknown)risk=L"仍有库存或条件待核，实际补抓数量可能增加。";
        else if(b.counts[TrailWork::verify])risk=L"还有特殊配方或继承条件待核对。";
        if(n.note==L"手动试抓" && !st.ready)risk=L"随机技能不保证出现。补抓数量按最低需求计算，抓到后请核对 "+TrailWork::missingWild(u.art,n);
        if(!p.impact.empty())risk=p.impact;
        if(!p.barrier.empty())risk=p.barrier;
        text(g,risk.empty()?L"未发现新增的技能缺口":risk,x+27,rowY,w-55,14,risk.empty()?mint:gold,true);
        text(g,p.spare.empty()?L"练级和 SP 只统计当前可核对的个体，后代出生后再计算。":p.spare,x+27,rowY+25,w-55,13,soft);
        button(g,{x+w-286,y+h-56,110,36},L"取消  Esc",discardPreview);
        if(p.barrier.empty())button(g,{x+w-165,y+h-56,139,36},p.fromStock?L"选用并预览":p.impact.empty() || p.early?L"采用此方案":L"仍采用此方案",applyPreview,0,true);
    }
    template<class UI>
    void paint(UI& u,Graphics& g,int width,int height){
        auto& t=u.itinerary;
        configure(g);g.Clear(Color(journalInk));links.clear();u.art.wanted.clear();
        if(picker.active){
            if(lineup.visible)lineup.paint(u,*this,g,width,height);
            else picker.paint(u,*this,g,width,height);
            if(partyPanel){partyPanel->paint(u,*this,g,width,height);return;}
            if(plans.managing)plans.paint(u,*this,g,width,height);
            else if(!progressPanel && picker.group==TrailPicker::tracked)
                plans.feedback(u,*this,g,12,height-55,width>=1250?224:188);
            if(progressPanel)progressPanel->paint(*this,g,width,height);
            return;
        }
        if(t.nodes.empty())return;
        const auto target=t.nodes[0].id;
        auto access=u.trailAccess();
        Snapshot empty{};const auto& snap=u.frozen?*u.frozen:empty;
        if(checks.size()!=t.nodes.size() || checkedRevision!=u.book.revision || checkedAccess!=access){
            checks=u.trailTrial?t.check(u.trialBook(),snap,u.trialGoals(target),access,&u.art.skillCtx):
                                t.check(u.book,snap,u.pins,access,&u.art.skillCtx);
            joint.clear();shortcuts.clear();shorter={};earlier.reset();
            if(!u.trailTrial){
                if(checkedRevision!=u.book.revision)followCompleted(t);
                joint=t.jointSkills(u.book,u.art.skillCtx,checks,true);
                if(!joint.empty()){
                    auto next=t;
                    if(next.advanceEvolutions(u.book,snap,u.pins,u.art.skillCtx,access))earlier=std::move(next);
                }
                shortcuts=StockShortcut::find(t,u.book,snap,u.pins,u.art.skillCtx,checks);
                if(revisions.empty())shorter=StockRoute::find(t,u.book,snap,u.pins,u.art.skillCtx,access,checks);
            }
            unfinished.assign(t.nodes.size(),0);
            for(int i=1;i<int(t.nodes.size());++i)if(!checks[i].covered && !checks[i].ready && t.nodes[i].end>i+1)
                unfinished[i]=t.nodes[i].id;
            checkedRevision=u.book.revision;
            checkedAccess=access;
            planWork.refresh(u.book,u.art,t,checks,access);
            refreshReview(u);
        }
        const auto& states=checks;
        auto old=view;
        int left=width>=1250?184:156,right=width>=1250?370:328;
        const auto family=TrailWork::parents(u.book,t,states);
        const bool showParents=(family[0].present || family[1].present) && !tasksOpen && t.nodes.size()>3;
        const int canvasTop=showParents?176:111;
        view={left,canvasTop,width-left-right,height-canvasTop-73};
        layout(t);
        if(resetView){frame(t.focus,false);resetView=false;}
        else if(view.w!=old.w || view.h!=old.h){
            if(autoFit)frame(t.focus,true);
            // A parent arriving or leaving changes the header, not the
            // window. Keep a manually positioned branch at the same pixel.
            else {dx+=(view.w-old.w)*.5f;dy+=(view.h-old.h+old.y-view.y)*.5f;}
        }
        SolidBrush side{Color(0xff151f2e)},bg{Color(0xff0e1623)};
        g.FillRectangle(&side,0,0,left,height);g.FillRectangle(&side,width-right,0,right,height);
        g.FillRectangle(&bg,view.x,view.y,view.w,view.h);
        if(tasksOpen)taskList(u,g);
        else graph(u,g,states);
        // Trim hit boxes to the viewport. A panned card must never steal sidebar clicks.
        for(auto& l:links){
            auto& b=l.rect;
            int r=std::min(view.x+view.w,b.x+b.w),bottom=std::min(view.y+view.h,b.y+b.h);
            b.x=std::max(b.x,view.x);b.y=std::max(b.y,view.y);b.w=r-b.x;b.h=bottom-b.y;
        }
        if(showParents){
            const int cell=(view.w-34)/2;
            int xx=left+13;
            for(const auto& parent:family){
                const int i=parent.node;
                const bool here=t.focus>=i && t.focus<t.nodes[i].end;
                Box tile{xx,112,cell,56};bool hot=inside(tile,mx,my);
                auto color=parent.present?mint:gold;
                pill(g,tile,hot?0xff263d53:parent.present?0xff142f35:0xff1c2a3e,hot?skyBlue:here?color:edgeBlue);
                u.art.icon(g,t.nodes[i].id,xx+9,121,38);
                text(g,parent.name,xx+55,118,cell-129,14,white,true);
                text(g,parent.state,xx+cell-68,119,65,12,color,true);
                text(g,parent.transfer,xx+55,141,cell-62,cell<305?12:13,parent.present?mint:skyBlue,true);
                add(tile,locate,i);xx+=cell+8;
            }
        }
        const wchar_t* origin=lineup.returnHere?L"‹  返回培养计划":picker.group==TrailPicker::team?L"‹  返回配队推荐":
            picker.group==TrailPicker::upgrades?L"‹  返回升阶路线":picker.group==TrailPicker::ranch?L"‹  返回牧场选材":
            picker.group==TrailPicker::tracked?L"‹  返回我的规划":L"‹  返回选怪列表";
        button(g,{14,12,left-28,35},picker.returnable?origin:u.treeReturnLabel(),picker.returnable?returnResults:leave);
        int titleRoom=width-left-594;
        text(g,(t.team.size?TeamWorkshop::sizeOf(t.team.size)+L" · ":titleRoom>=350?std::wstring(L"合成树   /   "):L"")+u.book.name(target),left+16,15,
             titleRoom-(u.trailTrial?0:112),20,white,true);
        if(!u.trailTrial)button(g,{width-682,13,110,34},
            std::wstring(t.loadout().empty() && t.nodes.size()>1?L"培养目标":Trail::depthNames[t.depth()])+L"  ▾",aimMenu,0,page.tab==7);
        int x=width-562;
        button(g,{x,13,102,34},access.estimated?L"设置进度":L"游戏进度",progress,0,access.estimated);
        button(g,{x+110,13,108,34},u.trailTrial?L"退出试算":L"重新规划",redo);
        if(!u.trailTrial)button(g,{x+226,13,112,34},L"目标配招",editor,0,page.tab==5);
        else if(u.pins.monsterSkills.contains(target))
            button(g,{x+226,13,112,34},u.trailTrial==1?L"只看物种":L"带配招试算",solo);
        if(!revisions.empty()){
            button(g,{x+346,13,69,34},L"撤销",undo);
            if(changed(u))button(g,{x+421,13,123,34},u.pins.counts.contains(target)?L"保存配招":L"追踪并保存",applySkills,0,true);
            else if(!u.trailPath.empty())button(g,{x+421,13,123,34},u.storedTrail.nodes.empty()?
                L"固定整棵树":plans.savedFor(u,target)?L"保存路线":L"替换固定路线",pin,0,true);
        }else if(!u.trailTrial && !u.trailFixed && proposal && picker.returnable &&
                 picker.group==TrailPicker::team && picker.teams.road.fixed &&
                 picker.teams.road.pin==pinRevision && t.samePlan(picker.teams.road.route)){
            text(g,L"✓  沿用固定路线",x+374,19,175,15,mint,true);
        }else if(!u.trailTrial && !u.trailPath.empty()){
            button(g,{x+346,13,198,34},u.trailFixed?t.anchor?L"取消分支固定":L"取消固定":u.storedTrail.nodes.empty()?
                   L"固定整棵树":L"替换固定路线",pin,0,!u.trailFixed);
        }else text(g,u.trailTrial?L"试算中 · 不会更改固定路线":L"选择存档后可固定",x+350,20,202,14,gold,true);
        rule(g,0,59,width,edgeBlue);
        button(g,{10,70,left-20,35},L"查怪 / 新建   Ctrl+F",browse);
        int half=(left-26)/2;
        button(g,{10,112,half,32},L"牧场",browseRanch);
        button(g,{16+half,112,half,32},L"配队",browseTeam);
        button(g,{10,151,left-20,33},L"出战保护  ›",myParty);
        int startY=195;
        if(shorter.offered()){
            button(g,{10,startY,left-20,35},L"用队员 · "+shorter.label(),shorterRoute);
            startY+=43;
        }else for(const auto& offer:joint)if(offer.suggested()){
            button(g,{10,startY,left-20,35},offer.label()+(offer.gain()>0?
                   L" +"+number(offer.gain())+L" SP":L"  ›"),locate,offer.node,!offer.protectedSource);
            startY+=43;break;
        }
        const int previous=previousTree();
        if(previous>=0){
            button(g,{10,startY,left-20,35},L"‹ 返回 "+u.book.name(recent[previous].tree.nodes[0].id),resumeRecent,previous);
            startY+=48;
        }
        if(!u.trailTrial && (revisions.empty() || !changed(u))){
            const bool adding=changed(u);
            button(g,{10,startY,left-20,35},!u.pins.counts.contains(target)?L"＋ 加入规划":
                   !adding?L"管理当前规划  ›":!t.loadout().empty()?L"更新目标配招":L"查看原配招",
                   !adding?managePlan:u.pins.counts.contains(target) && t.loadout().empty()?goal:applySkills,int(target),adding);
            startY+=48;
        }
        text(g,L"我的规划",14,startY,left-75,15,white,true);
        text(g,L"全部  ›",left-61,startY+1,59,13,skyBlue,true);
        add({left-68,startY-5,64,28},allPlans);
        startY+=32;
        std::vector<Species> ids;
        if(!u.storedTrail.nodes.empty())ids.push_back(u.storedTrail.nodes.front().id);
        if(u.book.priority && u.pins.counts.contains(u.book.priority) && u.book.entries.contains(u.book.priority) &&
           !plans.savedFor(u,u.book.priority))ids.push_back(u.book.priority);
        for(auto [id,count]:u.pins.counts)if(u.book.entries.contains(id) && !plans.savedFor(u,id) && id!=u.book.priority)ids.push_back(id);
        int capacity=std::max(1,(height-startY-132)/63);
        leftMax=std::max(0,int(ids.size())-capacity);
        leftScroll=std::clamp(leftScroll,0,leftMax);
        for(int j=leftScroll;j<std::min(int(ids.size()),leftScroll+capacity);++j){
            auto id=ids[j];bool active=id==target;
            const bool pinned=plans.savedFor(u,id),tracked=u.pins.counts.contains(id);
            Box b{9,startY,left-18,55};
            if(active || inside(b,mx,my))pill(g,b,0xff23354c,active?gold:edgeBlue);
            u.art.icon(g,id,15,startY+11,32);
            text(g,u.book.name(id),52,startY+5,left-64,14,active?gold:white,true);
            auto count=u.pins.monsterSkills.contains(id)?u.pins.monsterSkills.at(id).size():0;
            std::wstring hint=pinned?L"★ 固定":u.book.priority==id?L"优先":
                u.pins.counts.at(id)>1?L"目标 ×"+number(u.pins.counts.at(id)):count?std::to_wstring(count)+L" 项配招":L"仅物种";
            text(g,hint,52,startY+29,left-101,12,pinned?gold:soft);
            add(b,tracked?goal:saved,int(id));
            if(pinned){
                add({49,startY+26,left-98,26},saved);
            }
            if(tracked){
                Box remove{left-53,startY+25,43,27};
                text(g,L"移除",left-49,startY+28,38,12,inside(remove,mx,my)?blossom:soft);
                add(remove,removePlan,int(id));
            }
            startY+=63;
        }
        if(leftMax)text(g,L"滚轮切换目标列表",15,startY,left-22,12,soft);
        if(ids.empty()){text(g,L"暂无规划",15,startY,left-23,13,soft);startY+=35;}
        if(!leftMax && !recent.empty() && startY+84<=height-116){
            bool heading=true;
            for(int i=0;i<int(recent.size()) && startY+42<=height-116;++i){
                const auto& s=recent[i];
                const auto id=s.tree.nodes.front().id;
                if(i==previous || (id==target && s.revisions.empty()))continue;
                if(heading){text(g,L"最近查看",15,startY+5,left-23,14,soft,true);startY+=34;heading=false;}
                button(g,{10,startY,left-20,34},(s.revisions.empty()?L"":L"调整 · ")+u.book.name(id),resumeRecent,i);
                startY+=42;
            }
        }
        rule(g,14,height-115,left-28);
        if(!plans.note.empty())plans.feedback(u,*this,g,8,height-104,left-16);
        else{
            text(g,u.book.activeLabel(),15,height-101,left-25,14,skyBlue,true);
            if(u.refreshWorkshop){
                text(g,L"F5   刷新牧场",15,height-74,left-22,13,skyBlue,true);
                add({10,height-80,left-20,30},refreshTeam);
            }else text(g,u.offline?L"离线快照":L"游戏同步",15,height-74,left-22,13,soft);
        }
        if(picker.returnable)button(g,{10,height-47,left-20,33},u.treeReturnLabel(),leave);
        else text(g,number(int(visible.size()))+L" / "+number(int(t.nodes.size()))+L" 个节点",15,height-45,left-24,13,soft);
        int end=left+view.w;
        if(tasksOpen){
            text(g,view.w<680?L"当前任务":L"当前任务  ·  "+u.book.name(target),left+15,72,view.w-364,17,white,true);
            if(!u.trailTrial && !u.trailPath.empty() && !u.reserveLoadError){
                if(!planWork.trainable.empty())
                    button(g,{end-344,70,120,31},L"加入代练 "+number(int(planWork.trainable.size()))+L" 只",queueTraining);
                button(g,{end-216,70,95,31},L"查看代练",viewTraining);
            }
            button(g,{end-113,70,99,31},L"回到合成树",showTasks);
        }else{
            if(!traceKey.empty()){
                button(g,{left+14,70,std::min(246,view.w-368),31},L"追踪  "+traceKey+L"   ×",endTrace,0,true);
                button(g,{end-350,70,96,31},L"技能规划",skillPlan,0,page.tab==10);
                button(g,{end-245,70,80,31},L"看全树",fit);
            }else{
                button(g,{left+14,70,80,31},L"回到目标",root);
                button(g,{left+101,70,79,31},L"看全树",fit);
                button(g,{left+187,70,78,31},L"定位选中",locate,t.focus);
                button(g,{left+272,70,96,31},L"技能规划",skillPlan,0,page.tab==10);
                if(view.w>700)text(g,L"拖动画布  ·  滚轮缩放",left+382,76,view.w-545,13,soft);
            }
            button(g,{end-150,70,35,31},L"−",minus);
            text(g,number(int(std::lround(scale*100)))+L"%",end-104,76,56,14,soft,true);
            button(g,{end-50,70,35,31},L"+",plus);
        }
        rule(g,left,view.y-1,view.w);
        rule(g,left,height-73,view.w);
        int next=t.nextIndex(states);
        bool finalStep=!t.anchor && states[0].ready;
        const bool repair=!t.focus && !tasksOpen && shorter.offered() && StockRoute::needsRepair(planWork.cost,states);
        const bool nextPoints=!repair && !finalStep && !tasksOpen && planWork.budgets.contains(next) &&
                              states[next].action.starts_with(L"差 ");
        if(repair)button(g,{left+14,height-58,88,40},L"比较材料",shorterRoute,0,true);
        else if(nextPoints)button(g,{left+14,height-58,88,40},L"看加点",skillPlan,0,true);
        else button(g,{left+14,height-58,88,40},planWork.achieved?L"看目标":L"下一步  ›",locate,next,true);
        auto nextLabel=repair?L"现有队员可补齐这条路线":finalStep?planWork.progress:t.nextStep(u.book,states);
        const bool pairing=!repair && !finalStep && next>=0 && next<int(states.size()) && states[next].materials;
        if(pairing){
            auto label=TrailWork::pairing(u.book,t,states,next,false);
            if(!label.empty())nextLabel=std::move(label);
        }
        if(nextPoints)nextLabel=planWork.unknownSp?L"核对亲本 SP":planWork.earn?
            L"亲本还需练 "+number(planWork.earn)+L" SP":L"亲本余点足够，可以加点";
        text(g,nextLabel,left+114,height-63,view.w-252,16,white,true);
        button(g,{end-131,height-58,118,40},tasksOpen?L"收起任务  ↓":L"全部任务 "+number(int(planWork.tasks.size()))+L"  ↑",
               showTasks,0,tasksOpen);
        bool unchecked=std::any_of(states.begin(),states.end(),[](const auto& s){return s.unverified || s.invalid;});
        std::wstring note=u.trailError?L"固定路线读写失败":u.wishSaveError?L"追踪目标保存失败":
            !progressNotice.empty()?progressNotice:
            repair?L"先预览个体和继承点数，原路线不变":
            pairing && next && access.breeding && !access.estimated?L"用于 "+TrailWork::purpose(u.book,t,next):
            !revisions.empty()?L"调整预览 · 保存配招或固定路线后才会写入":
            proposal?L"推荐配招预览 · 追踪后可在规划中查看":
            t.limited?L"路线过长，仅显示部分材料":u.trailTrial?L"试算会借用其他目标的材料，忽略指定配方":
            unchecked?L"有配方或技能来源待核对，请先检查路线":access.estimated?L"地点仅供预览，请先设置游戏进度":
            !access.breeding?L"配种解锁状态待确认":u.trailFixed?L"已固定 · 路线顺序锁定":L"预览 · 点击节点查看图鉴和继承条件";
        text(g,note,left+114,height-34,view.w-252,13,soft);
        inspector(u,g,width,height,states,access);
        if(partyPanel){partyPanel->paint(u,*this,g,width,height);return;}
        if(plans.managing)plans.paint(u,*this,g,width,height);
        if(pendingEdit)compare(u,g,width,height);
        if(progressPanel)progressPanel->paint(*this,g,width,height);
        if(page.scroll>scrollMax){page.scroll=scrollMax;if(window)InvalidateRect(window,nullptr,FALSE);}
    }
    void showFilter(){
        if(!finder)return;
        if(lineup.visible){ShowWindow(finder,SW_HIDE);return;}
        restoringFinder=true;
        SendMessageW(finder,0x1501,TRUE,reinterpret_cast<LPARAM>(L"搜怪物名、图鉴编号、技能或地点"));
        SetWindowTextW(finder,picker.query.c_str());
        restoringFinder=false;
        if(picker.group==TrailPicker::team){ShowWindow(finder,SW_HIDE);SetFocus(window);}
    }
    template<class UI>
    void findTarget(UI& u,Species seed=0,int group=TrailPicker::all){
        if(pendingEdit || progressPanel || partyPanel)return;
        lineup.visible=lineup.returnHere=false;
        picker.teams.edit=picker.teams.spend=picker.teams.growth=-1;picker.teams.forge={};
        picker.teams.shopping=picker.teams.presets=picker.teams.benefits=false;
        tasksOpen=false;
        picker.start(seed,group);leftScroll=wheel=0;links.clear();mx=my=-1;
        picker.fromJournal=!u.trailView;
        if(filter)ShowWindow(filter,SW_HIDE);
        showFilter();
        u.trailView=true;
        present(u,false);
    }
    void closePicker(){
        lineup.visible=false;
        picker.active=false;leftScroll=wheel=0;links.clear();mx=my=-1;
        if(finder)ShowWindow(finder,SW_HIDE);
        if(window){SetFocus(window);InvalidateRect(window,nullptr,FALSE);}
    }
    template<class UI>
    void buildAction(UI& u,const Link& l){
        auto& team=picker.teams;
        int i=l.index,row=picker.row;
        if(picker.group!=TrailPicker::team || !team.stage || !team.prepared || unsigned(row)>3)return;
        auto& slot=team.draft.slots[row];
        team.note.clear();
        switch(l.cmd){
        case buildRow:
            if(unsigned(i)<4){picker.row=i;team.part=team.focusPart(i);team.stepOffset=0;}
            break;
        case buildPart:team.editing=true;team.part=std::clamp(i,0,3);break;
        case buildEditing:
            team.editing=i!=0;team.stepsView=team.benefits=false;break;
        case buildPreset:
            if(i==-2){team.presets=true;team.scheme=team.arch;team.schemeTier=team.tier;}
            else if(i<0)team.presets=false;
            else if(i<4)team.scheme=i;
            else if(i<8)team.schemeTier=i-4;
            else if(i==8 && team.presets){
                team.resetPreset(team.scheme,team.schemeTier,u.art);
                team.editing=team.stepsView=false;team.suggestFirst=true;picker.restart();
            }
            break;
        case buildBenefits:team.benefits=i!=0;break;
        case buildStepPage:
            team.stepOffset=std::max(0,team.stepOffset+team.stepCapacity*std::clamp(i,-1,1));break;
        case buildDo:{
            if(picker.dirty || u.reserveLoadError || u.book.waitingForSave || team.road.row!=row ||
               team.road.revision!=u.book.revision || team.road.pin!=pinRevision ||
               unsigned(i)>=team.road.steps.size()){
                picker.dirty=true;team.note=L"进度已更新，请重新核对这一步";break;
            }
            auto step=team.road.steps[i];
            if(!l.key.empty() && step.title!=l.key){team.note=L"清单已变化，请重新选择";break;}
            if(step.source>=0){
                team.part=step.source+1;
                team.forge.start(slot.trees[step.source]);team.refreshForge(u.book,u.art,row);
                break;
            }
            if(step.points>=0){
                team.part=step.points+1;
                if(team.progress.members[row].paid[step.points]>=0)team.spend=step.points;
                else{team.editing=true;team.stepsView=false;team.note=L"核对牧场中这只个体的已投 SP";}
                break;
            }
            team.open(u,row,4,step.node);
            if(!picker.active){
                picker.returnable=true;
                if(step.kind==TrailWork::hunt)page.tab=4;
            }
            break;
        }
        case buildNext:case supplyItem:{
            if(l.cmd==buildNext)i=team.supplies.first;
            if(picker.dirty || unsigned(i)>=16)break;
            if(i>=12){team.shopping=false;picker.row=i-12;team.part=0;break;}
            picker.row=i/3;team.part=i%3+1;
            const auto& task=team.supplies.rows[picker.row][i%3];
            const auto& m=team.progress.members[picker.row];
            if(m.paid[i%3]>=0)team.spend=i%3;
            else if(l.cmd==buildNext && !m.uid && !task.supplied()){team.part=0;}
            else{
                team.forge.start(task.chain.front());
                if(task.chain.size()>1)team.forge.path.assign(task.chain.begin(),task.chain.end()-1);
                team.refreshForge(u.book,u.art,picker.row);
            }
            break;
        }
        case buildSupply:team.shopping=i>=0;break;
        case buildQueue:if(!picker.dirty)team.queue(u,row);break;
        case buildPoints:
            team.spend=i>=0 && i<3 && team.progress.members[row].paid[i]>=0?i:-1;
            if(team.spend>=0)team.part=team.spend+1;
            break;
        case buildStep:
            team.spend=-1;team.shopping=false;
            for(int step=1;step<=12;++step){
                int idx=(row*3+std::clamp(i,0,2)+step)%12;
                int j=idx/3,k=idx%3;
                auto& unit=team.progress.members[j];
                if(unit.paid[k]<team.draft.slots[j].threshold(k)){
                    picker.row=j;team.part=unit.uid?k+1:0;break;
                }
            }
            break;
        case buildSource:
            team.spend=-1;
            if(i>=1 && i<=3)team.part=i;
            if(unsigned(team.part-1)<3){
                team.forge.start(slot.trees[team.part-1]);team.refreshForge(u.book,u.art,row);
            }
            break;
        case forgeBack:
            if(i)team.forge={};
            else{team.forge.back();team.refreshForge(u.book,u.art,row);}
            break;
        case forgePage:{
            auto& f=team.forge;
            f.cursor=std::clamp(f.cursor+std::clamp(i,-1,1)*f.capacity,0,std::max(0,f.count()-1));break;
        }
        case forgePick:case forgeTrain:{
            auto& f=team.forge;
            if(!f.active() || picker.dirty || unsigned(i)>=unsigned(f.count()))return;
            f.cursor=i;
            if(f.page.inputs.empty()){
                if(l.cmd==forgePick && !u.reserveLoadError && (l.key.empty() || l.key==u.book.name(f.page.owners[i]))){
                    team.ingredient(u,row,i);
                    if(!picker.active)picker.returnable=true;
                }
            }else if(l.cmd==forgePick){
                if(l.key.empty() || f.page.inputs[i].key==l.key){f.enter(i);team.refreshForge(u.book,u.art,row);}
            }else{
                auto entry=f.page.inputs[i];
                team.refreshForge(u.book,u.art,row);
                if(entry.train() && unsigned(i)<f.page.inputs.size() && entry.first==f.page.inputs[i].first &&
                   f.page.inputs[i].train() && u.book.findUnit(entry.first))
                    team.queuePoints(u,entry.first,u.book.findUnit(entry.first)->species,entry.key,entry.need,f.page.key);
            }
            break;
        }
        case buildRoute:
            if(u.reserveLoadError || picker.dirty)return;
            team.benefits=false;
            team.open(u,row,i);
            if(!picker.active)picker.returnable=true;
            break;
        case buildSize:
            team.rememberDraft();slot.size=3-slot.size;picker.dirty=true;
            team.note=L"体型预览 · "+team.draft.formation()+L"，按位置优先排满主力";
            break;
        case buildGrowth:
            team.growth=i==4?(slot.tier<3?slot.tier+1:std::min(2,StageGuide::detectStage(u.trailSettings()))):std::clamp(i,-1,3);
            break;
        case buildApply:
            if(unsigned(team.growth)<4){
                auto next=TeamBuild::preset(team.arch,team.growth,row,u.art);next.size=slot.size;
                if(!i){next.trees=slot.trees;next.move=slot.move;next.sp=slot.sp;next.extra=slot.extra;}
                if(next!=slot)team.rememberDraft();
                slot=std::move(next);team.growth=-1;team.part=0;
                team.note=L"仅调整了这一个位置的预览，保存后生效";picker.dirty=true;
            }
            break;
        case buildUndo:team.undoDraft();picker.dirty=true;break;
        case buildEdit:
            team.edit=std::clamp(i,-1,6);team.query.clear();team.cursor=team.ranking=0;
            if(team.edit>=0){
                team.catalogue(u,row);
                if(finder){restoringFinder=true;SetWindowTextW(finder,L"");restoringFinder=false;}
            }
            break;
        case buildFilter:
            if(unsigned(team.edit)<4){
                team.ranking=std::clamp(i,0,4);team.cursor=0;team.catalogue(u,row);
            }
            break;
        case buildPage:team.cursor=std::clamp(team.cursor+std::clamp(i,-1,1)*team.capacity,0,std::max(0,int(team.choices.size())-1));break;
        case buildSelect:
            if(unsigned(i)<team.choices.size() && (l.key.empty() || team.choices[i].key==l.key)){
                team.select(row,i,u.art);picker.dirty=true;
            }
            break;
        case buildRestore:
            if(u.journey.saved){team.rememberDraft();team.use(*u.journey.saved);team.suggestFirst=true;picker.dirty=true;}
            break;
        case buildCommit:{
            auto& journey=u.journey;
            if(journey.bad || unsigned(i)>2)return;
            auto target=i==2?journey.previous:i==1?std::optional<TeamBuild>{}:std::optional{team.draft};
            if(journey.commit(u.book,u.art,u.teamFolder(),target,i==2) && target){
                team.use(*target);team.suggestFirst=true;picker.dirty=true;
            }
            team.note=journey.notice;
            break;
        }
        default:break;
        }
        if(team.edit<0 && finder && IsWindowVisible(finder)){ShowWindow(finder,SW_HIDE);SetFocus(window);showFilter();}
        links.clear();mx=my=-1;
        if(window){
            InvalidateRect(window,nullptr,FALSE);
            if(l.cmd==buildEdit && team.edit>=0 && finder){UpdateWindow(window);SetFocus(finder);}
        }
    }
    template<class UI>
    void invoke(UI& u,Link l){
        auto& t=u.itinerary;
        int i=l.index;
        if(l.cmd==journal && picker.active && lineup.visible && !progressPanel){
            lineup.handle(u,*this,i);
            links.clear();mx=my=-1;
            if(window)InvalidateRect(window,nullptr,FALSE);
            return;
        }
        if(l.cmd==returnResults && lineup.returnHere){
            u.act(UI::lineupPlans);return;
        }
        if(partyPanel || (l.cmd==myParty && !plans.managing && !pendingEdit && !progressPanel)){
            if(!partyPanel){
                partyPanel.emplace(u);
                if(filter)ShowWindow(filter,SW_HIDE);
                if(finder)ShowWindow(finder,SW_HIDE);
                if(window)SetFocus(window);
            }else if(l.cmd==cancelParty || l.cmd==back)partyPanel.reset();
            else if(partyPanel->matches(u)){
                auto& panel=*partyPanel;
                if(l.cmd==partyMode)panel.byMember=i && panel.roster.hasUnknown();
                if(!panel.file.empty() && !u.reserveLoadError){
                    if(l.cmd==partyToggle)panel.toggle(u.book,i);
                    if(l.cmd==partyDefault){panel.draft={};panel.error.clear();}
                    if(l.cmd==applyParty){
                        if(!panel.draft.save(panel.file))panel.error=L"保存失败，原设置未修改。请检查目录后重试。";
                        else{
                            bool edited=u.book.partyPolicy!=panel.draft || u.book.partyPolicyError;
                            u.book.partyPolicy=std::move(panel.draft);u.book.partyPolicyError=false;
                            partyPanel.reset();
                            if(edited){
                                u.book.applyPartyPolicy();u.book.dirty=true;u.populate();
                                // Recompute an automatic preview, never replace a pinned route,
                                // team proposal, active draft or explicit manual edit.
                                if(!t.nodes.empty() && !u.trailFixed && !u.trailTrial && !proposal && !alternative &&
                                   t.upstream.empty() && t.aim.full.empty() && revisions.empty() && sameBuild(u,t) &&
                                   (page.tab<5 || page.tab==10) && page.talent.empty() && !page.other && traceKey.empty() && !tasksOpen){
                                    const bool overview=page.tab==10;
                                    u.makeTrail(t.nodes.front().id);
                                    resetView=true;page={};history.clear();
                                    if(overview)page.tab=10;
                                }
                                checks.clear();picker.invalidate();
                                progressNotice=L"队伍保护已更新";
                            }
                        }
                    }
                }
            }
            links.clear();wheel=0;mx=my=-1;
            if(window)InvalidateRect(window,nullptr,FALSE);
            return;
        }
        if(!pendingEdit && !progressPanel && (plans.managing || (l.cmd>=managePlan && l.cmd<=allPlans))){
            if(l.cmd==allPlans && !plans.managing){findTarget(u,0,TrailPicker::tracked);return;}
            if(l.cmd==back || l.cmd==dismissPlan){
                if(!plans.managing)plans.note.clear();
                plans.managing=0;
            }else if(l.cmd==undoPlan)plans.change(u,*this,UI::undoWish,0);
            else if(l.cmd==planMore || l.cmd==planLess || l.cmd==planPriority){
                if(plans.managing)plans.change(u,*this,l.cmd==planMore?UI::inc:l.cmd==planLess?UI::dec:UI::prioritize,plans.managing);
            }else if(i>0 && u.pins.counts.contains(Species(i))){
                if(l.cmd==managePlan || (l.cmd==removePlan && !plans.managing && plans.savedFor(u,Species(i)))){
                    plans.managing=Species(i);
                    if(finder)ShowWindow(finder,SW_HIDE);
                    if(filter)ShowWindow(filter,SW_HIDE);
                    if(window)SetFocus(window);
                }else if(l.cmd==removeBoth || l.cmd==removePlan)plans.change(u,*this,UI::remove,Species(i),l.cmd==removeBoth);
            }
            links.clear();if(window)InvalidateRect(window,nullptr,FALSE);return;
        }
        if(pendingEdit){
            if(l.cmd==discardPreview || l.cmd==back){
                page=std::move(pendingEdit->previous);pendingEdit.reset();
            }else if(l.cmd==applyPreview && pendingEdit->barrier.empty()){
                refreshReview(u);
                if(pendingEdit->barrier.empty()){
                    const bool returnToSkills=pendingEdit->early || pendingEdit->previous.tab==10 ||
                                              !pendingEdit->previous.partnerSkill.empty();
                    remember(t,u.trailFixed);
                    adopt(t,*pendingEdit);
                    u.trailFixed=false;pendingEdit.reset();alternative=true;noMatch=false;
                    checks.clear();page={};history.clear();traceKey.clear();
                    if(returnToSkills){page.tab=10;t.focus=0;}
                    term.clear();message=L"已应用到预览，可撤销";
                    if(filter)SetWindowTextW(filter,L"");
                }
            }
            links.clear();if(window)InvalidateRect(window,nullptr,FALSE);
            return;
        }
        if(progressPanel || l.cmd==progress){
            if(!progressPanel){
                progressNotice.clear();
                auto& p=progressPanel.emplace(u.trailSettings());
                if(!picker.active && !t.nodes.empty() && page.tab==4){
                    auto id=page.other?page.other:t.nodes[t.focus].id;
                    auto it=checkedAccess.hints.find(id);
                    if(it!=checkedAccess.hints.end())for(int r=0;r<6;++r)
                        if(it->second.place.starts_with(Exploration::regions[r]))p.region=r;
                }
                if(filter)ShowWindow(filter,SW_HIDE);
                if(finder)ShowWindow(finder,SW_HIDE);
                if(window)SetFocus(window);
            }else if(l.cmd==applyProgress){
                auto& live=u.trailSettings();
                auto& draft=progressPanel->draft;
                // Never apply edits made before a slot or game save changed.
                if(live.save!=draft.save || live.slot!=draft.slot || live.file!=draft.file){
                    progressPanel.reset();message=L"存档已切换，未应用旧进度";
                }else{
                    const bool changedSettings=live.manual!=draft.manual || live.open!=draft.open ||
                        live.breeding!=draft.breeding || live.logCleared!=draft.logCleared || live.limit!=draft.limit;
                    if(changedSettings && !draft.file.empty())draft.persist();
                    if(changedSettings && draft.error)progressPanel->failed=true;
                    else{
                        live=std::move(draft);progressPanel.reset();
                        if(!picker.active){
                            progressNotice=live.file.empty()?L"本次已应用":L"进度已更新";
                            progressNotice+=live.manual?L" · "+number(int(live.open.size()))+L" 个地点":L" · 地点仅供预览";
                            progressNotice+=L" · "+std::wstring(Exploration::times[live.time])+L" · 路线保留";
                        }
                        if(&live==&u.exploration){
                            if(!live.limit)u.squad.withCatch=false;
                            if(changedSettings)u.previewG=false;
                            if(!live.breeding && !u.previewG && (u.advisor.filter==2 || u.advisor.filter==3))u.advisor.filter=0;
                        }
                        checks.clear();picker.invalidate();
                    }
                }
            }else if(l.cmd==cancelProgress || l.cmd==back)progressPanel.reset();
            else progressPanel->change<TrailDesk>(l.cmd,i);
            links.clear();wheel=0;mx=my=-1;
            if(window)InvalidateRect(window,nullptr,FALSE);
            return;
        }
        progressNotice.clear();
        if(l.cmd==refreshTeam){
            if(!u.refreshWorkshop || (picker.active && picker.group!=TrailPicker::team))return;
            const bool ok=u.refreshWorkshop();
            u.refreshTeamFile(GetTickCount64(),true);
            auto info=!ok?L"当前档案的快照暂不可用，保留原进度":
                GetTickCount64()<u.journey.until?u.journey.event:L"已重新读取牧场 · "+u.stockStamp;
            if(picker.active)picker.teams.note=info;
            else progressNotice=info;
            picker.invalidate();checks.clear();links.clear();
            if(window)InvalidateRect(window,nullptr,FALSE);
            return;
        }
        if(tasksOpen && l.cmd==back)l.cmd=showTasks;
        if(l.cmd==browseRanch || l.cmd==browseTeam){
            findTarget(u,0,l.cmd==browseRanch?TrailPicker::ranch:TrailPicker::team);return;
        }
        if(l.cmd==browse || (l.cmd==fromMaterial && !picker.active)){findTarget(u,Species(i));return;}
        if(l.cmd==returnResults){
            picker.active=true;picker.fromJournal=true;leftScroll=wheel=0;links.clear();mx=my=-1;
            if(filter)ShowWindow(filter,SW_HIDE);
            showFilter();
            u.trailView=true;present(u,false);return;
        }
        if(picker.active){
            if(picker.group==TrailPicker::team && (l.cmd==back || l.cmd==cancelBrowse)){
                if(picker.teams.presets){buildAction(u,{{},buildPreset,-1,{}});return;}
                if(picker.teams.benefits){buildAction(u,{{},buildBenefits,0,{}});return;}
                if(picker.teams.editing && picker.teams.growth<0 && picker.teams.spend<0 &&
                   !picker.teams.forge.active() && !picker.teams.shopping && picker.teams.edit<0){
                    buildAction(u,{{},buildEditing,0,{}});return;
                }
            }
            if(picker.group==TrailPicker::team && picker.teams.growth>=0 && (l.cmd==back || l.cmd==cancelBrowse)){
                buildAction(u,{{},buildGrowth,-1,{}});return;
            }
            if(picker.group==TrailPicker::team && picker.teams.spend>=0 && (l.cmd==back || l.cmd==cancelBrowse)){
                buildAction(u,{{},buildPoints,-1,{}});return;
            }
            if(picker.group==TrailPicker::team && picker.teams.forge.active() && (l.cmd==back || l.cmd==cancelBrowse)){
                buildAction(u,{{},forgeBack,0,{}});return;
            }
            if(picker.group==TrailPicker::team && picker.teams.shopping && (l.cmd==back || l.cmd==cancelBrowse)){
                buildAction(u,{{},buildSupply,-1,{}});return;
            }
            if(l.cmd==buildTrainer || l.cmd==ranchAdvice){
                u.act(UI::treeManageTeam);
                u.act(l.cmd==buildTrainer?UI::trainToggle:UI::advisorSingle);
                return;
            }
            if(l.cmd>=buildRow && l.cmd<buildTrainer){buildAction(u,l);return;}
            if(picker.stockFilter && (l.cmd==cancelBrowse || l.cmd==back ||
                                      (l.cmd==pickGroup && i==TrailPicker::ranch))){
                auto last=std::move(*picker.stockFilter);
                picker.lastMaterial=0;picker.lastStock.reset();picker.filters[TrailPicker::upgrades]={};
                picker.chooseGroup(TrailPicker::ranch);
                picker.query=std::move(last.query);picker.rank=last.rank;
                showFilter();
                picker.row=last.row;links.clear();
                if(window)InvalidateRect(window,nullptr,FALSE);
                return;
            }
            switch(l.cmd){
            case manageRanch:u.act(UI::treeManageRanch,Species(i));return;
            case freeOnly:picker.onlyFree=!picker.onlyFree;picker.restart();break;
            case checkStock:{
                auto pos=std::find(picker.results.begin(),picker.results.end(),Species(i));
                if(pos!=picker.results.end())picker.row=int(pos-picker.results.begin());
                break;
            }
            case manageTeam:u.act(UI::treeManageTeam);return;
            case teamMode:{
                auto& team=picker.teams;
                if(team.stage && unsigned(picker.row)<4)team.previousRow=picker.row;
                const bool reuse=team.stage && (i==1 || i==3);
                team.stage=i==1 || i==3;team.testing=i==2;team.stepsView=i==3;team.editing=false;
                team.note.clear();if(!reuse)picker.dirty=true;
                picker.row=team.stage?team.previousRow:0;
                break;
            }
            case testRole:case testLock:case testOption:case testTrain:case testUse:{
                auto& match=picker.teams;
                if(picker.group!=TrailPicker::team || !match.testing || picker.dirty)return;
                auto& tactics=match.tactics;match.note.clear();
                if(l.cmd==testRole){
                    tactics.topic=std::clamp(i,0,int(TeamTactics::count)-1);picker.restart();
                }else if(l.cmd==testLock){
                    if(i<0)tactics.locks.clear();
                    else if(unsigned(i)<tactics.main.size()){
                        auto id=tactics.main[i].id;
                        if(auto v=u.book.findUnit(id);v && !tactics.locks.erase(id))tactics.locks[id]=v->species;
                    }
                    picker.restart();
                }else if(l.cmd==testOption){
                    tactics.selected=std::clamp(tactics.selected+i,0,std::max(0,int(tactics.choices.size())-1));
                }else if(l.cmd==testTrain){
                    if(auto o=tactics.active();o && o->earn && !o->unknown)
                        match.queuePoints(u,o->id,o->species,o->tree,o->goal,o->move);
                }else if(auto next=tactics.withBodies(match.draft,u.book,u.art,i!=0)){
                    match.rememberDraft();match.use(*next);
                    match.stage=match.suggestFirst=true;match.testing=match.stepsView=match.editing=false;
                    match.note=L"底板已带入预览，保留目标配招。可撤销调整。";picker.restart();
                }else match.note=L"当前队伍不能直接套用，请核对体型和人数";
                break;
            }
            case teamStyle:case teamTier:
                picker.teams.resetPreset(l.cmd==teamStyle?i:picker.teams.arch,l.cmd==teamTier?i:picker.teams.tier,u.art);
                picker.teams.suggestFirst=true;picker.teams.stepsView=picker.teams.editing=false;picker.restart();break;
            case teamScene:case teamBudget:case teamHunt:
                if(l.cmd==teamScene)u.squad.scene=std::clamp(i,0,2);
                if(l.cmd==teamBudget)u.squad.budget=std::clamp(i,0,2);
                if(l.cmd==teamHunt)u.squad.withCatch=!u.squad.withCatch;
                u.squad.row=-1;u.squad.viewing=false;picker.restart();break;
            case pickMember:{
                if(picker.group!=TrailPicker::team || picker.dirty || i<0 || i>=int(picker.teams.members.size()))return;
                auto member=picker.teams.members[i];picker.row=i;
                if(picker.teams.stage){
                    buildAction(u,{{},buildRoute,picker.teams.tier<3?1:4,{}});return;
                }
                u.launchRecommendation(member.id,member.skills,false,member.build,member.primary,
                                       picker.teams.stage && picker.teams.tier<3);
                picker.returnable=true;return;
            }
            case cancelBrowse:case back:case leave:
                if(lineup.returnHere){u.act(UI::lineupHome);return;}
                if(t.nodes.empty() || picker.fromJournal)u.act(UI::trailReturn);
                else closePicker();
                return;
            case resumeCurrent:if(!t.nodes.empty())closePicker();return;
            case fromMaterial:{
                auto match=std::find(picker.results.begin(),picker.results.end(),Species(i));
                if(picker.group!=TrailPicker::ranch || match==picker.results.end())return;
                picker.remember();
                picker.stockFilter=TrailPicker::StockFilter{picker.query,picker.rank,int(match-picker.results.begin())};
                picker.material=Species(i);picker.query.clear();picker.invalidate();picker.chooseGroup(TrailPicker::upgrades);
                showFilter();
                break;
            }
            case pickGroup:
                picker.switchTo(i);showFilter();leftScroll=wheel=0;mx=my=-1;break;
            case pickRank:picker.rank=std::clamp(i,0,9);picker.restart();break;
            case pickPage:picker.turn(i);break;
            case clearSeed:picker.material=0;picker.invalidate();picker.restart();break;
            case clearFind:
                if(picker.group==TrailPicker::ranch)picker.onlyFree=false;
                if(i==1)picker.chooseGroup(TrailPicker::all);
                if(i==2){picker.material=0;picker.invalidate();}
                picker.query.clear();picker.rank=0;picker.restart();
                if(finder){SetWindowTextW(finder,L"");SetFocus(finder);}
                break;
            case resumeRecent:resume(u,i);return;
            case saved:u.act(UI::trailSaved);return;
            case pickTarget:{
                picker.refresh(u);
                auto id=Species(i);
                if(std::find(picker.results.begin(),picker.results.end(),id)==picker.results.end())return;
                picker.row=int(std::find(picker.results.begin(),picker.results.end(),id)-picker.results.begin());
                if(picker.group==TrailPicker::upgrades && picker.pathIndex.contains(id)){
                    const auto& path=picker.paths[picker.pathIndex.at(id)];
                    if(!u.trailTrial && t.samePlan(path))closePicker();
                    else u.startTrail(path,false,false);
                }else if(!t.nodes.empty() && t.nodes[0].id==id && picker.group!=TrailPicker::tracked){
                    closePicker();
                }else u.act(UI::trailOpen,id);
                picker.returnable=true;
                return;
            }
            default:return;
            }
            links.clear();if(window)InvalidateRect(window,nullptr,FALSE);
            return;
        }
        if(t.nodes.empty())return;
        message.clear();
        switch(l.cmd){
        case showTasks:
            tasksOpen=!tasksOpen;taskOffset=0;taskKind=-1;
            if(tasksOpen && page.tab>=5){page={};history.clear();}
            break;
        case taskFilter:tasksOpen=true;taskKind=i;taskOffset=0;break;
        case taskPage:taskOffset=std::max(0,taskOffset+i*taskCapacity);break;
        case viewTraining:
            u.act(UI::treeManageTeam);u.act(UI::trainToggle);return;
        case queueTraining:{
            if((!tasksOpen && page.tab!=10) || u.trailTrial || u.trailPath.empty() || u.reserveLoadError || u.book.waitingForSave)break;
            if(checks.empty() || checkedRevision!=u.book.revision){message=L"牧场刚更新，请重新核对任务";break;}
            u.syncAdvisor();
            auto& tr=u.trainer;
            tr.sync(u.advisor,u.book,u.art,u.pins,u.directory);
            if(!tr.initialized || tr.error || tr.file.empty()){message=L"代练档案不可用，未写入";break;}
            auto previous=tr.manualTrainees;
            for(auto& [uid,item]:planWork.trainable){
                auto unit=u.book.findUnit(uid);
                if(!unit || !unit->synced || unit->species!=item.id || tr.manualTrainees.size()>=TrainingPlanner::capacity ||
                   std::find(tr.lockedCarries.begin(),tr.lockedCarries.end(),uid)!=tr.lockedCarries.end() ||
                   std::any_of(tr.manualTrainees.begin(),tr.manualTrainees.end(),[&](auto& g){return g.uid==uid;}))continue;
                auto& goalItem=tr.manualTrainees.emplace_back();
                goalItem.uid=uid;goalItem.species=item.id;goalItem.manual=true;
                goalItem.kind=item.tree.empty()?TraineeGoal::goalLevel:TraineeGoal::goalSp;
                goalItem.skillTree=item.tree;goalItem.targetValue=item.value;
                goalItem.extra=item.extra;goalItem.minimumLevel=item.minimumLevel;
                goalItem.sourceNote=L"合成树 · "+u.book.name(t.nodes.front().id);
            }
            int count=int(tr.manualTrainees.size()-previous.size());
            if(count){
                tr.persist();
                if(tr.error){tr.manualTrainees=std::move(previous);message=L"代练写入失败，原队列未变";break;}
                tr.alertDismissed=false;
                tr.sync(u.advisor,u.book,u.art,u.pins,u.directory);
                message=L"已加入代练 "+number(count)+L" 只，原有目标保留";
            }else message=L"已有目标、带队锁定或队列已满";
            break;
        }
        case openTask:{
            if(i<0 || i>=int(planWork.tasks.size()))break;
            auto task=planWork.tasks[i];tasksOpen=false;traceKey.clear();
            invoke(u,{{},locate,task.node,{}});
            if(task.kind==TrailWork::hunt)page.tab=4;
            break;
        }
        case aimMenu:case seeUnits:case openCatch:
            if(l.cmd==aimMenu && u.trailTrial)break;
            tasksOpen=false;
            if(l.cmd==openCatch && i>=0 && i<int(t.nodes.size()) && t.focus!=i)
                invoke(u,{{},selectNode,i,{}});
            if(history.size()>=48)history.erase(history.begin());
            history.push_back(page);page={};page.tab=l.cmd==aimMenu?7:l.cmd==seeUnits?8:4;
            break;
        case changeDepth:case chooseStep:
            if(!u.trailTrial){
                if(l.cmd==chooseStep)setDepth(u,Trail::practical,l.key,i);
                else if(i>=0 && i<=Trail::complete)setDepth(u,Trail::Depth(i));
            }
            break;
        case earlyUpgrade:{
            if(u.trailTrial || !earlier || checks.empty() || checkedRevision!=u.book.revision)break;
            review(u,*earlier,L"提前进化  ·  双亲分摊 SP");
            if(pendingEdit){pendingEdit->early=true;refreshReview(u);}
            return;
        }
        case shorterRoute:{
            if(u.trailTrial || !shorter.offered() || checks.empty() || !revisions.empty() ||
               checkedRevision!=u.book.revision ||
               shorter.route.nodes[0].id!=t.nodes[0].id)break;
            review(u,shorter.route,L"用现有个体  ·  "+shorter.label());
            if(pendingEdit){pendingEdit->fromStock=true;refreshReview(u);}
            return;
        }
        case releaseUnit:{
            if(u.trailTrial || i<0 || i>=int(t.nodes.size()) || i!=t.focus || !t.nodes[i].specified())break;
            auto next=t;auto& node=next.nodes[i];node.preferred=0;
            node.note=node.end==i+1?L"使用牧场个体":next.nodes[i+1].id==node.id?L"技能配种 · 选回亲本":L"配种";
            review(u,std::move(next),L"恢复自动选材  ·  "+u.book.name(t.nodes[i].id),i);
            return;
        }
        case selectPair:{
            if(u.trailTrial || !u.frozen || i<0 || i>=int(t.nodes.size()))break;
            const auto current=t.check(u.book,*u.frozen,u.pins,u.trailAccess(),&u.art.skillCtx);
            if(!current[i].choosePair){checks.clear();message=L"亲本已变化，请重新核对";break;}
            auto a=i+1,b=t.nodes[a].end;
            if(l.key!=std::to_wstring(current[a].source())+L"/"+std::to_wstring(current[b].source())){
                checks.clear();message=L"亲本已变化，请重新核对";break;
            }
            auto next=t;next.focus=i;
            for(int j:{a,b})if(auto unit=u.book.findUnit(current[j].source()))next.nodes[j].choose(*unit);
            review(u,std::move(next),L"用现有双亲配 "+u.book.name(t.nodes[i].id),i);
            if(pendingEdit){
                pendingEdit->consent={{a,current[a].source()},{b,current[b].source()}};
                refreshReview(u);
            }
            return;
        }
        case selectHeld:case replaceHeld:{
            if(u.trailTrial || !u.frozen || i<=0 || i>=int(t.nodes.size()))break;
            const auto current=t.check(u.book,*u.frozen,u.pins,u.trailAccess(),&u.art.skillCtx);
            if(l.cmd==selectHeld && current[i].candidate && std::to_wstring(current[i].candidate)==l.key){
                material(u,{{},pickUnit,int(current[i].candidate),{}},i);
                return;
            }
            if(l.cmd==replaceHeld){
                const auto replacements=StockShortcut::find(t,u.book,*u.frozen,u.pins,u.art.skillCtx,current);
                auto it=replacements.find(i);
                if(it!=replacements.end() && std::to_wstring(it->second.uid)==l.key){
                    auto next=t;auto& o=it->second;
                    if(!next.replaceBranch(i,o.branch()))break;
                    auto title=o.species==t.nodes[i].id?L"用 "+u.book.name(o.species)+L" #"+number(o.uid)+L" 直传":
                        L"用 "+u.book.name(o.species)+L" 替换 "+u.book.name(t.nodes[i].id);
                    review(u,std::move(next),title,i);
                    return;
                }
            }
            checks.clear();message=L"牧场个体已变化，请重新选择";break;
        }
        case protectUnit:case pickUnit:case useCatch:
            if(!u.trailTrial)material(u,l);
            break;
        case endTrace:traceKey.clear();break;
        case highlight:
            if(!l.key.empty()){
                traceKey=l.key;traceFrom=i;
                if(traceFrom>=0 && traceFrom<int(t.nodes.size())){
                    for(auto idx:t.trace(checks,traceFrom,traceKey))t.nodes[idx].folded=false;
                    layout(t);
                    if(view.w>0)frame(t.focus,true);
                }
            }
            break;
        case leave:u.act(UI::trailReturn);return;
        case resumeRecent:resume(u,i);return;
        case goal:if(t.nodes[0].id!=Species(i) || u.trailTrial || !t.upstream.empty() || changed(u))u.act(UI::trailOpen,Species(i));return;
        case openInspected:{
            const auto id=Species(i);
            if(t.nodes[0].id==id || !u.book.entries.contains(id) || t.upstream.contains(id))return;
            const auto& selected=t.nodes[t.focus];
            Trail branch;
            if(selected.id==id && selected.end>t.focus+1)branch=t.branch(t.focus);
            else{
                auto excluded=t.ancestors(t.focus);
                if(selected.id!=id)excluded.insert(selected.id);
                branch=planBranch(u,id,selected.id==id?selected.keep:std::vector<std::wstring>{},std::move(excluded));
            }
            if(branch.nodes.empty()){message=L"这只怪已在上游路线中，换个材料试试";break;}
            int trial=u.trailTrial;
            u.startTrail(std::move(branch),false,false);
            returnSession=nextSession;u.trailTrial=trial;
            return;
        }
        case saved:u.act(UI::trailSaved);return;
        case pin:case pinBranch:
            u.act(UI::trailPin,l.cmd==pin?1:2);
            if(u.trailFixed && !u.trailError)revisions.clear();
            break;
        case editKeep:{
            if(u.trailTrial || i<0 || i>=int(t.nodes.size()))break;
            if(i!=t.focus){
                if(page.tab!=9 || i!=t.nodes[t.focus].parent || page.selection!=t.nodes[t.focus].keep)break;
                invoke(u,{{},locate,i,{}});
            }
            if(page.tab==9 && page.talent.empty()){invoke(u,{{},back,0,{}});return;}
            history.push_back(page);page={};page.tab=9;page.selection=t.nodes[i].keep;
            break;
        }
        case toggleKeep:case reviewKeep:{
            if(u.trailTrial || page.tab!=9 || t.focus!=i || i<0 || i>=int(t.nodes.size()))break;
            Snapshot empty{};auto& snap=u.frozen?*u.frozen:empty;
            const auto current=t.check(u.book,snap,u.pins,u.trailAccess(),&u.art.skillCtx);
            const auto menu=InheritanceMenu::choices(u,t,current,u.trailAccess(),i);
            auto& draft=page.selection;
            if(l.cmd==toggleKeep){
                auto it=std::find(draft.begin(),draft.end(),l.key);
                if(it!=draft.end())draft.erase(it);
                else if(!menu.includes(l.key))message=L"来源已变化，请核对当前双亲";
                else if(draft.size()>=3)message=L"最多三项，先取消一项";
                else{
                    auto leaf=t.nodes[i];leaf.keep=draft;leaf.keep.push_back(l.key);
                    if(menu.caught && !TrailWork::missingWild(u.art,leaf).empty() && !TrailWork::canTryWild(u.art,leaf))
                        message=L"野外只按一项随机技能规划";
                    else draft.push_back(l.key);
                }
                break;
            }
            if(draft==t.nodes[i].keep || draft.size()>3)break;
            auto next=t;auto& node=next.nodes[i];
            if(node.practice() && draft.empty()){message=L"技能配种请至少保留一项";break;}
            InheritanceMenu::reveal(next,u.book,snap,current,i);
            node.keep=draft;
            if(!i)next.aim={};
            const auto title=L"本代留技能  ·  "+u.book.name(node.id);
            review(u,std::move(next),title,i);
            if(pendingEdit){pendingEdit->editingKeep=true;refreshReview(u);}
            return;
        }
        case practiceHere:case practiceTwins:{
            if(u.trailTrial || t.focus || t.nodes.empty())break;
            Snapshot empty{};const auto& snap=u.frozen?*u.frozen:empty;
            auto& rootNode=t.nodes.front();auto& ctx=u.art.skillCtx;
            const bool twins=l.cmd==practiceTwins;
            auto key=Trail::innateEvolution(rootNode.id,rootNode.keep,ctx);
            if(key.empty())break;
            if(i){
                const auto* active=u.book.findUnit(uint32_t(i));
                if(!active || active->locked() || t.team.protectedUnit(*active) || active->party!=1 || active->species!=rootNode.id)break;
            }
            auto plan=[&](Trail& next,const auto& goals){
                if(t.team.keep.empty())return next.practicePlan(u.book,snap,u.pins,ctx,u.trailAccess(),rootNode.id,goals,twins,uint32_t(i));
                auto guarded=u.book;t.team.reserve(guarded);
                return next.practicePlan(guarded,snap,u.pins,ctx,u.trailAccess(),rootNode.id,goals,twins,uint32_t(i));
            };
            Trail next;
            if(plan(next,rootNode.keep))next.aim=t.aim;
            else if(rootNode.keep.size()>1 && plan(next,std::vector<std::wstring>{key})){
                next.aim.depth=Trail::practical;next.aim.full=t.loadout();next.aim.tree=key;
            }else{message=L"缺可用双亲，请检查保护、技能和捕获地点";break;}
            const auto title=std::wstring(twins?L"两只同种配种":L"保留本种培养")+
                (next.aim.depth==Trail::practical?L"  ·  先练 "+key:L"  ·  "+u.book.name(rootNode.id));
            review(u,std::move(next),title);
            return;
        }
        case shareSkill:{
            if(u.trailTrial || !u.frozen)break;
            const auto states=t.check(u.book,*u.frozen,u.pins,u.trailAccess(),&u.art.skillCtx);
            for(const auto& offer:t.jointSkills(u.book,u.art.skillCtx,states))if(offer.node==i && offer.output==l.key){
                auto next=t;
                if(!next.carryTogether(offer))break;
                review(u,std::move(next),offer.label()+L"  ·  "+u.book.name(t.nodes[i].id),i);
                if(pendingEdit){pendingEdit->together=offer.output;refreshReview(u);}
                return;
            }
            checks.clear();message=L"技能或个体已变化，已刷新建议";break;
        }
        case preferPair:case preferStock:{
            if(u.trailTrial || !u.frozen || t.nodes[t.focus].end<=t.focus+1)break;
            auto next=t;
            if(l.cmd==preferPair)next.breedAgain(t.focus,u.book,*u.frozen);
            else next.nodes[t.focus].useStock();
            review(u,std::move(next),(l.cmd==preferPair?L"另配一只  ·  ":L"使用现有个体  ·  ")+u.book.name(t.nodes[t.focus].id),t.focus);
            return;
        }
        case skillPlan:
            tasksOpen=false;t.focus=0;page={};page.tab=10;history.clear();traceKey.clear();
            if(view.w>0 && points.size()==t.nodes.size())frame(0,true);
            break;
        case editor:case swapList:
            if(u.trailTrial)break;
            if(l.cmd==editor)t.focus=0;
            else if(i>0 && i<int(t.nodes.size()))t.focus=i;
            page={};history.clear();page.tab=l.cmd==editor?5:6;
            if(l.cmd==swapList)page.partnerSkill=l.key;
            term.clear();if(filter)SetWindowTextW(filter,L"");break;
        case applySkills:{
            if(u.trailTrial || !changed(u))break;
            auto& goalNode=t.nodes[0];
            auto updated=u.pins;
            auto id=goalNode.id;
            bool tracking=updated.counts.contains(id);
            if(!tracking){updated.counts[id]=1;updated.labels[id]=u.book.entries.at(id).label;}
            if(t.loadout().empty())updated.monsterSkills.erase(id);
            else updated.monsterSkills[id]=t.loadout();
            if((!tracking && !updated.save(u.directory/L"targets.txt")) || !updated.saveSkills(u.directory/L"skills.txt")){
                if(!tracking)u.pins.save(u.directory/L"targets.txt");
                message=L"配招保存失败，请重试";break;
            }
            u.pins=std::move(updated);u.book.dirty=true;u.lastWish.reset();
            plans.note.clear();plans.removed.reset();
            u.populate();revisions.clear();proposal=false;
            message=!tracking?L"已追踪，可在规划中查看":u.storedTrail.nodes.empty()?L"配招已保存":L"配招已保存，固定路线需单独更新";break;
        }
        case undo:
            if(revisions.empty())break;
            restore(t);
            u.trailFixed=revisions.empty() && originalFixed;
            checks.clear();page={};history.clear();alternative=false;traceKey.clear();tasksOpen=false;
            break;
        case changeSkill:case chooseRecipe:case swapParent:case expandParents:case replanBranch:
            if(!u.trailTrial)adjust(u,l);
            break;
        case redo:u.act(UI::trailRebuild);return;
        case solo:u.act(UI::trailSolo);return;
        case matchSkills:{
            // Only relax the root recipe for this preview. Preserve the actual
            // multi-goal allocations, including individual and skill reservations.
            const auto target=t.nodes.front().id;
            if(!u.frozen || !u.pins.monsterSkills.contains(target) || u.trailTrial || u.trailFixed)break;
            auto preview=u.book;preview.chosen.erase(target);t.team.reserve(preview);
            Trail::Supply supply(preview,*u.frozen,u.pins,target);
            for(auto id:t.upstream)supply.available[id]=0;
            const auto& wanted=t.team.active()?t.nodes[0].keep:u.pins.monsterSkills.at(target);
            Trail candidate;candidate.upstream=t.upstream;
            if(candidate.skilledPair(preview,supply,u.art.skillCtx,target,wanted) ||
               candidate.skillChain(preview,supply,u.art.skillCtx,target,wanted)){
                candidate.planTransfers(preview,*u.frozen,u.pins,u.art.skillCtx,u.trailAccess());
                candidate.upstream=t.upstream;candidate.team=t.team;
                if(t.team.active())candidate.aim=t.aim;
                t=std::move(candidate);resetPlan();alternative=true;
            }else noMatch=true;
            break;
        }
        case minus:case plus:zoomAt(l.cmd==plus?1.2f:1/1.2f,view.x+view.w/2,view.y+view.h/2);break;
        case fit:frame(0,true);break;
        case root:case locate:case fold:case selectNode:case showPlan:{
            tasksOpen=false;
            if(l.cmd==root)i=0;
            if(i<0 || i>=int(t.nodes.size()))return;
            if(points.size()!=t.nodes.size() || collapsed.size()!=t.nodes.size())layout(t);
            auto before=card(i);
            for(int p=t.nodes[i].parent;p>=0;p=t.nodes[p].parent)t.nodes[p].folded=false;
            bool manual=l.cmd==fold;
            if(manual && completedBranch(t,i)){
                auto key=std::pair{t.nodes[i].id,checks[i].uid};
                if(collapsed[i])expandedStock.insert(key);
                else expandedStock.erase(key);
                manual=t.nodes[i].folded;
            }
            u.act(manual?UI::trailFold:UI::trailPick,Species(i));
            if(t.nodes.empty())return;
            layout(t);
            if(l.cmd==fold){
                auto after=card(i);dx+=before.x-after.x;dy+=before.y-after.y;autoFit=false;
            }else if(l.cmd==locate || l.cmd==root || (l.cmd==showPlan && page.tab==10) || scale<.55f){
                scale=std::max(.9f,scale);center(i);
                if(!i)dx=20;
            }
            int tab=l.cmd==showPlan?2:l.cmd==selectNode && page.tab<5?page.tab:0;
            history.clear();page={};page.tab=tab;
            break;
        }
        case section:
            if(!i){page.other=0;history.clear();}
            page.partnerSkill.clear();
            page.tab=i;page.talent.clear();page.scroll=0;break;
        case chooseCore:
            t.focus=0;page.tab=7;
            [[fallthrough]];
        case skill:case inspect:
            if(l.cmd==skill && !page.other){
                auto& keep=t.nodes[t.focus].keep;
                if(std::find(keep.begin(),keep.end(),l.key)!=keep.end()){
                    traceKey=l.key;traceFrom=t.focus;
                    for(int idx:t.trace(checks,traceFrom,traceKey))t.nodes[idx].folded=false;
                }
            }
            if(history.size()>=48)history.erase(history.begin());
            history.push_back(page);page.scroll=0;page.talent=l.key;
            if(l.cmd==chooseCore)page.tab=2;
            if(l.cmd==inspect){page.other=Species(i);page.tab=1;}
            break;
        case back:
            if(history.empty() && page.tab>=5){page={};break;}
            if(history.empty() && previousTree()>=0){resume(u,previousTree());return;}
            if(history.empty() && picker.returnable){invoke(u,{{},returnResults,0,{}});return;}
            if(history.empty()){u.act(UI::trailReturn);return;}
            if(!page.talent.empty() && page.talent==traceKey && history.back().talent.empty())traceKey.clear();
            page=std::move(history.back());history.pop_back();break;
        case scrollUp:case scrollDown:page.scroll=std::clamp(page.scroll+(l.cmd==scrollUp?-180:180),0,scrollMax);break;
        default:break;
        }
        if(window)InvalidateRect(window,nullptr,FALSE);
    }
    bool opened()const{return window && IsWindowVisible(window);}
    ~TrailDesk(){if(window)DestroyWindow(window);}
    static LRESULT CALLBACK filterProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
        auto d=reinterpret_cast<TrailDesk*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(msg==WM_KEYDOWN && wp=='F' && (GetKeyState(VK_CONTROL)&0x8000))
            return SendMessageW(d->window,msg,wp,lp);
        if(msg==WM_CHAR && wp==6)return 0;
        if(h==d->finder && msg==WM_KEYDOWN &&
           (wp==VK_ESCAPE || wp==VK_RETURN || wp==VK_UP || wp==VK_DOWN || wp==VK_PRIOR || wp==VK_NEXT)){
            if(wp!=VK_ESCAPE && wp!=VK_RETURN)SetFocus(d->window);
            return SendMessageW(d->window,msg,wp,lp);
        }
        if(msg==WM_KEYDOWN && (wp==VK_ESCAPE || wp==VK_RETURN)){
            SetFocus(d->window);if(wp==VK_ESCAPE)SendMessageW(d->window,WM_KEYDOWN,VK_ESCAPE,0);
            return 0;
        }
        if(msg==WM_CHAR && (wp==VK_ESCAPE || wp==VK_RETURN))return 0;
        return CallWindowProcW(d->editProc,h,msg,wp,lp);
    }
    void resetPlan(){
        auto origin=returnSession;bool results=picker.returnable;
        reset();returnSession=origin;picker.returnable=results;
    }
    template<class UI>
    void present(UI& u,bool fresh=true){
        if(fresh)resetPlan();
        if(!u.hwnd || !u.trailView)return;
        if(!window){
            WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=u.workshopRoot.empty()?L"DQM4TrailDesk":L"DQM4WorkshopDesk";
            wc.lpfnWndProc=proc<UI>;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);
            MONITORINFO mi{};mi.cbSize=sizeof(mi);
            GetMonitorInfoW(MonitorFromWindow(u.hwnd,MONITOR_DEFAULTTONEAREST),&mi);
            auto work=mi.rcWork;int w=work.right-work.left,h=work.bottom-work.top;
            float ratio=GetDpiForWindow(u.hwnd)/96.f;
            int cw=std::min(int(1440*ratio),w-24),ch=std::min(int(910*ratio),h-24);
            window=CreateWindowExW(WS_EX_APPWINDOW,wc.lpszClassName,u.workshopRoot.empty()?L"队伍与合成树  ·  原野手记":L"配队助手  ·  离线预览    /    F5 刷新牧场    /    主力、培养计划和目标队共用",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
                work.left+(w-cw)/2,work.top+(h-ch)/2,cw,ch,nullptr,nullptr,wc.hInstance,nullptr);
            if(!window){u.trailView=false;u.trailError=true;return;}
            SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&u));
            filter=CreateWindowExW(0,L"EDIT",nullptr,WS_CHILD|ES_AUTOHSCROLL,0,0,150,25,window,nullptr,wc.hInstance,nullptr);
            SetWindowLongPtrW(filter,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
            editProc=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(filter,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(filterProc)));
            SendMessageW(filter,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
            SendMessageW(filter,EM_SETLIMITTEXT,64,0);
            SendMessageW(filter,0x1501,TRUE,reinterpret_cast<LPARAM>(L"搜索技能、招式或材料名称"));
            finder=CreateWindowExW(0,L"EDIT",nullptr,WS_CHILD|ES_AUTOHSCROLL,0,0,150,25,window,nullptr,wc.hInstance,nullptr);
            SetWindowLongPtrW(finder,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
            SetWindowLongPtrW(finder,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(filterProc));
            SendMessageW(finder,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
            SendMessageW(finder,EM_SETLIMITTEXT,64,0);
            SendMessageW(finder,0x1501,TRUE,reinterpret_cast<LPARAM>(L"搜怪物名、图鉴编号、技能或地点"));
        }
        ShowWindow(u.hwnd,SW_HIDE);
        if(IsIconic(window))ShowWindow(window,SW_RESTORE);
        SetWindowPos(window,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
        SetForegroundWindow(window);SetFocus(window);InvalidateRect(window,nullptr,FALSE);
        if(picker.active && finder){UpdateWindow(window);if(!lineup.visible && picker.group!=TrailPicker::team)SetFocus(finder);}
    }
    void hide(HWND book,bool restore){
        partyPanel.reset();
        progressPanel.reset();
        endPan();
        if(!opened())return;
        ShowWindow(window,SW_HIDE);
        if(restore){
            SetWindowPos(book,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_SHOWWINDOW);
            SetForegroundWindow(book);SetFocus(book);InvalidateRect(book,nullptr,FALSE);
        }
    }
    template<class UI>
    static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
        auto* u=reinterpret_cast<UI*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(!u)return DefWindowProcW(h,msg,wp,lp);
        auto& d=u->desk;
        if(d.pressed && (msg==WM_KEYDOWN || msg==WM_MOUSEWHEEL || msg==WM_SIZE ||
           msg==WM_DPICHANGED || msg==WM_CANCELMODE || msg==WM_CLOSE))d.endPan();
        switch(msg){
        case WM_CTLCOLOREDIT:{
            auto dc=reinterpret_cast<HDC>(wp);
            SetTextColor(dc,RGB(230,239,245));SetBkColor(dc,RGB(29,39,56));
            SetDCBrushColor(dc,RGB(29,39,56));return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
        }
        case WM_COMMAND:
            if(reinterpret_cast<HWND>(lp)==d.finder && HIWORD(wp)==EN_CHANGE && !d.restoringFinder){
                wchar_t buf[65]{};GetWindowTextW(d.finder,buf,65);
                auto& team=d.picker.teams;
                if(d.picker.active && d.lineup.visible){
                    d.lineup.query=buf;d.lineup.offset=0;
                }else if(d.picker.active && d.picker.group==TrailPicker::team && team.edit>=0){
                    team.query=buf;team.cursor=0;team.catalogue(*u,d.picker.row);
                }else{d.picker.query=buf;d.picker.restart();}
                d.links.clear();InvalidateRect(h,nullptr,FALSE);return 0;
            }
            if(reinterpret_cast<HWND>(lp)==d.filter && HIWORD(wp)==EN_CHANGE){
                wchar_t buf[65]{};GetWindowTextW(d.filter,buf,65);d.term=buf;d.page.scroll=0;
                InvalidateRect(h,nullptr,FALSE);
            }
            return 0;
        case WM_CLOSE:
            if(d.picker.active && (d.picker.teams.presets || d.picker.teams.benefits)){
                d.invoke(*u,{{},back,0,{}});return 0;
            }
            if(d.picker.active && d.picker.teams.growth>=0){d.invoke(*u,{{},buildGrowth,-1,{}});return 0;}
            if(d.picker.active && d.picker.teams.spend>=0){d.invoke(*u,{{},buildPoints,-1,{}});return 0;}
            if(d.picker.active && d.picker.teams.forge.active()){d.invoke(*u,{{},forgeBack,1,{}});return 0;}
            if(d.picker.active && d.picker.teams.edit>=0){d.invoke(*u,{{},buildEdit,-1,{}});return 0;}
            if(d.picker.active && d.picker.teams.shopping){d.invoke(*u,{{},buildSupply,-1,{}});return 0;}
            if(d.partyPanel){d.invoke(*u,{{},cancelParty,0,{}});return 0;}
            if(d.plans.managing){d.invoke(*u,{{},dismissPlan,0,{}});return 0;}
            if(d.progressPanel){d.invoke(*u,{{},cancelProgress,0,{}});return 0;}
            if(d.pendingEdit){d.invoke(*u,{{},discardPreview,0,{}});return 0;}
            if(u->offline){u->dismiss(false);return 0;}
            d.closePicker();u->act(UI::trailReturn);return 0;
        case WM_GETMINMAXINFO:{
            auto& m=*reinterpret_cast<MINMAXINFO*>(lp);m.ptMinTrackSize={850,550};return 0;
        }
        case WM_DPICHANGED:{
            auto r=*reinterpret_cast<RECT*>(lp);
            SetWindowPos(h,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;
        }
        case WM_SIZE:InvalidateRect(h,nullptr,FALSE);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_KEYDOWN:{
            if(d.lineup.visible && d.picker.active && !d.progressPanel && !d.partyPanel){
                if(lp&(1LL<<30))return 0;
                if(wp==VK_ESCAPE || wp==VK_BACK)d.invoke(*u,{{},journal,LineupPage::back,{}});
                else if(wp==VK_F5 && u->refreshWorkshop)d.invoke(*u,{{},journal,LineupPage::reload,{}});
                else if((wp==VK_TAB || (wp=='F' && (GetKeyState(VK_CONTROL)&0x8000))) && IsWindowVisible(d.finder)){
                    SetFocus(d.finder);SendMessageW(d.finder,EM_SETSEL,0,-1);
                }
                else if(wp=='T' && (GetKeyState(VK_CONTROL)&0x8000))d.invoke(*u,{{},journal,LineupPage::findTree,{}});
                else if(wp=='B' && (GetKeyState(VK_CONTROL)&0x8000))d.invoke(*u,{{},journal,LineupPage::home,{}});
                else if((d.lineup.page==LineupPage::roster || d.lineup.page==LineupPage::alternatives) && (wp==VK_NEXT || wp==VK_PRIOR))
                    d.invoke(*u,{{},journal,wp==VK_PRIOR?LineupPage::prevPage:LineupPage::nextPage,{}});
                return 0;
            }
            if(wp==VK_F5 && u->refreshWorkshop && !d.picker.active && !d.pendingEdit && !d.plans.managing &&
               !d.partyPanel && !d.progressPanel){
                if(!(lp&(1LL<<30)))d.invoke(*u,{{},refreshTeam,0,{}});
                return 0;
            }
            if(d.picker.active && (d.picker.teams.presets || d.picker.teams.benefits)){
                auto& t=d.picker.teams;
                if((wp==VK_ESCAPE || wp==VK_BACK) && !(lp&(1LL<<30)))d.invoke(*u,{{},back,0,{}});
                else if(t.presets && wp==VK_RETURN && !(lp&(1LL<<30)))d.invoke(*u,{{},buildPreset,8,{}});
                else if(t.presets && (wp==VK_LEFT || wp==VK_RIGHT))
                    d.invoke(*u,{{},buildPreset,4+std::clamp(t.schemeTier+(wp==VK_LEFT?-1:1),0,3),{}});
                else if(t.presets && (wp==VK_UP || wp==VK_DOWN))
                    d.invoke(*u,{{},buildPreset,std::clamp(t.scheme+(wp==VK_UP?-1:1),0,3),{}});
                return 0;
            }
            if(d.picker.active && d.picker.teams.growth>=0){
                auto& growth=d.picker.teams.growth;
                if((wp==VK_ESCAPE || wp==VK_BACK) && !(lp&(1LL<<30)))d.invoke(*u,{{},buildGrowth,-1,{}});
                else if(wp==VK_LEFT || wp==VK_RIGHT){growth=std::clamp(growth+(wp==VK_LEFT?-1:1),0,3);InvalidateRect(h,nullptr,FALSE);}
                else if(wp==VK_RETURN && !(lp&(1LL<<30)))d.invoke(*u,{{},buildApply,1,{}});
                return 0;
            }
            if(d.picker.active && d.picker.teams.spend>=0){
                if((wp==VK_ESCAPE || wp==VK_BACK) && !(lp&(1LL<<30)))d.invoke(*u,{{},buildPoints,-1,{}});
                else if(wp==VK_RETURN && !(lp&(1LL<<30)))d.invoke(*u,{{},buildStep,d.picker.teams.spend,{}});
                return 0;
            }
            if(d.picker.active && d.picker.teams.forge.active()){
                auto& f=d.picker.teams.forge;
                if(wp==VK_ESCAPE || wp==VK_BACK){if(!(lp&(1LL<<30)))d.invoke(*u,{{},forgeBack,wp==VK_ESCAPE?1:0,{}});}
                else if(wp==VK_RETURN && !(lp&(1LL<<30)))d.invoke(*u,{{},forgePick,f.cursor,{}});
                else{
                    int by=wp==VK_UP?-1:wp==VK_DOWN?1:wp==VK_NEXT?f.capacity:wp==VK_PRIOR?-f.capacity:0;
                    f.cursor=std::clamp(f.cursor+by,0,std::max(0,f.count()-1));InvalidateRect(h,nullptr,FALSE);
                }
                return 0;
            }
            if(d.picker.active && d.picker.teams.shopping){
                if((wp==VK_ESCAPE || wp==VK_BACK) && !(lp&(1LL<<30)))d.invoke(*u,{{},buildSupply,-1,{}});
                else if(wp==VK_RETURN && !(lp&(1LL<<30)))d.invoke(*u,{{},supplyItem,d.picker.teams.supplies.first,{}});
                return 0;
            }
            if(d.picker.active && d.picker.teams.edit>=0){
                auto& e=d.picker.teams;
                if(wp==VK_ESCAPE || wp==VK_BACK)d.invoke(*u,{{},buildEdit,-1,{}});
                else if(wp==VK_RETURN && !(lp&(1LL<<30)))d.invoke(*u,{{},buildSelect,e.cursor,{}});
                else if(wp==VK_TAB || (wp=='F' && (GetKeyState(VK_CONTROL)&0x8000)))SetFocus(d.finder);
                else{
                    int by=wp==VK_RIGHT?1:wp==VK_LEFT?-1:wp==VK_UP?-2:wp==VK_DOWN?2:wp==VK_NEXT?e.capacity:wp==VK_PRIOR?-e.capacity:0;
                    e.cursor=std::clamp(e.cursor+by,0,std::max(0,int(e.choices.size())-1));InvalidateRect(h,nullptr,FALSE);
                }
                return 0;
            }
            if(d.partyPanel){
                if(lp&(1LL<<30))return 0;
                if(wp==VK_ESCAPE || wp==VK_BACK)d.invoke(*u,{{},cancelParty,0,{}});
                else if(wp==VK_RETURN)d.invoke(*u,{{},applyParty,0,{}});
                return 0;
            }
            if(d.plans.managing){
                if(wp==VK_ESCAPE || wp==VK_BACK)d.invoke(*u,{{},dismissPlan,0,{}});
                return 0;
            }
            if((wp==VK_ESCAPE || wp==VK_BACK) && (lp&(1LL<<30)))return 0;
            if(d.progressPanel){
                if(lp&(1LL<<30))return 0;
                if(wp==VK_ESCAPE || wp==VK_BACK)d.invoke(*u,{{},cancelProgress,0,{}});
                else if(wp==VK_RETURN)d.invoke(*u,{{},applyProgress,0,{}});
                else if(wp==VK_PRIOR || wp==VK_NEXT)d.invoke(*u,{{},progressPage,wp==VK_PRIOR?-1:1,{}});
                return 0;
            }
            if(d.pendingEdit){
                if(wp==VK_ESCAPE || wp==VK_BACK)d.invoke(*u,{{},discardPreview,0,{}});
                return 0;
            }
            if(wp=='F' && (GetKeyState(VK_CONTROL)&0x8000)){
                if(!d.picker.active)d.findTarget(*u);
                else {
                    if(d.picker.group==TrailPicker::team){d.invoke(*u,{{},pickGroup,TrailPicker::all,{}});UpdateWindow(h);}
                    SetFocus(d.finder);SendMessageW(d.finder,EM_SETSEL,0,-1);
                }
                return 0;
            }
            if(wp=='B' && (GetKeyState(VK_CONTROL)&0x8000)){
                u->act(UI::lineupHome);
                return 0;
            }
            if(d.picker.active){
                auto& p=d.picker;
                d.mx=d.my=-1;
                p.refresh(*u);
                if(wp==VK_F5 && u->refreshWorkshop && p.group==TrailPicker::team){
                    if(!(lp&(1LL<<30)))d.invoke(*u,{{},refreshTeam,0,{}});
                    return 0;
                }
                if(p.group==TrailPicker::team && p.teams.testing && (wp==VK_UP || wp==VK_DOWN || wp==VK_LEFT || wp==VK_RIGHT)){
                    if(wp==VK_LEFT || wp==VK_RIGHT)d.invoke(*u,{{},testOption,wp==VK_LEFT?-1:1,{}});
                    else d.invoke(*u,{{},testRole,p.teams.tactics.topic+(wp==VK_UP?-1:1),{}});
                    return 0;
                }
                if(p.group==TrailPicker::team && p.teams.stage && wp=='Z' && (GetKeyState(VK_CONTROL)&0x8000)){
                    d.invoke(*u,{{},buildUndo,0,{}});return 0;
                }
                if(p.group==TrailPicker::team && p.teams.stage && (wp==VK_UP || wp==VK_DOWN)){
                    if(p.teams.editing)p.teams.part=std::clamp(p.teams.part+(wp==VK_UP?-1:1),0,3);
                    else{p.move(wp==VK_UP?-1:1);p.teams.part=p.teams.focusPart(p.row);}
                    InvalidateRect(h,nullptr,FALSE);return 0;
                }
                if(p.group==TrailPicker::team && p.teams.stepsView && (wp==VK_PRIOR || wp==VK_NEXT)){
                    d.invoke(*u,{{},buildStepPage,wp==VK_PRIOR?-1:1,{}});return 0;
                }
                if(wp==VK_ESCAPE || wp==VK_BACK)d.invoke(*u,{{},cancelBrowse,0,{}});
                else if(wp==VK_RETURN && !(lp&(1LL<<30)) && p.picked()){
                    if(p.group==TrailPicker::team && p.teams.stage){
                        if(!p.teams.editing){
                            p.teams.refreshPath(*u,p.row);
                            if(p.teams.road.done)d.invoke(*u,{{},buildGrowth,4,{}});
                            else if(!p.teams.road.steps.empty())d.invoke(*u,{{},buildDo,p.teams.stepsView?p.teams.stepOffset:0,{}});
                            return 0;
                        }
                        int k=p.teams.part-1;
                        if(k<0)d.invoke(*u,{{},buildRoute,0,{}});
                        else if(p.teams.progress.members[p.row].paid[k]>=0)d.invoke(*u,{{},buildPoints,k,{}});
                        else d.invoke(*u,{{},buildSource,0,{}});
                    }else if(p.group==TrailPicker::team)d.invoke(*u,{{},pickMember,p.row,{}});
                    else d.invoke(*u,{{},pickTarget,int(p.picked()),{}});
                }
                else if(wp==VK_LEFT || wp==VK_RIGHT){
                    p.move(wp==VK_LEFT?-1:1);
                    if(p.group==TrailPicker::team && p.teams.stage)p.teams.part=p.teams.focusPart(p.row);
                }
                else if(wp==VK_UP || wp==VK_DOWN)p.move(wp==VK_UP?-p.columns:p.columns);
                else if(wp==VK_PRIOR || wp==VK_NEXT)p.turn(wp==VK_PRIOR?-1:1);
                else if(wp==VK_HOME)p.row=0;
                else if(wp==VK_END)p.move(int(p.results.size()));
                else if(wp==VK_TAB && p.group!=TrailPicker::team)SetFocus(d.finder);
                InvalidateRect(h,nullptr,FALSE);return 0;
            }
            if(wp==VK_ESCAPE || wp==VK_BACK)d.invoke(*u,{{},back,0,{}});
            else if(wp==VK_HOME)d.invoke(*u,{{},root,0,{}});
            else if(wp=='0')d.invoke(*u,{{},fit,0,{}});
            else if(wp=='Z' && (GetKeyState(VK_CONTROL)&0x8000))d.invoke(*u,{{},undo,0,{}});
            else if(wp==VK_PRIOR || wp==VK_NEXT){
                if(d.tasksOpen)d.invoke(*u,{{},taskPage,wp==VK_PRIOR?-1:1,{}});
                else d.invoke(*u,{{},wp==VK_PRIOR?scrollUp:scrollDown,0,{}});
            }
            return 0;
        }
        case WM_MOUSEWHEEL:{
            if(d.pendingEdit || d.partyPanel || d.plans.managing)return 0;
            POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(h,&pt);
            int x=int(pt.x/d.dpi),y=int(pt.y/d.dpi);
            d.wheel+=GET_WHEEL_DELTA_WPARAM(wp);
            int ticks=d.wheel/WHEEL_DELTA;d.wheel%=WHEEL_DELTA;
            if(d.progressPanel){
                if(ticks)d.invoke(*u,{{},progressPage,-ticks,{}});
                return 0;
            }
            if(d.lineup.visible && d.picker.active){
                if(ticks && (d.lineup.page==LineupPage::roster || d.lineup.page==LineupPage::alternatives))
                    d.invoke(*u,{{},journal,ticks>0?LineupPage::prevPage:LineupPage::nextPage,{}});
                return 0;
            }
            if(d.picker.active){
                if(d.picker.teams.spend>=0 || d.picker.teams.growth>=0 || d.picker.teams.shopping ||
                   d.picker.teams.presets || d.picker.teams.benefits)return 0;
                if(d.picker.teams.forge.active()){
                    if(ticks)d.invoke(*u,{{},forgePage,-ticks,{}});return 0;
                }
                if(d.picker.teams.edit>=0){
                    if(ticks)d.invoke(*u,{{},buildPage,-ticks,{}});return 0;
                }
                if(d.picker.group==TrailPicker::team && d.picker.teams.stage){
                    if(!ticks)return 0;
                    RECT client{};GetClientRect(h,&client);
                    if(d.picker.teams.stepsView && x>=(client.right/d.dpi>=1250?248:212))
                        d.invoke(*u,{{},buildStepPage,-ticks,{}});
                    else d.invoke(*u,{{},buildRow,std::clamp(d.picker.row-ticks,0,3),{}});
                    return 0;
                }
                RECT bounds{};GetClientRect(h,&bounds);
                if(x<(bounds.right/d.dpi>=1250?248:212))d.leftScroll=std::clamp(d.leftScroll-ticks,0,d.leftMax);
                else if(ticks)d.picker.turn(-ticks);
                InvalidateRect(h,nullptr,FALSE);return 0;
            }
            if(x>=d.view.x+d.view.w)d.page.scroll=std::clamp(d.page.scroll-76*ticks,0,d.scrollMax);
            else if(x<d.view.x)d.leftScroll=std::clamp(d.leftScroll-ticks,0,d.leftMax);
            else if(inside(d.view,x,y)){
                if(d.tasksOpen && ticks)d.invoke(*u,{{},taskPage,ticks>0?-1:1,{}});
                else d.zoomAt(std::pow(1.15f,float(ticks)),x,y);
            }
            InvalidateRect(h,nullptr,FALSE);return 0;
        }
        case WM_LBUTTONDOWN:case WM_MOUSEMOVE:{
            int x=int(GET_X_LPARAM(lp)/d.dpi),y=int(GET_Y_LPARAM(lp)/d.dpi);
            if(msg==WM_LBUTTONDOWN){
                SetFocus(h);
                auto l=d.hit(x,y);
                if(!d.picker.active && !d.pendingEdit && !d.progressPanel && !d.partyPanel && !d.plans.managing && !d.tasksOpen && inside(d.view,x,y) &&
                   (!l || l->cmd==selectNode)){
                    d.pressCanvas(x,y,l?l->index:-1);SetCapture(h);
                }else if(l){d.invoke(*u,*l);return 0;}
            }else if(d.pressed){
                if(d.moveCanvas(x,y)){
                    auto r=d.canvasRect();
                    InvalidateRect(h,&r,FALSE);
                    SetCursor(LoadCursorW(nullptr,IDC_SIZEALL));
                }
                d.mx=x;d.my=y;return 0;
            }
            auto over=d.hit(x,y);
            bool change=!d.pressed && d.hit(d.mx,d.my)!=over;
            d.mx=x;d.my=y;
            SetCursor(LoadCursorW(nullptr,d.dragging?IDC_SIZEALL:over?IDC_HAND:IDC_ARROW));
            if(change)InvalidateRect(h,nullptr,FALSE);
            return 0;
        }
        case WM_CAPTURECHANGED:d.endPan();return 0;
        case WM_LBUTTONUP:{
            if(!d.pressed)return 0;
            d.mx=int(GET_X_LPARAM(lp)/d.dpi);d.my=int(GET_Y_LPARAM(lp)/d.dpi);
            const int picked=d.moveCanvas(d.mx,d.my)?-1:d.pressedCard;
            d.endPan();
            if(picked>=0 && picked<int(u->itinerary.nodes.size()))d.invoke(*u,{{},selectNode,picked,{}});
            else UpdateWindow(h); // rebuild clipped hit boxes before the next click
            return 0;
        }
        case WM_PAINT:{
            PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);
            RECT r{};GetClientRect(h,&r);
            if(r.right>0 && r.bottom>0 && !d.paintPan(*u,dc,ps.rcPaint)){
                d.pan.clear();
                d.dpi=std::min({float(GetDpiForWindow(h))/96.f,r.right/1024.f,r.bottom/600.f});
                Bitmap image(r.right,r.bottom,PixelFormat32bppPARGB);
                {Graphics g(&image);g.ScaleTransform(d.dpi,d.dpi);d.paint(*u,g,int(r.right/d.dpi),int(r.bottom/d.dpi));}
                Graphics screen(dc);screen.DrawImage(&image,0,0);
            }
            EndPaint(h,&ps);return 0;
        }}
        return DefWindowProcW(h,msg,wp,lp);
    }
};
}
