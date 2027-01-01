#pragma once
#include "field_display.hpp"
#include "game_adjustments.hpp"
#include "pins.hpp"
#include <windowsx.h>
#include <array>
#include <tuple>
#include "bestiary.hpp"
#include "training.hpp"
#include "trail_desk.hpp"
#include "team_journey.hpp"
#include "stage_builds.hpp"
namespace hud {
using namespace dqm4::v1;
// Only navigation state is reversible. Inventory, wishes and recipe edits stay live.
struct JournalPage {
    enum {close=1,nearby,dex,skills,goals,routes,medals,settings,prev,next,mode=11,size=20,alpha=30,side=40,list=50,display,
          reset=60,filter,detail,prefer,prioritize,chooseRecipe,inspectRecipe,trackSpot,alert,inc=70,dec,remove,wikiToggle,bulkCache,attributes,habitats,uses,moreInfo,jump,findPlace,onlyPots,togglePlants,focusMedals,
          back=90,sortMenu,setStatus=100,setRank=110,setFamily=130,setSort=150,clearFilter=160,toggleTree=161,selectRouteTarget=162,searchSkillOwners=164,
          toggleSkillGoal=165,startBindSkill=166,finishBindSkill=167,goalsSubTab=168,removeSkillGoal=169,viewSkillRoute=170,selectRouteSkill=171,
          drillSkill=172,drillSkillBack=173,toggleRouteFocus=174,routePillPrev=175,routePillNext=176,
          monsterSkills=177,innateOwners=178,innateWish=179,setSkillSource=180,setSkillState=185,setSpotSource=188,setEffect=200,setScope=220,
          undoWish=230,replaceSlot,cancelReplace,clearSearch,focusTalent,focusMonster,browseMonsters,browseSkills,setPreference=240,setContainer=244,
          showField=250,showRanch,showReserves,reserveLess,reserveMore,
          profileMenu=260,setProfile=261,monsterUnits=266,unitAdd=267,unitRemove=268,unitPrev=269,unitNext=270,
          unitReserve=271,unitParty=272,unitSize=273,unitLevelMore=274,unitLevelLess=275,unitPlusMore=276,unitPlusLess=277,
          unitAddInnate=278,unitPickSkill=279,unitFinishSkill=280,unitSkillSpLess=281,unitSkillSpMore=282,unitSkillRemove=283,
          editTags=300,editTag,tagFormat,tagSize,tagOpacity,restoreTag,limitTags,mergeTags,rankTags,peekKey,quickMode,
          displayPage,gamePage,curveSlider,ringSlider,setCurvePct,setRingMinutes,
          showTraining=320,trainingPrev,trainingNext,openTrainingRow,showAdvisor,
          buildFilter,buildSelect,buildLock,buildRoles,partyToggle,partyScene,partyCost,partyRow,partyBack,partyAdopt,partyUndo,partySaved,partySteps,
          huntSetup,huntPage,huntArea,huntRegion,huntTime,huntLimit,huntBreed,huntStory,huntConfirm,huntPreview,huntParty,huntList,
          advisorSingle,advisorDex,advisorWish,
          trainToggle,trainMode,trainTier,trainCarryCap,trainSlot,trainLockCarry,
          trainGoalKind,trainGoalDelta,trainGoalPreset,trainGoalSkill,trainPromote,trainRemove,
          trainAutoWish,trainMonitor,trainRotate,trainOpenPicker,trainPickerFilter,trainPickerPage,trainPickerAdd,
          trainOpenPaddock,trainPaddockPage,trainPaddockPromote,trainOpenGuide,trainGuideWish,trainToRoutes,
          stageToggle,stageArch,stageTier,stageSlot,stageRightToggle,stageAction,stageTrainSkill,stageApply,stageApplySlot,stageMemberDex,
          routeTabTree,routeTabRecipe,chooseRouteRecipe,routeRecipePrev,routeRecipeNext,monsterRoute,planMonster,planSkill,openBranch,
          riseShow,risePick,riseTree,trailOpen,trailReturn,trailPin,trailRebuild,trailPick,trailFold,trailSaved,trailRoot,trailSolo,trailHunt,
          trailHome,trailFind,trailUpgrades,trailBuildPreview,trailStagePreview,trailRanch,trailTeam,treeManageRanch,treeManageTeam,
          lineupHome,lineupPlans,treeDex,treeExplore,treeGoals};
    // Travels with the page when a tree opens a temporary ranch/team tool.
    // A tree launched on its own has no journal page to go back to.
    bool trailView=false,riseView=false,treeIsRoot=false;
    int inheritedStep=-1;
    Species inheritedGoal=0;
    static_assert(setSkillSource+5<=setSkillState && setSkillState+3<=setSpotSource);
    int tab=nearby,page=0;
    Species selected=0,previewId=0,infoId=0,bindMonster=0;
    uint32_t bindUnit=0,selectedUnit=0;
    int infoMode=attributes,infoPage=0;
    std::wstring query,skillQuery,ranchQuery;
    int ranchView=showField;
    static constexpr int recommended=0,ranchFirst=1,leastSP=2,leastMP=3,catalogOrder=4,acquisition=5;
    static constexpr const wchar_t* skillOrders[]={L"智能推荐",L"牧场优先",L"最低 SP",L"最低 MP",L"图鉴顺序",L"获取难度"};
    static constexpr const wchar_t* dexOrders[]={L"图鉴顺序",L"HP 上限",L"MP 上限",L"攻击上限",L"防御上限",L"速度上限",L"智慧上限",L"牧场优先"};
    static constexpr int dexRanch=7;
    static_assert(setSort+std::size(dexOrders)<=clearFilter && setSort+std::size(skillOrders)<=clearFilter);
    int view=0,rankFilter=0,familyFilter=0,sortMode=0,skillSort=recommended;
    int skillFilter=0,skillEffect=0,skillScope=0,wishlistFilter=0,loadoutFilter=0;
    int previewSkill=0,goalsMode=0;
    bool locked=false,skillLocked=false,advisorOpen=false;
    bool exploring=false,showHunt=false,partyView=true,stageView=false,trainingView=false,roleView=false;
    int stageArchIdx=0,stageTierIdx=0,stageSlotIdx=0,stageRightMode=0;
};
struct Controls : JournalPage {
    static constexpr int width=856,height=616,perPage=5;
    static_assert(next<mode && mode+2<size && alert<inc);
    struct Hit {Box rect;int action;Species id;};
    std::vector<Hit> hits;
    int firstContent=0;
    std::filesystem::path directory;
    // A second offline window uses a private settings folder. Only explicit
    // saves of the new four-position target go to the normal profile folder.
    std::filesystem::path workshopRoot;
    std::function<bool()> refreshWorkshop;
    const std::filesystem::path& teamFolder()const{return workshopRoot.empty()?directory:workshopRoot;}
    field::Pins pins;
    struct WishEdit {
        field::Pins before;
        Species priority;
        int fromTab;
        Species fromBuild;
        std::wstring message;
        bool fromTree=false;
    };
    std::optional<WishEdit> lastWish;
    std::wstring replacement;
    bool preferenceOpen=false,profileOpen=false,wishSaveError=false;
    bool trainingOpen=false,routeRecipeOpen=false;
    BuildAdvisor advisor;
    PartyPlanner squad;
    TeamJourney journey;
    TrainingPlanner trainer;
    Exploration exploration;
    Exploration treePreview;
    Trail itinerary,storedTrail;
    TrailDesk desk;
    std::optional<JournalPage> progressOrigin;
    std::vector<JournalPage> beforeTools;
    void forgetTools(){
        if(!progressOrigin)return;
        progressOrigin.reset();beforeTools.clear();
        desk.picker.active=false;
    }
    int progressRow=-1;
    bool trailFixed=false,trailError=false;
    int trailTrial=0;
    std::vector<Trail> rises;
    uint64_t riseGeneration=0,riseRevision=0;
    int riseRow=0;
    std::filesystem::path trailPath;
    uint64_t nextTeamCheck=0;
    void refreshTeamFile(uint64_t now,bool force=false){
        if(journey.file.empty() || (!force && now<nextTeamCheck))return;
        nextTeamCheck=now+1000;
        if(journey.file!=TeamBuild::path(book,teamFolder()))return;
        if(desk.lineup.sync(book,art,teamFolder(),true)){
            desk.lineup.computed=UINT64_MAX;
            desk.lineup.resetPage(LineupPage::overview);
            desk.links.clear();
            populate();
        }
        auto& team=desk.picker.teams;
        const bool follow=!team.prepared || ((!journey.saved?team.drafts.empty() && !team.custom:
            team.draft==*journey.saved) && !team.editing && !team.presets && !team.shopping &&
            !team.benefits && team.spend<0 && team.growth<0 && team.edit<0 && !team.forge.active());
        if(!journey.load(book,art,teamFolder()))return;
        if(journey.bad)team.note=L"目标队读取失败，保留上次记录";
        else{
            if(follow && journey.saved){
                team.use(*journey.saved);team.suggestFirst=true;
                team.note=L"已同步另一窗口的目标队";
            }else team.note=journey.saved?L"目标队已更新，保留当前预览":L"另一窗口已取消目标队";
            journey.observe(book,art,now);
        }
        desk.picker.invalidate();
        if(desk.opened()){desk.links.clear();InvalidateRect(desk.window,nullptr,FALSE);}
    }
    void syncTrail(){
        auto key=book.autoSaveHash?Book::hexHash(book.autoSaveHash):L"slot"+std::to_wstring(book.activeSlot);
        auto file=!book.hasProfile() || book.waitingForSave || directory.empty()?std::filesystem::path{}:
            directory/(L"trail-"+key+L".txt");
        if(desk.lineup.sync(book,art,teamFolder()))desk.lineup.resetProfile();
        if(file==trailPath)return;
        journey.load(book,art,teamFolder());
        desk.hide(hwnd,true);desk.reset();desk.recent.clear();desk.picker={};desk.plans={};forgetTools();treePreview={};
        if(lastWish && lastWish->fromTree)lastWish.reset();
        trailPath=file;storedTrail={};itinerary={};trailFixed=trailView=trailError=false;
        rises.clear();riseGeneration=riseRevision=0;riseRow=0;trailTrial=0;
        std::error_code ec;
        if(!file.empty() && std::filesystem::exists(file,ec))trailError=!storedTrail.load(file,book);
        if(ec)trailError=true;
    }
    Exploration& trailSettings(){
        if(!book.hasProfile() || book.waitingForSave){
            treePreview.catalog(book);return treePreview;
        }
        exploration.sync(book,directory);
        if(!exploration.manual)exploration.catalog(book);
        return exploration;
    }
    HuntAccess trailAccess(){return trailSettings().access(true);}
    void makeTrail(Species id){
        trailTrial=0;
        Snapshot empty{};
        itinerary.build(book,frozen?*frozen:empty,pins,art.skillCtx,trailAccess(),id,!pins.counts.contains(id));
        trailFixed=false;
    }
    field::Pins trialGoals(Species id)const{
        field::Pins goalsOnly;goalsOnly.counts[id]=1;
        if(trailTrial==1 && pins.monsterSkills.contains(id))goalsOnly.monsterSkills[id]=pins.monsterSkills.at(id);
        return goalsOnly;
    }
    Book trialBook()const{
        Book single=book;
        single.chosen.clear();single.priority=0;single.preference=0;single.dirty=true;
        single.parentIds.clear();single.parentAllocations.clear();single.skillRoutes.clear();
        return single;
    }
    bool previewG=false;
    int trainingPage=0,routeRecipePage=0;
    uint64_t estimateRevision=0;
    std::array<RouteEstimate,4> estimates;
    std::function<void(int)> onProfileChanged;
    static constexpr const wchar_t* prefs[]={L"均衡",L"少配种",L"省材料",L"直接抓"};
    Options opts;
    bool editLabels=false,quickOpen=false,gameAdjustments=false;
    Tag currentTag=Tag::material;
    HANDLE flatMap=nullptr;
    volatile uint32_t* flatView=nullptr;
    bool liveCurve=false;
    companion::ring::Connection ringLink;
    int ringStatus=0;
    void publishRing(){
        if(liveCurve && !offline)ringLink.send(opts.ringMinutes);
    }
    int draggingSlider=0,dragValue=0;
    bool adjusting()const{return tab==settings && gameAdjustments && !trailView && !editLabels && !choosingOption();}
    int curveValue()const{return draggingSlider==curveSlider?dragValue:opts.curvePct;}
    int cooldownValue()const{return draggingSlider==ringSlider?dragValue:opts.ringMinutes;}
    ~Controls(){if(flatView)UnmapViewOfFile(const_cast<uint32_t*>(flatView));if(flatMap)CloseHandle(flatMap);}
    void publishFlat(){
        // Offline browsing and test fixtures must never publish their own
        // display defaults into a running game's curve channel.
        if(!liveCurve || offline)return;
        if(!flatView){
            flatMap=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(uint32_t),L"Local\\DQM4.Companion.flat.1");
            if(flatMap)flatView=static_cast<volatile uint32_t*>(MapViewOfFile(flatMap,FILE_MAP_WRITE,0,0,sizeof(uint32_t)));
        }
        if(flatView)*flatView=uint32_t(std::clamp(curveValue(),0,100));
    }
    void applyAdjustment(int slider,int value){
        if(!adjusting())return;
        if(slider==curveSlider && value>=0 && value<=curveScale.limit){
            opts.curvePct=value;publishFlat();
        }else if(slider==ringSlider && value>=0 && value<=ringScale.limit){
            opts.ringMinutes=value;publishRing();
        }else return;
        saveError=!opts.save(directory/L"display.ini");
        if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
    }
    void previewAdjustment(int x){
        if(!draggingSlider)return;
        int value=(draggingSlider==curveSlider?curveScale:ringScale).valueAt(x);
        if(value==dragValue)return;
        dragValue=value;
        // Crossing zero while dragging must not clear a running cooldown.
        if(draggingSlider==curveSlider)publishFlat();
        if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
    }
    void finishAdjustment(bool commit){
        if(!draggingSlider)return;
        int slider=draggingSlider;
        draggingSlider=0;
        if(hwnd && GetCapture()==hwnd)ReleaseCapture();
        if(commit && adjusting())applyAdjustment(slider,dragValue);
        else if(slider==curveSlider)publishFlat();
        if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
    }
    HWND hwnd=nullptr,game=nullptr;
    bool (*keyHeld)(int)=[](int key){return GetKeyState(key)<0;};
    int hover=-1;
    std::wstring stockStamp;
    bool saveError=false,offline=false,reserveSaveError=false,reserveLoadError=false;
    bool inRanch()const{return tab==nearby && (offline || ranchView!=showField);}
    bool inAdvisor()const{return advisorOpen && inRanch();}
    bool searchable()const{return !trailView && !selected && !inAdvisor() && (tab==dex || tab==medals || tab==skills || inRanch());}
    std::wstring& searchTerm(){
        return tab==nearby?ranchQuery:tab==medals?spotQuery:tab==skills?skillQuery:query;
    }
    std::vector<JournalPage> history;
    int cursor=-1;
    Book book;
    Profiles art;
    Species tracked=0;
    void selectRow(int index){
        if(index<0 || index>=int(ids.size()))return;
        locked=!(locked && previewId==ids[index]);previewId=ids[index];cursor=-1;hover=-1;
    }
    static std::wstring skillSearchText(std::wstring value){
        for(auto& ch:value){
            if(ch>=L'！' && ch<=L'～')ch=wchar_t(ch-0xfee0);
            if(ch>=L'a' && ch<=L'z')ch=wchar_t(ch-L'a'+L'A');
        }
        return value;
    }
    bool fits(Species id,const Entry& e,const std::wstring& termQuery,int size=0)const{
        if(art.skillCtx.talents.contains(termQuery)){
            const auto& owners=art.skillCtx.talents.at(termQuery).owners;
            if(!owners.empty())return std::find(owners.begin(),owners.end(),id)!=owners.end();
        }
        const auto common=wide(e.label)+L" "+Book::family(e.family)+L" "+wide(e.rank)+L" "+e.notice;
        std::wistringstream words(termQuery);
        std::vector<std::wstring> placeTerms;
        for(std::wstring term;words>>term;){
            if(auto typo=term.find(L"危笑");typo!=std::wstring::npos)term[typo]=L'微';
            // A complete trait name, including a click in the dex, must not
            // match a different trait or an identically named skill milestone.
            const auto trait=skillSearchText(term);
            if(art.traitDesc.contains(trait)){
                if(!art.matchesTrait(id,trait,size,true))return false;
                continue;
            }
            if(term.starts_with(L"#") || term.starts_with(L"No.") || term.find_first_not_of(L"0123456789")==std::wstring::npos){
                if(term.starts_with(L"No."))term.erase(0,3);
                if(!term.empty() && term.size()<3 && !term.starts_with(L"#"))term.insert(0,3-term.size(),L'0');
                if(term==L"#"+std::to_wstring(id-Book::offset) || term==e.number)continue;
                return false;
            }
            if(common.find(term)!=std::wstring::npos || art.matches(id,term,size))continue;
            placeTerms.push_back(term);
        }
        if(placeTerms.empty())return true;
        for(auto& location:e.locations)
            if(std::all_of(placeTerms.begin(),placeTerms.end(),[&](auto& term){return location.find(term)!=std::wstring::npos;}))return true;
        return false;
    }
    bool notifyMedals=true,containerFeed=false,medalFocus=false,showPlants=true,trackingMouse=false;
    treasure::Diagnostics scan{};
    unsigned stars=0,questions=0,roots=0,flowers=0;
    bool updateScan(bool connected,const treasure::Frame& frame,treasure::Diagnostics info){
        unsigned goldCount=0,pendingCount=0,rootCount=0,flowerCount=0;
        if(connected){
            for(uint32_t i=0;i<frame.count && i<128;++i){
                auto& a=frame.items[i];
                if(a.state!=treasure::State::available)continue;
                if(a.kind==treasure::Kind::root)++rootCount;
                else if(a.kind==treasure::Kind::flower)++flowerCount;
                else if(a.reward==treasure::Reward::medal)++goldCount;
                else if(a.reward==treasure::Reward::unknown)++pendingCount;
            }
        }else info={};
        bool changed=containerFeed!=connected || scan!=info || stars!=goldCount || questions!=pendingCount || roots!=rootCount || flowers!=flowerCount;
        scan=info;stars=goldCount;questions=pendingCount;roots=rootCount;flowers=flowerCount;containerFeed=connected;
        return changed;
    }
    std::wstring scanSummary() const {
        if(offline)return L"原野探索  ·  离线";
        if(!containerFeed)return L"原野探索  ·  等待原野数据";
        if(scan.version && !scan.actors)return L"原野已连接  ·  暂未发现探索物";
        if(scan.version && !scan.layout)return L"检测到物件  ·  状态暂不可读";
        std::wstring s=L"视野内  ★ "+std::to_wstring(stars)+L" 徽章";
        if(roots || flowers)s+=L"  ·  "+std::to_wstring(roots)+L" 树根  ·  "+std::to_wstring(flowers)+L" 花";
        else s+=L"  ·  "+std::to_wstring(questions)+L" 待调查";
        return s;
    }
    std::wstring scanTip() const {
        if(offline)return L"进入游戏后，自动高亮未浇水的树根、花与小徽章。";
        if(!containerFeed)return L"请回到原野，并确认已加载新版插件。";
        if(scan.version && !scan.actors)return L"靠近拾取物、罐子、宝箱或生命树根与花。";
        if(scan.version && !scan.layout)return L"已暂停标记，可继续使用左侧地点线索。";
        if(containerMode==0 && !showPlants)return L"容器与树根标记均已关闭。点击下方按钮开启。";
        if(scan.version && !scan.fixed && !scan.random)return containerMode==1?
            L"奖励表未就绪。「仅徽章」会隐藏待调查物件。":L"奖励表未就绪，暂时无法确认小徽章。";
        if(containerMode==1 && questions)return L"待调查已隐藏。树根与花浇水后会自动消失。";
        return L"金星=小徽章，青绿=树根，樱粉=树花（浇水后隐藏）。";
    }
    int containerMode=1;
    int spotView=0;
    int& skillState(){return (bindMonster || bindUnit)?loadoutFilter:wishlistFilter;}
    static constexpr const wchar_t* effects[]={L"全部",L"回血",L"回MP",L"复活",L"解异常",L"强化",L"防护",L"攻击",L"弱化",L"控制",L"即死",L"被动"};
    static constexpr const wchar_t* scopes[]={L"全部",L"全体",L"单体",L"自身",L"随机"};
    static_assert(setSpotSource+3<=setEffect && setEffect+std::size(effects)<=setScope);
    struct SkillMatch {
        unsigned mask=0;
        int first=-1,count=0,sp=INT_MAX,mp=INT_MAX;
        bool delayed=false,hasSource=false,wild=false,passive=false;
        bool confirmed=false,confirmedReserved=false;
        int confirmedSp=-1;
        Species confirmedSpecies=0;
        uint32_t confirmedUid=0;
        void consider(int index,int points,const Profiles::Ability* ability,int order){
            const int cost=ability?ability->fixedMp():INT_MAX;
            const bool later=ability && ability->tags.contains(L"下回合");
            const bool noCostField=!ability || ability->cost.empty();
            bool better=order==leastMP?std::tie(cost,noCostField,points)<std::tie(mp,passive,sp):
                        order==leastSP?points<sp:std::tie(later,points)<std::tie(delayed,sp);
            if(first<0 || better){
                first=index;sp=points;mp=cost;delayed=later;passive=noCostField;
            }
        }
    };
    std::vector<SkillMatch> skillMatches;
    uint64_t costRevision=0;
    std::map<std::wstring,Book::Acquisition> skillCosts;
    // Keep ordinary skill/recipe keywords separate from conditions on a single learned move.
    struct SkillSearch {
        std::vector<std::wstring> targets,tags,words;
        std::wstring move;
        bool byMove()const{return !move.empty() || !targets.empty() || !tags.empty();}
        SkillSearch(const std::wstring& query,const Profiles& art){
            auto phrase=query;
            for(std::wstring_view prefix:{L"我想要",L"我想找",L"想找",L"想要"}){
                if(phrase.starts_with(prefix) && phrase.size()>prefix.size()){
                    phrase.erase(0,prefix.size());
                    break;
                }
            }
            if(art.abilities.contains(phrase)){move=phrase;return;}
            static const std::map<std::wstring,std::wstring> aliases={
                {L"群奶",L"全体回血"},{L"群疗",L"全体回血"},{L"群攻",L"全体攻击"},{L"单奶",L"单体回血"},
                {L"回HP",L"回血"},{L"恢复生命",L"回血"},{L"加血",L"回血"},{L"治疗",L"回血"},{L"奶",L"回血"},{L"补血",L"回血"},
                {L"恢复HP",L"回血"},{L"回复HP",L"回血"},{L"HP恢复",L"回血"},{L"HP回复",L"回血"},
                {L"回蓝",L"回MP"},{L"恢复MP",L"回MP"},{L"回复MP",L"回MP"},{L"MP恢复",L"回MP"},
                {L"解除中毒",L"解毒"},{L"伤害",L"攻击"},{L"解除异常",L"解异常"},{L"净化",L"解异常"},{L"睡眠",L"沉睡"}
            };
            std::wistringstream input(phrase);
            std::wstring nextWord;
            input>>nextWord;
            while(!nextWord.empty()){
                std::wstring word=nextWord;
                nextWord.clear();input>>nextWord;
                if(auto it=aliases.find(word);it!=aliases.end())word=it->second;
                if(word.starts_with(L"给全队") || word.starts_with(L"给全体"))word.erase(0,1);
                for(const std::wstring prefix:{L"我方全体",L"敌方全体",L"我方单体",L"敌方单体",L"全队",L"群体",L"全员",L"全体",L"单体",L"自身",L"随机"}){
                    if(!word.starts_with(prefix))continue;
                    targets.push_back(prefix==L"全队" || prefix==L"群体" || prefix==L"全员"?L"全体":prefix);
                    word.erase(0,prefix.size());
                    break;
                }
                if(word.empty())continue;
                // Allow spaces around stat names, e.g. 全体回 HP or MP 恢复.
                if(!nextWord.empty() && (word==L"HP" || word==L"MP" || nextWord==L"HP" || nextWord==L"MP") &&
                   aliases.contains(word+nextWord)){
                    word+=nextWord;
                    nextWord.clear();input>>nextWord;
                }
                if(auto it=aliases.find(word);it!=aliases.end())word=it->second;
                if(!targets.empty() && (word==L"恢复" || word==L"回复"))word=L"回血";
                if(art.effectTags.contains(word))tags.push_back(word);
                else words.push_back(word);
            }
        }
    };
    bool matchSkill(const Profiles::TalentInfo& ti,const SkillSearch& searchTerms,SkillMatch& match)const{
        const bool constrained=skillEffect || skillScope || searchTerms.byMove();
        std::vector<std::wstring> moveWords;
        if(!searchTerms.words.empty()){
            auto index=skillSearchText(ti.name+L" "+ti.evo+(constrained?L"":L" "+ti.summary));
            for(const auto& term:searchTerms.words)
                if(index.find(term)==std::wstring::npos)moveWords.push_back(term);
        }
        // Cost sorts can also compare whole trees. Keep the same matches as ordinary browsing.
        if(!constrained && moveWords.empty()){
            if(skillSort==leastSP || skillSort==leastMP){
                for(int i=0;i<int(ti.steps.size());++i){
                    const auto& step=ti.steps[i];
                    const auto it=art.abilities.find(step.effect);
                    match.consider(i,step.sp,it==art.abilities.end()?nullptr:&it->second,skillSort);
                }
                if(match.first>=0){match.count=1;match.mask=1u<<match.first;}
            }
            return true;
        }
        for(int i=0;i<int(ti.steps.size());++i){
            const auto& step=ti.steps[i];
            if(!searchTerms.move.empty() && searchTerms.move!=step.effect)continue;
            auto it=art.abilities.find(step.effect);
            if(it==art.abilities.end())continue;
            const auto& a=it->second;
            if(skillEffect && !a.tags.contains(effects[skillEffect]))continue;
            if(skillScope && a.target.find(scopes[skillScope])==std::wstring::npos)continue;
            if(std::any_of(searchTerms.targets.begin(),searchTerms.targets.end(),[&](const auto& t){return a.target.find(t)==std::wstring::npos;}))continue;
            if(std::any_of(searchTerms.tags.begin(),searchTerms.tags.end(),[&](const auto& t){return !a.tags.contains(t);}))continue;
            if(!moveWords.empty()){
                auto index=skillSearchText(step.effect+L" "+a.kind+L" "+a.target+L" "+a.description);
                if(std::any_of(moveWords.begin(),moveWords.end(),[&](const auto& t){return index.find(t)==std::wstring::npos;}))continue;
            }
            match.mask|=1u<<i;
            ++match.count;
            match.consider(i,step.sp,&a,skillSort);
        }
        return match.count>0;
    }
    std::wstring skillMatchLine(int index)const{
        const auto& match=skillMatches[index];
        const auto& ti=art.talentInfo.at(art.talentOrder[index]);
        const auto& step=ti.steps[match.first];
        const auto a=art.stepEffect(ti,match.first);
        auto line=std::to_wstring(step.sp)+L" SP  "+step.effect;
        if(skillSort==leastMP){
            line=(a.cost.empty()?a.kind:a.cost)+L"  "+step.effect+L"  ·  "+std::to_wstring(step.sp)+L" SP";
        }else if(!a.cost.empty())line+=L"  ·  "+a.cost;
        if(match.delayed)line+=L"  ·  下回合生效";
        if(match.count>1)line+=L"  ·  另 "+std::to_wstring(match.count-1)+L" 招";
        return line;
    }
    // Counts include the search and other filters, excluding each group's own selection.
    std::array<int,5> sourceCounts{};
    std::array<int,3> stateCounts{};
    static constexpr const wchar_t* skillSources[]={L"全部技能",L"固有技能",L"随机技能",L"合成/进化",L"奖励技能"};
    static constexpr const wchar_t* spotSources[]={L"全部线索",L"固定和任务",L"随机容器"};
    bool potsOnly=false;
    void readMedals(){
        std::ifstream in(directory/L"medals.ini");
        if(!(in>>tracked>>notifyMedals) || tracked>std::size(spots)){tracked=0;notifyMedals=true;}
        int saved=1;containerMode=(in>>saved && saved>=0 && saved<=2)?saved:1;
        int plants=1;showPlants=(in>>plants)?(plants!=0):true;
    }
    int routeSkillIdx=-1,routePillOffset=0;
    bool filterOpen=false,sortOpen=false,treeView=true,hoverSkill=false,routeFocusOnly=false;
    std::wstring hoverTrait;
    std::vector<std::wstring> skillDrillStack;
    std::vector<size_t> routeRowMap;
    int activeDexFilters() const { return (view!=0)+(rankFilter!=0)+(familyFilter!=0); }
    int orderCount()const{
        return tab==skills?int(std::size(skillOrders)):tab==dex?int(std::size(dexOrders)):0;
    }
    int& currentOrder(){return tab==skills?skillSort:sortMode;}
    Species routeTarget=0;
    std::wstring spotQuery;
    std::vector<int> skillIds;
    struct StatLeader {
        Species id=0;
        int cap=0,ties=0;
    };
    std::array<StatLeader,6> statLeaders{};
    void updateStatLeaders(){
        statLeaders={};
        for(Species id:ids){
            auto it=art.profiles.find(id);
            if(it==art.profiles.end())continue;
            for(size_t k=0;k<statLeaders.size();++k){
                int cap=it->second.cap[k];
                auto& leader=statLeaders[k];
                if(!leader.id || cap>leader.cap)leader={id,cap,1};
                else if(cap==leader.cap)++leader.ties;
            }
        }
    }
    int searchTab=0;
    void previewTalent(int index,bool click){
        if(!replacement.empty() && !click)return;
        if(click)replacement.clear();
        if(click){
            skillLocked=filterOpen || sortOpen || !skillLocked || previewSkill!=index;
            previewSkill=index;
            if(sortOpen){act(sortMenu);return;}
            if(filterOpen){act(filter);return;}
        }else{
            if(skillLocked || previewSkill==index)return;
            previewSkill=index;
        }
        if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
    }
    bool restoringQuery=false;
    HWND search=nullptr;
    WNDPROC editProc=nullptr;
    void preferences(){
        std::ofstream out(directory/L"route.ini");
        out<<book.preference<<" "<<book.priority<<"\n";
        for(auto [id,index]:book.chosen)out<<id<<" "<<index<<"\n";
        out.close();
        saveError=!out;
        book.dirty=true;
    }
    std::wstring wishName(Species id)const{
        if(book.entries.contains(id))return book.name(id);
        if(names.contains(id))return wide(names.at(id));
        if(pins.labels.contains(id))return wide(pins.labels.at(id));
        return L"#"+std::to_wstring(id);
    }
    // All wishlist entry points share one undo step, including a monster's build and priority.
    void editWish(int action,Species id,bool fromTree=false){
        WishEdit edit{pins,book.priority,tab,bindMonster,{}};
        edit.fromTree=fromTree;
        if(action==undoWish){
            if(!lastWish)return;
            pins=std::move(lastWish->before);
            book.priority=lastWish->priority;
            lastWish.reset();
            if(!fromTree && bindMonster && !pins.counts.contains(bindMonster))returnToPage();
        }else if(action==prioritize){
            if(!pins.counts.contains(id))return;
            book.priority=book.priority==id?0:id;
            edit.message=(book.priority?L"优先规划  ":L"取消优先  ")+wishName(id);
        }else if(action>=inc && action<=remove){
            if(!id)return;
            const bool had=pins.counts.contains(id);
            if(!had && action!=inc)return;
            const auto name=wishName(id);
            if(action==remove){pins.counts.erase(id);pins.monsterSkills.erase(id);}
            else if(action==dec)pins.edit(id,-1);
            else if(!had){
                pins.counts[id]=std::clamp((frozen?frozen->lookup(id).owned.value_or(0):0)+1,1,999);
                if(names.contains(id))pins.labels[id]=names[id];
            }else if(pins.counts.at(id)<999)pins.edit(id,1);
            else return;
            if(!pins.counts.contains(id)){
                if(book.priority==id)book.priority=0;
                edit.message=L"已移除  "+name+(edit.before.monsterSkills.contains(id)?L" 和配招":L"");
            }else edit.message=(had?L"目标数量  ":L"已加入愿望单  ")+name+L" × "+std::to_wstring(pins.counts.at(id));
        }else if(action==replaceSlot){
            if(replacement.empty() || !pins.monsterSkills.contains(bindMonster) ||
               id>=pins.monsterSkills.at(bindMonster).size() || pins.hasMonsterSkill(bindMonster,replacement))return;
            auto& slot=pins.monsterSkills.at(bindMonster)[id];
            edit.message=L"已替换  "+slot+L" → "+replacement;
            slot=replacement;
        }else{
            std::wstring name;
            if(action==removeSkillGoal && id<pins.skills.size())name=pins.skills[id];
            else if(action==innateWish && art.innateSkill.contains(id))name=art.innateSkill.at(id);
            else if(action==toggleSkillGoal && previewSkill>=0 && previewSkill<int(art.talentOrder.size()))
                name=art.talentOrder[previewSkill];
            else return;
            if(action==toggleSkillGoal && bindMonster){
                if(!pins.counts.contains(bindMonster))return;
                if(!pins.toggleMonsterSkill(bindMonster,name)){
                    replacement=name;
                    cursor=-1;
                    return;
                }
                edit.message=(pins.hasMonsterSkill(bindMonster,name)?L"已选用  ":L"已取消选用  ")+name;
            }else{
                pins.toggleSkill(name);
                edit.message=(pins.hasSkill(name)?L"已加入愿望单  ":L"已移除技能  ")+name;
            }
        }
        const auto previous=edit.before.allWantedSkills();
        if(routeSkillIdx>=0){
            const auto wanted=pins.allWantedSkills();
            auto it=routeSkillIdx<int(previous.size())?std::find(wanted.begin(),wanted.end(),previous[routeSkillIdx]):wanted.end();
            routeSkillIdx=it==wanted.end()?-1:int(it-wanted.begin());
            if(routeSkillIdx<0)skillDrillStack.clear();
        }
        bool ok=true;
        if(wishSaveError || edit.before.counts!=pins.counts)ok=pins.save(directory/L"targets.txt");
        if(wishSaveError || edit.before.skills!=pins.skills || edit.before.monsterSkills!=pins.monsterSkills)
            ok=pins.saveSkills(directory/L"skills.txt") && ok;
        if(wishSaveError || edit.priority!=book.priority){preferences();ok=ok && !saveError;}
        wishSaveError=!ok;
        book.dirty=true;
        if(action!=undoWish)lastWish=std::move(edit);
        cursor=-1;
    }
    void applyGoalBundle(const std::wstring& bundleName,
                         const std::vector<std::pair<Species,std::vector<std::wstring>>>& items,bool useCurrent=false,bool syncSkills=false){
        WishEdit edit{pins,book.priority,tab,bindMonster,{}};
        int addedMonsters=0,addedSkills=0;
        for(const auto& [sid,skList]:items){
            if(!book.entries.contains(sid))continue;
            if(!pins.counts.contains(sid)){
                pins.counts[sid]=useCurrent?1:std::clamp((frozen?frozen->lookup(sid).owned.value_or(0):0)+1,1,999);
                if(names.contains(sid))pins.labels[sid]=names[sid];
                ++addedMonsters;
            }
            if(syncSkills && !skList.empty())pins.monsterSkills.erase(sid);
            for(const auto& skName:skList){
                if(!art.talentInfo.contains(skName))continue;
                if(!pins.hasMonsterSkill(sid,skName) && pins.toggleMonsterSkill(sid,skName))++addedSkills;
            }
        }
        edit.message=L"已加入「"+bundleName+L"」("+std::to_wstring(addedMonsters)+L"怪 / "+
                     std::to_wstring(addedSkills)+L"技能)  ·  可 Ctrl+Z 撤销";
        bool ok=true;
        if(wishSaveError || edit.before.counts!=pins.counts)ok=pins.save(directory/L"targets.txt");
        if(wishSaveError || edit.before.skills!=pins.skills || edit.before.monsterSkills!=pins.monsterSkills)
            ok=pins.saveSkills(directory/L"skills.txt") && ok;
        wishSaveError=!ok;
        book.dirty=true;
        lastWish=std::move(edit);
        cursor=-1;
    }
    std::shared_ptr<const Snapshot> frozen;
    std::vector<Species> ids;
    std::map<Species,int> ranchAvailable;
    std::map<Species,std::string> names;
    float zoom=1;
    bool opened() const { return desk.opened() || (hwnd && IsWindowVisible(hwnd) && !IsIconic(hwnd)); }
    void openMonsterPlan(Species id){
        if(!book.entries.contains(id))return;
        enterPage(routes);advisorOpen=false;
        routeTarget=id;routeSkillIdx=-1;treeView=true;
        routeRecipeOpen=preferenceOpen=trainingOpen=false;
        routeFocusOnly=true;routePillOffset=int(std::distance(pins.counts.begin(),pins.counts.find(id)));routeRecipePage=0;
        skillDrillStack.clear();page=0;cursor=hover=-1;
        populate();
    }
    Species deskGoal()const{
        if(!itinerary.nodes.empty())return itinerary.nodes.front().id;
        if(!storedTrail.nodes.empty())return storedTrail.nodes.front().id;
        if(book.priority && pins.counts.contains(book.priority) && book.entries.contains(book.priority))return book.priority;
        return pins.counts.size()==1 && book.entries.contains(pins.counts.begin()->first)?pins.counts.begin()->first:0;
    }
    const wchar_t* treeReturnLabel()const{
        if(treeIsRoot)return L"关闭合成树";
        if(inAdvisor())return riseView?L"‹  返回牧场升阶":stageView?L"‹  返回阶段蓝图":L"‹  返回配队";
        if(inRanch())return L"‹  返回牧场";
        if(tab==goals || tab==routes)return L"‹  返回规划";
        if(tab==dex || tab==skills)return L"‹  返回图鉴";
        return L"‹  返回手记";
    }
    void startTrail(Trail nextTree,bool fixed,bool proposal){
        if(nextTree.nodes.empty())return;
        forgetTools();
        desk.park(*this);
        itinerary=std::move(nextTree);trailFixed=fixed;trailTrial=0;trailView=true;
        desk.reset();desk.proposal=proposal;
        if(search)ShowWindow(search,SW_HIDE);
        desk.present(*this,false);
    }
    void launchRecommendation(Species id,const std::vector<std::wstring>& skills,bool track,
                              const std::optional<RanchBuild>& build={},std::wstring primary={},bool coreOnly=false){
        if(!book.entries.contains(id))return;
        if(track){
            applyGoalBundle(book.name(id),{{id,skills}},build && !build->depth(),true);
            populate();
        }
        const bool shorter=coreOnly && !track && !skills.empty();
        auto active=skills;
        if(shorter)active.resize(1);
        Trail result;
        if(!build || !result.follow(book,art.skillCtx,id,build->mid,build->stock,active)){
            Snapshot empty{};
            const auto& snap=frozen?*frozen:empty;
            if(track)result.build(book,snap,pins,art.skillCtx,trailAccess(),id);
            else{
                auto preview=book;auto wishes=pins;
                if(!wishes.counts.contains(id))wishes.counts[id]=1;
                if(active.empty())wishes.monsterSkills.erase(id);
                else wishes.monsterSkills[id]=active;
                preview.dirty=true;preview.refresh(snap,wishes,&art.skillCtx);
                result.build(preview,snap,wishes,art.skillCtx,trailAccess(),id);
            }
        }
        if(!skills.empty() && !result.nodes.empty()){
            if(primary.empty() && build && !build->moves.empty())primary=build->moves.front().move;
            result.aim={shorter?Trail::practical:Trail::complete,skills,skills.front(),primary,0};
            result.aim=TrailWork::goal(art,result);
        }
        startTrail(std::move(result),false,!track);
    }
    Species activeRouteMonster()const{
        if(routeSkillIdx>=0)return 0;
        if(routeTarget && pins.counts.contains(routeTarget) && book.entries.contains(routeTarget))return routeTarget;
        if(book.priority && pins.counts.contains(book.priority) && book.entries.contains(book.priority))return book.priority;
        for(const auto& [pid,_]:pins.counts)if(book.entries.contains(pid))return pid;
        return 0;
    }
    bool isRouteSkillActive()const{
        auto sk=pins.allWantedSkills();
        return routeSkillIdx>=0 && routeSkillIdx<int(sk.size());
    }
    bool choosingOption()const{return quickOpen || filterOpen || sortOpen || trainingOpen || advisorOpen || preferenceOpen || profileOpen || !replacement.empty();}
    bool canUndoWish()const{
        return lastWish && !choosingOption() && (tab==goals ||
               (lastWish->fromTab==tab && lastWish->fromBuild==bindMonster && !bindUnit));
    }
    void positionSearch()const{
        if(!search)return;
        int x=61,w=133;
        if(tab==medals){x=61;w=offline?197:130;}
        else if(inRanch()){x=61;w=189;}
        else if(tab==dex || tab==skills){x=162;w=82;}
        MoveWindow(search,int(x*zoom),int(149*zoom),int(w*zoom),int(21*zoom),TRUE);
    }
    void populate(){
        syncTrail();
        if(book.dirty && !desk.lineup.rows.empty())desk.lineup.protect(book);
        desk.checks.clear();desk.picker.invalidate();
        if(desk.opened())InvalidateRect(desk.window,nullptr,FALSE);
        art.hoverStep=-1;
        int previousSkill=previewSkill;
        ids.clear();sourceCounts.fill(0);stateCounts.fill(0);
        Snapshot empty{};
        const auto& snap=frozen?*frozen:empty;
        book.refresh(snap,pins,&art.skillCtx);
        if(frozen && (offline || book.liveRanch))journey.observe(book,art,GetTickCount64());
        if(preferenceOpen && estimateRevision!=book.revision){
            estimates=book.compareRoutes(snap,pins,&art.skillCtx);
            estimateRevision=book.revision;
        }
        if(search){
            if(searchable() && searchTab!=tab){
                restoringQuery=true;searchTab=tab;
                positionSearch();
                SetWindowTextW(search,searchTerm().c_str());
                const wchar_t* cue=tab==medals?L"搜索地点、容器   Ctrl+F":tab==skills?L"技能或效果，如群奶":L"名字、技能、地点";
                SendMessageW(search,0x1501,TRUE,reinterpret_cast<LPARAM>(cue));
                restoringQuery=false;
            }
            ShowWindow(search,searchable()?SW_SHOWNOACTIVATE:SW_HIDE);
            if(!searchable())SetFocus(hwnd);
        }
        if(tab==dex){
            static const char* rankKeys[]={"","G","F","E","D","C","B","A","S","X"};
            static const char* famKeys[]={"","slime","dragon","nature","beast","material","demon","undead","mystery"};
            if(selected){
                ids.resize(book.entries.at(selected).recipes.size(),selected);
            }else{
                for(auto& [id,e]:book.entries){
                    auto st=snap.lookup(id);
                    if(view==1 && st.record!=Record::unseen && st.record!=Record::seen)continue;
                    if(view==2 && st.owned.value_or(0)<=0)continue;
                    if(view==3 && !book.plan.missing.contains(id))continue;
                    if(view==4 && st.owned)continue;
                    if(rankFilter>0 && rankFilter<10 && e.rank!=rankKeys[rankFilter])continue;
                    if(familyFilter>0 && familyFilter<9 && e.family!=famKeys[familyFilter])continue;
                    if(!query.empty() && !fits(id,e,query))continue;
                    ids.push_back(id);
                }
                auto priority=[&](Species id){
                    if(sortMode==dexRanch)return int(snap.lookup(id).owned.value_or(0)>0);
                    if(sortMode && art.profiles.contains(id))return art.profiles.at(id).cap[sortMode-1];
                    return 0;
                };
                std::stable_sort(ids.begin(),ids.end(),[&](Species a,Species b){
                    int va=priority(a),vb=priority(b);
                    return va!=vb?va>vb:book.entries.at(a).number<book.entries.at(b).number;
                });
                if(sortOpen)updateStatLeaders();
            }
        }else if(tab==skills){
            skillIds.clear();
            auto normalized=skillSearchText(skillQuery);
            const SkillSearch terms(normalized,art);
            const bool recommendMoves=skillSort==recommended && (skillEffect || skillScope || terms.byMove());
            if(skillSort==acquisition && costRevision!=book.revision){
                skillCosts=book.acquisitionCosts(snap,art.skillCtx);
                costRevision=book.revision;
            }
            skillMatches.assign(art.talentOrder.size(),SkillMatch{});
            for(int i=0;i<int(art.talentOrder.size());++i){
                const auto& tn=art.talentOrder[i];
                const auto& ti=art.talentInfo.at(tn);
                const auto& node=art.skillCtx.talents.at(tn);
                if(!matchSkill(ti,terms,skillMatches[i]))continue;
                const int source=node.kind==SkillNode::random?2:node.kind==SkillNode::reward?4:
                    !node.inputs.empty()?3:!ti.owners.empty()?1:0;
                const auto* activeUnit=bindUnit?book.findUnit(bindUnit):nullptr;
                const int state=(activeUnit?activeUnit->hasSkill(tn):bindMonster?pins.hasMonsterSkill(bindMonster,tn):pins.hasSkill(tn))?1:2;
                bool matchState=!skillState() || skillState()==state;
                bool matchSource=!skillFilter || skillFilter==source;
                if(matchState){++sourceCounts[0];if(source)++sourceCounts[source];}
                if(matchSource){++stateCounts[0];++stateCounts[state];}
                if(!matchSource || !matchState)continue;
                // A species count can suggest an innate source, never an individual's skills.
                skillMatches[i].hasSource=node.kind==SkillNode::basic && book.sourceStock(node,snap)>0;
                auto conf=book.confirmSkill(tn,frozen?frozen.get():nullptr);
                skillMatches[i].confirmed=conf.usableCount>0;
                skillMatches[i].confirmedReserved=!skillMatches[i].confirmed && conf.reservedCount>0;
                skillMatches[i].confirmedSp=conf.bestSp;
                skillMatches[i].confirmedSpecies=conf.bestSpecies;
                skillMatches[i].confirmedUid=conf.bestUid;
                if(recommendMoves && node.kind==SkillNode::basic)
                    skillMatches[i].wild=std::any_of(node.owners.begin(),node.owners.end(),[&](Species id){
                        return book.entries.contains(id) && !book.entries.at(id).locations.empty();
                    });
                skillIds.push_back(i);
            }
            if(recommendMoves || (skillSort!=recommended && skillSort!=catalogOrder)){
                std::stable_sort(skillIds.begin(),skillIds.end(),[&](int i,int j){
                    const auto& a=skillMatches[i];
                    const auto& b=skillMatches[j];
                    if(skillSort==acquisition)
                        return skillCosts.at(art.talentOrder[i]).rank()<skillCosts.at(art.talentOrder[j]).rank();
                    if(skillSort==leastSP)return std::tie(a.sp,a.mp)<std::tie(b.sp,b.mp);
                    if(skillSort==leastMP)return std::tie(a.mp,a.passive,a.sp)<std::tie(b.mp,b.passive,b.sp);
                    if(skillSort==ranchFirst){
                        int ra=a.confirmed?2:a.hasSource?1:0;
                        int rb=b.confirmed?2:b.hasSource?1:0;
                        return ra>rb;
                    }
                    return std::tuple{!a.confirmed,!a.hasSource,!a.wild,a.delayed,a.sp,a.mp}<
                           std::tuple{!b.confirmed,!b.hasSource,!b.wild,b.delayed,b.sp,b.mp};
                });
            }
            if(skillSort==recommended && !normalized.empty()){
                auto exact=std::find_if(skillIds.begin(),skillIds.end(),[&](int i){return skillSearchText(art.talentOrder[i])==normalized;});
                if(exact!=skillIds.end())std::rotate(skillIds.begin(),exact,exact+1);
            }
            ids.resize(skillIds.size());
            if(skillIds.empty())previewSkill=-1;
            else{
                int first=std::clamp(page,0,(int(skillIds.size())-1)/perPage)*perPage;
                auto begin=skillIds.begin()+first;
                auto end=skillIds.begin()+std::min(int(skillIds.size()),first+perPage);
                if(std::find(begin,end,previewSkill)==end)previewSkill=*begin;
            }
        }else if(tab==routes){
            routeRowMap.clear();
            std::wstring activeGroup;
            std::set<std::wstring> boundGroups;
            if(routeFocusOnly){
                auto skTargets=pins.allWantedSkills();
                if(routeSkillIdx>=0 && routeSkillIdx<int(skTargets.size())){
                    activeGroup=L"S:"+skTargets[routeSkillIdx];
                }else{
                    Species rt=routeTarget;
                    if(!rt || !pins.counts.contains(rt))rt=(book.priority && pins.counts.contains(book.priority))?book.priority:(pins.counts.empty()?0:pins.counts.begin()->first);
                    if(rt)activeGroup=L"M:"+std::to_wstring(rt);
                    if(rt && pins.monsterSkills.contains(rt))
                        for(const auto& key:pins.monsterSkills.at(rt))boundGroups.insert(L"S:"+key);
                }
            }
            for(size_t i=0;i<book.lines.size();++i){
                if(!activeGroup.empty() && i<book.lineGroup.size() && book.lineGroup[i]!=activeGroup && !boundGroups.contains(book.lineGroup[i]))continue;
                routeRowMap.push_back(i);
            }
            ids.resize(routeRowMap.size());
        }

        if(tab==medals)for(Species i=0;i<std::size(spots);++i){
            bool pot=std::wstring_view(spots[i].hint).find(L"罐子")!=std::wstring_view::npos;
            if(!spotQuery.empty() && (std::wstring(spots[i].area)+spots[i].hint+spots[i].type).find(spotQuery)==std::wstring::npos)continue;
            int source=spots[i].fixed?1:2;
            bool matchSource=!spotView || spotView==source;
            if(matchSource){++stateCounts[0];if(pot)++stateCounts[1];}
            if(potsOnly && !pot)continue;
            ++sourceCounts[0];++sourceCounts[source];
            if(matchSource)ids.push_back(i+1);
        }
        if(inRanch()){
            // Match the material picker, including current party members and every goal's allocations.
            ranchAvailable=Trail::Supply(book,snap,pins,0).available;
            for(const auto& [id,e]:book.entries){
                if(ranchView==showReserves?!book.reserve(id):snap.lookup(id).owned.value_or(0)<=0)continue;
                if(!ranchQuery.empty() && !fits(id,e,ranchQuery))continue;
                ids.push_back(id);
            }
        }else if(tab==nearby && frozen){
            for(auto& a:frozen->visible){
                if(std::find(ids.begin(),ids.end(),a.species)==ids.end())ids.push_back(a.species);
                names[a.species]=a.label;
            }
        } else if(tab==goals){
            if(goalsMode==1){
                ids.resize(pins.skills.size());
                if(pins.skills.empty())previewSkill=-1;
                else{
                    int first=std::clamp(page,0,(int(pins.skills.size())-1)/perPage)*perPage;
                    int curIdx=first;
                    if(previewSkill>=0 && previewSkill<int(art.talentOrder.size())){
                        auto it=std::find(pins.skills.begin(),pins.skills.end(),art.talentOrder[previewSkill]);
                        if(it!=pins.skills.end() && (it-pins.skills.begin())/perPage==first/perPage)curIdx=int(it-pins.skills.begin());
                    }
                    auto it=std::find(art.talentOrder.begin(),art.talentOrder.end(),pins.skills[curIdx]);
                    previewSkill=it!=art.talentOrder.end()?int(it-art.talentOrder.begin()):-1;
                }
            }else{
                for(auto& [id,n]:pins.counts)ids.push_back(id);
            }
        }
        if(previousSkill!=previewSkill)skillLocked=false;
        page=std::clamp(page,0,std::max(0,(int(ids.size())-1)/perPage));
    }
    static float fitZoom(float desired,int workWidth,int workHeight){
        return std::max(.65f,std::min({desired,float(workHeight-30)/height,float(workWidth-30)/width}));
    }
    void applyWindowZoom(HWND owner,bool reposition,bool reveal=true){
        HWND ref=owner && IsWindow(owner)?owner:(hwnd?hwnd:GetDesktopWindow());
        RECT r{};GetWindowRect(ref,&r);
        MONITORINFO mi{};mi.cbSize=sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(ref,MONITOR_DEFAULTTONEAREST),&mi);
        auto work=mi.rcWork;
        float dpi=float(GetDpiForWindow(ref))/96.f;
        float desired=opts.panelZoom>=0.65f?opts.panelZoom:dpi;
        zoom=fitZoom(desired,work.right-work.left,work.bottom-work.top);
        int w=int(width*zoom),h=int(height*zoom);
        positionSearch();
        if(!hwnd)return;
        if(reposition){
            int x=std::clamp(int(r.right)-w-35,int(work.left),std::max(int(work.left),int(work.right)-w));
            int y=std::clamp(int(r.top+r.bottom-h)/2,int(work.top),std::max(int(work.top),int(work.bottom)-h));
            if(offline){x=work.left+(work.right-work.left-w)/2;y=work.top+(work.bottom-work.top-h)/2;}
            SetWindowPos(hwnd,offline?HWND_TOP:HWND_TOPMOST,x,y,w,h,reveal?SWP_SHOWWINDOW:SWP_NOACTIVATE|SWP_NOZORDER);
        }else{
            RECT cur{};GetWindowRect(hwnd,&cur);
            int cx=(cur.left+cur.right)/2,cy=(cur.top+cur.bottom)/2;
            int x=std::clamp(cx-w/2,int(work.left),std::max(int(work.left),int(work.right)-w));
            int y=std::clamp(cy-h/2,int(work.top),std::max(int(work.top),int(work.bottom)-h));
            SetWindowPos(hwnd,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
        }
    }
    void show(HWND owner,std::shared_ptr<const Snapshot> snapshot,bool directTree=false){
        finishAdjustment(false);
        if(trailView && !requestedTab){
            game=owner;frozen=std::move(snapshot);populate();
            if(trailView){SetTimer(hwnd,17,350,nullptr);desk.present(*this,false);return;}
            snapshot=frozen;
        }
        forgetTools();cursor=-1;
        advisorOpen=false;trainingOpen=false;preferenceOpen=false;routeRecipeOpen=false;profileOpen=false;quickOpen=false;editLabels=false;replacement.clear();lastWish.reset();
        selected=0;history.clear();bindMonster=0;bindUnit=0;selectedUnit=0;infoPage=0;previewId=0;locked=skillLocked=filterOpen=sortOpen=false;
        game=owner;frozen=std::move(snapshot);hover=-1;page=0;
        if(!offline && !frozen && tab==nearby)tab=dex;
        treeIsRoot=offline && directTree;
        populate();
        // The hidden journal still receives launcher requests and owns timers.
        // Do not flash the dex or put a temporary tool on screen at startup.
        applyWindowZoom(owner,true,!treeIsRoot);
        SetTimer(hwnd,17,350,nullptr);
        if(treeIsRoot)return;
        SetForegroundWindow(hwnd);
        InvalidateRect(hwnd,nullptr,FALSE);
        UpdateWindow(hwnd);
    }
    void dismiss(bool restore=true){
        finishAdjustment(false);
        // Offline windows share one session. Only the in-game menu resumes
        // the same tree when it is toggled back on with F10.
        if(offline){
            trailView=treeIsRoot=false;
            if(desk.picker.active)desk.closePicker();
        }
        desk.hide(hwnd,false);
        if(hwnd){KillTimer(hwnd,17);ShowWindow(hwnd,SW_HIDE);}
        frozen.reset();
        if(restore && game && IsWindow(game))SetForegroundWindow(game);
    }
    void enterPage(int target){
        history.push_back(*this);inheritedStep=-1;inheritedGoal=0;
        trailView=false;
        tab=target;page=0;cursor=-1;selected=previewId=bindMonster=0;bindUnit=0;
        filterOpen=sortOpen=profileOpen=locked=skillLocked=hoverSkill=false;hoverTrait.clear();
        infoPage=0;infoMode=attributes;
    }
    void returnToPage(){
        if(history.empty())return;
        do {
            static_cast<JournalPage&>(*this)=std::move(history.back());
            history.pop_back();
            // The target may have been removed while looking at a source monster.
        }while(((bindMonster && !pins.counts.contains(bindMonster)) || (bindUnit && !book.findUnit(bindUnit))) && !history.empty());
        filterOpen=sortOpen=profileOpen=hoverSkill=false;hoverTrait.clear();cursor=-1;searchTab=0;
    }
    void searchDex(std::wstring term){
        enterPage(dex);
        view=rankFilter=familyFilter=sortMode=0;
        query=std::move(term);searchTab=0;
    }
    void act(int action,Species id=0){
        finishAdjustment(false);
        if(action==setCurvePct || action==setRingMinutes){
            applyAdjustment(action==setCurvePct?curveSlider:ringSlider,int(id));
            return;
        }
        if(action==curveSlider || action==ringSlider)return;
        art.hoverStep=-1;
        if(action==lineupHome || action==lineupPlans){
            if(desk.pendingEdit || desk.progressPanel || desk.partyPanel)return;
            forgetTools();syncTrail();
            desk.picker.teams.presets=desk.picker.teams.benefits=desk.picker.teams.shopping=false;
            desk.picker.teams.edit=desk.picker.teams.growth=desk.picker.teams.spend=-1;
            desk.picker.teams.forge={};desk.plans.managing=0;
            desk.picker.start(0,TrailPicker::team);desk.picker.fromJournal=true;
            desk.lineup.resetPage(action==lineupPlans?LineupPage::plans:LineupPage::overview);
            desk.lineup.visible=true;desk.lineup.returnHere=false;
            desk.links.clear();desk.tasksOpen=false;
            if(desk.filter)ShowWindow(desk.filter,SW_HIDE);
            if(desk.finder)ShowWindow(desk.finder,SW_HIDE);
            trailView=true;desk.present(*this,false);return;
        }
        if(progressOrigin && (action==trailHome || (action==back && history.empty()))){
            static_cast<JournalPage&>(*this)=std::move(*progressOrigin);
            history=std::move(beforeTools);progressOrigin.reset();squad.row=progressRow;
            searchTab=0;cursor=hover=-1;profileOpen=filterOpen=sortOpen=preferenceOpen=false;
            trailView=!itinerary.nodes.empty() || desk.picker.active;populate();
            if(trailView){
                if(desk.picker.active)desk.showFilter();
                desk.present(*this,false);
            }
            return;
        }
        if((action>=nearby && action<=settings) || action==trailFind || action==trailRanch ||
           action==trailTeam || action==trailUpgrades || action==trailOpen || action==trailSaved)forgetTools();
        if(action==trailHome || action==trailFind || action==trailUpgrades || action==trailRanch || action==trailTeam){
            syncTrail();
            if(action==trailHome && desk.lineup.visible && desk.picker.active && trailView){
                desk.lineup.handle(*this,desk,LineupPage::findTree);return;
            }
            if(action==trailHome && desk.picker.active && trailView)desk.present(*this,false);
            else if(action==trailHome && !itinerary.nodes.empty()){
                trailView=true;desk.checks.clear();desk.present(*this,false);
            }else if(action==trailHome && !storedTrail.nodes.empty())act(trailSaved);
            else if(action==trailHome && deskGoal())act(trailOpen,deskGoal());
            else desk.findTarget(*this,action==trailUpgrades?id:0,
                                 action==trailRanch?TrailPicker::ranch:action==trailTeam?TrailPicker::team:
                                 action==trailHome && pins.counts.size()>1?TrailPicker::tracked:TrailPicker::all);
            return;
        }
        if(action==trailStagePreview && inAdvisor()){
            const auto& archs=StageGuide::archetypes();
            const auto& sc=archs[std::clamp(stageArchIdx,0,int(archs.size())-1)].slots[std::clamp(stageSlotIdx,0,3)];
            auto plan=StageGuide::loadout(sc,stageTierIdx,art);
            launchRecommendation(sc.speciesAt(stageTierIdx),plan.wish(),false,{},plan.move,stageTierIdx<3);
            return;
        }
        if(action==trailHunt){
            if(trailView)desk.invoke(*this,{{},TrailDesk::progress,0,{}});
            return;
        }
        if(action==treeManageRanch || action==treeManageTeam || action==treeDex || action==treeExplore || action==treeGoals){
            syncTrail();
            if(itinerary.nodes.empty() && !desk.picker.active)return;
            // Keep the journal's back stack separate from drilldowns inside these tools.
            if(!progressOrigin){
                progressOrigin=static_cast<const JournalPage&>(*this);progressRow=squad.row;
                beforeTools=std::move(history);history.clear();
            }
            desk.hide(hwnd,true);trailView=treeIsRoot=false;tab=nearby;ranchView=showRanch;searchTab=0;
            page=0;selected=previewId=bindMonster=bindUnit=selectedUnit=0;
            advisorOpen=action==treeManageTeam;exploring=false;
            if(action==treeDex || action==treeExplore || action==treeGoals){
                tab=action==treeDex?dex:action==treeGoals?goals:offline?medals:nearby;
                exploring=action==treeExplore;ranchView=0;query.clear();view=rankFilter=familyFilter=0;
            }
            stageView=action==treeManageTeam && desk.picker.teams.stage;
            partyView=action==treeManageTeam && !stageView;
            if(stageView){
                auto& team=desk.picker.teams;
                stageArchIdx=team.presets?team.scheme:team.arch;
                stageTierIdx=team.presets?team.schemeTier:team.tier;
                stageSlotIdx=stageRightMode=0;
            }
            if(!advisorOpen){
                ranchQuery=desk.picker.group==TrailPicker::ranch?desk.picker.query:L"";
                if(id && book.entries.contains(id)){
                    ranchQuery=book.entries.at(id).number;previewId=id;infoMode=monsterUnits;infoPage=0;
                }
            }
            riseView=trainingView=showHunt=roleView=locked=skillLocked=false;
            filterOpen=sortOpen=profileOpen=preferenceOpen=false;cursor=hover=-1;
            populate();if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);return;
        }
        if(action==riseShow || action==risePick || action==riseTree){
            if(!inAdvisor())return;
            if(action==riseShow){
                riseView=true;partyView=roleView=stageView=trainingView=exploring=showHunt=false;
                riseRow=0;riseGeneration=0;
            }else if(id<rises.size()){
                riseRow=int(id);
                if(action==riseTree){
                    startTrail(rises[id],false,false);
                }
            }
            cursor=hover=-1;if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
            return;
        }
        if((action>=nearby && action<=settings) || action==showAdvisor || action==partyToggle || action==advisorSingle ||
           action==stageToggle || action==trainToggle || action==huntSetup)riseView=false;
        if(action>=trailOpen && action<=trailHunt){
            syncTrail();
            if(action==trailOpen || action==trailSaved){
                if(action==trailSaved){
                    if(storedTrail.nodes.empty())return;
                    id=storedTrail.nodes.front().id;
                }
                if(!book.entries.contains(id))return;
                const bool fixed=!storedTrail.nodes.empty() && storedTrail.nodes.front().id==id &&
                    (action==trailSaved || !pins.counts.contains(id) || desk.sameBuild(*this,storedTrail));
                if(!itinerary.nodes.empty() && itinerary.nodes[0].id==id && !trailTrial && !desk.proposal && itinerary.upstream.empty() &&
                   !(action==trailSaved && trailError) &&
                   trailFixed==fixed && (fixed || (desk.revisions.empty() && desk.sameBuild(*this,itinerary)))){
                    desk.closePicker();trailView=true;desk.checks.clear();desk.present(*this,false);
                    return;
                }
                if(fixed)startTrail(storedTrail,true,false);
                else{
                    Trail t;Snapshot empty{};
                    t.build(book,frozen?*frozen:empty,pins,art.skillCtx,trailAccess(),id,!pins.counts.contains(id));
                    startTrail(std::move(t),false,false);
                }
                return;
            }else if(action==trailReturn){
                if(treeIsRoot){dismiss(false);return;}
                trailView=false;desk.closePicker();
            }
            else if(trailView && !itinerary.nodes.empty()){
                auto& tree=itinerary;
                if(action==trailRebuild){
                    if(tree.team.active()){
                        Trail next;auto& rootNode=tree.nodes.front();Snapshot empty{};
                        next.buildTeam(book,frozen?*frozen:empty,pins,art.skillCtx,trailAccess(),rootNode.id,rootNode.keep,
                                       tree.team,rootNode.keep.empty(),tree.upstream);
                        if(next.nodes.empty()){desk.message=L"当前材料无法重算，保留原方案";return;}
                        next.aim=tree.aim;next.nodes.front().preferred=rootNode.preferred;
                        const bool backToTeam=desk.picker.returnable;
                        startTrail(std::move(next),false,true);
                        desk.picker.returnable=backToTeam;
                        return;
                    }
                    if(!tree.upstream.empty()){
                        tree=desk.planBranch(*this,tree.nodes[0].id,tree.nodes[0].keep,tree.upstream);
                        trailTrial=0;trailFixed=false;
                    }else if(!trailTrial && (desk.proposal || !desk.revisions.empty() || !tree.aim.full.empty())){
                        auto skills=tree.nodes.front().keep;
                        auto savedAim=tree.aim;
                        launchRecommendation(tree.nodes.front().id,skills,false);
                        if(!savedAim.full.empty())itinerary.aim=std::move(savedAim);
                        desk.checks.clear();
                        return;
                    }else makeTrail(tree.nodes.front().id);
                }
                if(action==trailSolo){
                    auto root=tree.nodes.front().id;
                    trailTrial=trailTrial==1 || !pins.monsterSkills.contains(root)?2:1;
                    auto preview=trialBook();auto wishes=trialGoals(root);
                    auto guard=tree.team;guard.reserve(preview);
                    Snapshot empty{};const auto& snap=frozen?*frozen:empty;
                    preview.refresh(snap,wishes,&art.skillCtx);
                    tree.build(preview,snap,wishes,art.skillCtx,trailAccess(),root,false,tree.upstream);
                    tree.team=std::move(guard);
                    trailFixed=false;
                }
                if(action==trailPick && id<tree.nodes.size()){
                    tree.focus=int(id);
                    tree.offset=0;
                }
                if(action==trailFold && id<tree.nodes.size()){
                    auto& n=tree.nodes[id];n.folded=!n.folded;tree.focus=int(id);
                }
                if(action==trailRoot){tree.focus=0;tree.offset=0;}
                if(action==trailPin && !trailTrial && !trailPath.empty()){
                    if(trailFixed && (id==1 || tree.anchor==tree.focus)){
                        trailError=!Trail{}.save(trailPath);
                        if(!trailError){trailFixed=false;storedTrail={};++desk.pinRevision;}
                    }else{
                        auto candidate=tree;
                        // Editing a saved branch should preserve what was pinned, even
                        // when the selected card is a distant material in the tree.
                        const bool replacing=!desk.revisions.empty() && desk.originalFixed &&
                            !storedTrail.nodes.empty() && storedTrail.nodes.front().id==tree.nodes.front().id;
                        if(id==2 || !replacing)candidate.anchor=id==1?0:tree.focus;
                        trailError=!candidate.save(trailPath);
                        if(!trailError){tree.anchor=candidate.anchor;storedTrail=tree;trailFixed=true;++desk.pinRevision;}
                    }
                }else if(trailFixed){
                    trailError=!tree.save(trailPath);
                    if(!trailError)storedTrail=tree;
                }
            }
            cursor=hover=-1;
            if(search)ShowWindow(search,searchable()?SW_SHOW:SW_HIDE);
            if(!trailView)desk.hide(hwnd,true);
            else if(action==trailRebuild || action==trailSolo)desk.present(*this);
            if(hwnd && !desk.opened()){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);}
            return;
        }
        if(action!=close && trailView){desk.hide(hwnd,true);trailView=false;}
        if(action==openBranch && id<book.plan.actions.size()){
            const auto& step=book.plan.actions[id];
            enterPage(dex);advisorOpen=false;selected=step.result;infoMode=monsterRoute;
            inheritedStep=int(id);inheritedGoal=step.goal;populate();hover=-1;
            if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
            return;
        }
        if(action==planMonster){openMonsterPlan(id);if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);return;}
        if(action==planSkill){
            if(tab!=routes){
                routeTarget=inheritedGoal?inheritedGoal:selected?selected:previewId;
                if(!routeTarget && page*perPage<int(ids.size()))routeTarget=ids[page*perPage];
                enterPage(routes);
            }
            advisorOpen=false;routeFocusOnly=true;
            routePillOffset=int(pins.counts.size())+int(id);
            action=selectRouteSkill;
        }
        if(inAdvisor() && (action==prev || action==next)){
            int delta=action==next?1:-1;
            if(riseView){
                riseRow=std::clamp(riseRow+delta*6,0,std::max(0,int(rises.size())-1));
            }else if(exploring){
                int per=9,pages=std::max(1,(int(exploration.zones.size())+per-1)/per);
                exploration.page=std::clamp(exploration.page+delta,0,pages-1);
            }else if(trainingView){
                if(trainer.rightMode==1){
                    int per=7,n=int(trainer.pickerUnits(book,pins).size());
                    int pages=std::max(1,(n+per-1)/per);
                    trainer.pickerPage=std::clamp(trainer.pickerPage+delta,0,pages-1);
                }else if(trainer.rightMode==2){
                    int per=6,n=int(trainer.paddockSlots.size());
                    int pages=std::max(1,(n+per-1)/per);
                    trainer.paddockPage=std::clamp(trainer.paddockPage+delta,0,pages-1);
                }else{
                    int n=int(trainer.activeSlots.size());
                    if(n>0)trainer.selectedSlot=std::clamp((trainer.selectedSlot<0?0:trainer.selectedSlot)+delta,0,n-1);
                }
            }else if(stageView){
                stageSlotIdx=std::clamp(stageSlotIdx+delta,0,3);
                stageRightMode=1;
            }else if(partyView && !showHunt){
                int n=int(squad.plan().members.size());
                if(n>0)squad.row=std::clamp((squad.row<0?0:squad.row)+delta,0,n-1);
            }else if(!partyView && !roleView && !advisor.locked){
                int n=int(advisor.lists[advisor.filter].size());
                if(n>0)advisor.index=std::clamp(advisor.index+delta,0,n-1);
            }
            hover=-1;
            if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
            return;
        }
        if((action>=buildFilter && action<=advisorWish) || action==trailBuildPreview){
            if(!inAdvisor())return;
            if(action==advisorSingle){exploring=false;partyView=false;stageView=false;trainingView=false;roleView=false;showHunt=false;squad.row=-1;}
            if(action==advisorDex && book.entries.contains(id)){
                enterPage(dex);advisorOpen=false;selected=id;infoMode=monsterRoute;
                populate();hover=-1;
                if(hwnd){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);}
                return;
            }
            if((action==advisorWish || action==trailBuildPreview) && book.entries.contains(id)){
                std::vector<std::wstring> skills;
                const auto* build=partyView && squad.row>=0 && squad.row<int(squad.plan().members.size())
                    ?&squad.plan().members[squad.row]:advisor.current();
                if(build && build->target==id)
                    for(const auto& move:build->moves)
                        if(std::find(skills.begin(),skills.end(),move.tree)==skills.end())skills.push_back(move.tree);
                std::optional<RanchBuild> picked;
                if(build && build->target==id)picked=*build;
                if(picked)launchRecommendation(id,skills,action==advisorWish,picked);
                return;
            }
            if(action==huntSetup){exploring=true;partyView=false;stageView=false;trainingView=false;roleView=false;showHunt=false;squad.row=-1;}
            if(action==huntList)showHunt=!showHunt;
            if(action==huntParty){squad.withCatch=!squad.withCatch;squad.viewing=false;}
            if(action==huntPage)exploration.page=int(id);
            if(action>=huntArea && action<=huntPreview && book.hasProfile() && !book.waitingForSave){
                auto& e=exploration;
                if(e.save!=book.autoSaveHash || e.slot!=book.activeSlot)return;
                if(action==huntArea && id<e.zones.size()){
                    e.manual=true;
                    if(!e.open.erase(e.zones[id]))e.open.insert(e.zones[id]);
                }
                if(action==huntRegion)e.toggleRegion(int(id));
                if(action==huntConfirm){e.open=e.guesses;e.manual=true;}
                if(action==huntTime)e.time=(e.time+1)%3;
                if(action==huntLimit)e.limit=(e.limit+1)%3;
                if(action==huntBreed){e.breeding=!e.breeding;previewG=false;}
                if(action==huntStory)e.logCleared=!e.logCleared;
                if(action==huntPreview)previewG=!previewG;
                if(action!=huntPreview && action!=huntTime)e.persist();
                if(!e.limit)squad.withCatch=false;
                if(!e.breeding && !previewG && (advisor.filter==2 || advisor.filter==3))advisor.filter=0;
                squad.row=-1;squad.viewing=false;
            }
            if(action==partyToggle || action==buildRoles){exploring=false;stageView=false;trainingView=false;showHunt=false;}
            if(action==partyToggle){partyView=true;roleView=false;squad.row=-1;}
            if(action==buildRoles){roleView=true;partyView=false;}
            if(action==partyScene && id<3){squad.scene=int(id);squad.viewing=false;squad.row=-1;}
            if(action==partyCost && id<3){squad.budget=int(id);squad.viewing=false;squad.row=-1;}
            if(action==partyRow && id<squad.plan().members.size()){squad.row=int(id);showHunt=false;}
            if(action==partyBack)squad.row=-1;
            if(action==partySteps)squad.checklist=!squad.checklist;
            if(action==partyAdopt && !previewG && !squad.preview.estimated && advisor.snapshot==book.units && advisor.reserves==book.reserves &&
               advisor.save==book.autoSaveHash && advisor.slot==book.activeSlot && !book.waitingForSave &&
               !reserveLoadError && (offline || book.liveRanch)){squad.adopt();squad.checklist=true;}
            if(action==partyUndo){squad.undo();squad.generation=0;}
            if(action==partySaved){squad.viewing=!squad.viewing;squad.row=-1;}
            if(action==buildLock)advisor.lock();
            if(!advisor.locked){
                if(action==buildFilter && id<5){advisor.filter=int(id);advisor.index=0;}
                if(action==buildSelect && id<advisor.lists[advisor.filter].size())advisor.index=int(id);
            }
            cursor=hover=-1;
            if(hwnd){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);}
            return;
        }
        if(action>=stageToggle && action<=stageMemberDex){
            if(!inAdvisor())return;
            const auto& archs=StageGuide::archetypes();
            if(action==stageToggle){
                stageView=true;partyView=false;trainingView=false;roleView=false;exploring=false;showHunt=false;squad.row=-1;
                stageTierIdx=StageGuide::detectStage(exploration);
                stageRightMode=0;
            }else if(action==stageArch && id<archs.size()){
                stageArchIdx=int(id);stageRightMode=0;
            }else if(action==stageTier && id<4){
                stageTierIdx=int(id);stageRightMode=0;
            }else if(action==stageSlot && id<4){
                stageSlotIdx=int(id);stageRightMode=1;
            }else if(action==stageRightToggle){
                stageRightMode=stageRightMode==0?1:0;
            }else if(action==stageAction){
                auto ev=StageGuide::evaluate(stageArchIdx,stageTierIdx,exploration,book,art);
                if(id<ev.actions.size()){
                    const auto& a=ev.actions[id];
                    if(a.kind==BlueprintAction::kindTrainSp && a.trainUid){
                        if(a.wishSpecies){
                            launchRecommendation(a.wishSpecies,a.wishSkills,false);
                            if(trailView)desk.invoke(*this,{{},TrailDesk::skillPlan,0,{}});
                            return;
                        }else if(a.done){
                            enterPage(routes);advisorOpen=false;populate();
                        }else if(const auto* u=book.findUnit(a.trainUid)){
                            trainer.addSpTrainee(*u,a.trainSkill,a.trainTargetSp,L"进化 "+a.trainSkill);
                            trainingView=true;stageView=false;trainer.rightMode=0;
                        }
                    }else if(a.kind==BlueprintAction::kindWishSlot && a.wishSpecies){
                        applyGoalBundle(book.name(a.wishSpecies),{{a.wishSpecies,a.wishSkills}});
                        populate();act(trailOpen,a.wishSpecies);return;
                    }else if(a.kind==BlueprintAction::kindCarry){
                        if(a.done){
                            trainingView=true;stageView=false;trainer.rightMode=0;
                        }else if(a.wishSpecies){
                            applyGoalBundle(book.name(a.wishSpecies)+L" · 经验打手",{{a.wishSpecies,a.wishSkills}});
                        }
                    }
                }
            }else if(action==stageTrainSkill && id<3){
                auto ev=StageGuide::evaluate(stageArchIdx,stageTierIdx,exploration,book,art);
                const auto& slotItem=ev.slots[std::clamp(stageSlotIdx,0,3)];
                const auto& sk=slotItem.skills[id];
                if(sk.compareParents){
                    std::vector<std::wstring> wish;
                    for(auto& item:slotItem.skills)if(!item.targetName.empty())wish.push_back(item.targetName);
                    launchRecommendation(slotItem.target,wish,false);
                    if(trailView)desk.invoke(*this,{{},TrailDesk::skillPlan,0,{}});
                    return;
                }
                if(sk.carrierUid && !sk.precursorTree.empty()){
                    if(const auto* u=book.findUnit(sk.carrierUid)){
                        trainer.addSpTrainee(*u,sk.precursorTree,sk.requiredSp,L"进化 "+sk.evolveStep);
                        trainingView=true;stageView=false;trainer.rightMode=0;
                    }
                }
            }else if(action==stageApplySlot){
                const auto& arch=archs[std::clamp(stageArchIdx,0,int(archs.size())-1)];
                const auto& sc=arch.slots[std::clamp(stageSlotIdx,0,3)];
                Species sp=sc.speciesAt(stageTierIdx);
                const auto plan=StageGuide::loadout(sc,stageTierIdx,art);
                launchRecommendation(sp,plan.wish(),true);return;
            }else if(action==stageApply){
                const auto& arch=archs[std::clamp(stageArchIdx,0,int(archs.size())-1)];
                std::vector<std::pair<Species,std::vector<std::wstring>>> bundle;
                for(const auto& sc:arch.slots){
                    bundle.push_back({sc.speciesAt(stageTierIdx),StageGuide::loadout(sc,stageTierIdx,art).wish()});
                }
                applyGoalBundle(std::wstring(arch.title)+L" "+StageGuide::stageShort[std::clamp(stageTierIdx,0,3)],bundle);
            }else if(action==stageMemberDex && book.entries.contains(id)){
                enterPage(dex);advisorOpen=false;selected=id;infoMode=monsterRoute;
                populate();hover=-1;
                if(hwnd){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);}
                return;
            }
            cursor=hover=-1;
            if(hwnd){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);}
            return;
        }
        if(action>=trainToggle && action<=trainToRoutes){
            if(!inAdvisor())return;
            if(action==trainToggle){
                trainingView=true;partyView=false;stageView=false;roleView=false;exploring=false;showHunt=false;squad.row=-1;
                trainer.rightMode=0;
            }else if(action==trainMode && id<2){
                trainer.mode=int(id);
                trainer.carrySlots=std::clamp(trainer.carrySlots,trainer.minCarrySlots(),trainer.maxCarrySlots());
                trainer.persist();
            }else if(action==trainTier && id<3){
                trainer.tier=int(id);trainer.persist();
            }else if(action==trainCarryCap && id>=1 && id<=3){
                trainer.carrySlots=std::clamp(int(id),trainer.minCarrySlots(),trainer.maxCarrySlots());
                trainer.persist();
            }else if(action==trainSlot && id<trainer.activeSlots.size()){
                trainer.selectedSlot=int(id);trainer.rightMode=0;
            }else if(action==trainLockCarry && id<trainer.carryPool.size()){
                trainer.toggleLockCarry(trainer.carryPool[id].uid);
            }else if(action==trainAutoWish){
                trainer.autoWishlist=!trainer.autoWishlist;trainer.persist();
            }else if(action==trainMonitor){
                trainer.monitoring=!trainer.monitoring;trainer.alertDismissed=false;trainer.persist();
            }else if(action==trainRotate){
                trainer.rotateGraduated();
            }else if(action==trainOpenPicker){
                trainer.rightMode=trainer.rightMode==1?0:1;trainer.pickerPage=0;
            }else if(action==trainPickerFilter && id<3){
                trainer.pickerFilter=int(id);trainer.pickerPage=0;
            }else if(action==trainPickerPage){
                trainer.pickerPage=int(id);
            }else if(action==trainPickerAdd){
                auto list=trainer.pickerUnits(book,pins);
                if(id<list.size()){
                    uint32_t addedUid=list[id]->uid;
                    trainer.addOrUpdateTrainee(*list[id],art);
                    if(trainer.full || trainer.error){if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);return;}
                    trainer.sync(advisor,book,art,pins,directory);
                    trainer.rightMode=0;
                    for(int i=0;i<int(trainer.activeSlots.size());++i)
                        if(trainer.activeSlots[i].uid()==addedUid){trainer.selectedSlot=i;break;}
                }
            }else if(action==trainOpenPaddock){
                trainer.rightMode=trainer.rightMode==2?0:2;trainer.paddockPage=0;
            }else if(action==trainPaddockPage){
                trainer.paddockPage=int(id);
            }else if(action==trainPaddockPromote && id<trainer.paddockSlots.size()){
                if(auto* g=trainer.ensureManual(trainer.paddockSlots[id])){
                    g->preferFront=true;trainer.persist();
                }
            }else if(action==trainOpenGuide){
                trainer.rightMode=trainer.rightMode==3?0:3;
            }else if(action==trainGuideWish){
                auto recs=StageGuide::recommendMetalCarries(trainer.tier,exploration,book,art);
                if(id<recs.size()){
                    const auto& rec=recs[id];
                    std::vector<std::wstring> sks;
                    for(const auto& s:rec.recSkills)if(!s.empty())sks.push_back(s);
                    applyGoalBundle(book.name(rec.species)+L" · 经验打手",{{rec.species,std::move(sks)}});
                }
            }else if(action==trainToRoutes){
                enterPage(routes);advisorOpen=false;
                populate();hover=-1;
                if(hwnd){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);}
                return;
            }else if(trainer.selectedSlot>=0 && trainer.selectedSlot<int(trainer.activeSlots.size())){
                const auto& cur=trainer.activeSlots[trainer.selectedSlot];
                if(!cur.isCarry && cur.unit){
                    if(action==trainRemove){
                        trainer.removeTrainee(cur.uid());
                    }else if(auto* g=trainer.ensureManual(cur)){
                        if(action==trainGoalKind && id<4){
                            g->clearGroup();
                            g->kind=int(id);
                            if(g->kind==TraineeGoal::goalLevel)g->targetValue=std::max(10,cur.unit->level<10?10:std::min(100,((cur.unit->level/10)+1)*10));
                            else if(g->kind==TraineeGoal::goalPlus)g->targetValue=std::min(100,std::max(10,cur.unit->plus+10));
                            else if(g->kind==TraineeGoal::goalSp){
                                if(g->skillTree.empty() && !cur.unit->skills.empty())g->skillTree=cur.unit->skills.front().name;
                                auto [evName,evSp]=TrainingPlanner::directEvolution(art,g->skillTree);
                                g->evolveTarget=evName;
                                g->targetValue=evSp?evSp:TrainingPlanner::treeMaxSp(art,g->skillTree);
                            }
                            trainer.persist();
                        }else if(action==trainGoalDelta && id<4){
                            static constexpr int deltas[]={-10,-1,1,10};
                            int lo=g->kind==TraineeGoal::goalSp?10:1;
                            int hi=g->kind==TraineeGoal::goalSp?200:100;
                            g->targetValue=std::clamp(g->targetValue+deltas[id],lo,hi);
                            trainer.persist();
                        }else if(action==trainGoalPreset && id>=1 && id<=200){
                            g->targetValue=int(id);trainer.persist();
                        }else if(action==trainGoalSkill && id<cur.unit->skills.size()){
                            g->clearGroup();
                            g->kind=TraineeGoal::goalSp;
                            g->skillTree=cur.unit->skills[id].name;
                            auto [evName,evSp]=TrainingPlanner::directEvolution(art,g->skillTree);
                            g->evolveTarget=evName;
                            g->targetValue=evSp?evSp:TrainingPlanner::treeMaxSp(art,g->skillTree);
                            trainer.persist();
                        }else if(action==trainPromote){
                            g->preferFront=!g->preferFront;trainer.persist();
                        }
                    }
                }
            }
            cursor=hover=-1;
            if(hwnd){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);}
            return;
        }
        if(action!=quickMode)quickOpen=false;
        if(action>=nearby && action<=settings)editLabels=gameAdjustments=false;
        if(action==displayPage || action==gamePage){
            gameAdjustments=action==gamePage;
            editLabels=false;cursor=-1;
        }
        if(action!=prefer)preferenceOpen=false;
        if(action==showTraining){
            trainingOpen=!trainingOpen;if(trainingOpen){preferenceOpen=false;routeRecipeOpen=false;}trainingPage=0;cursor=-1;
        }else if(action==trainingPrev || action==trainingNext){
            trainingPage=std::max(0,trainingPage+(action==trainingPrev?-1:1));cursor=-1;
        }else trainingOpen=false;
        if(action==openTrainingRow && id<book.training.size()){
            const auto& row=book.training[id];
            auto wanted=pins.allWantedSkills();
            auto it=std::find(wanted.begin(),wanted.end(),row.skill);
            routeSkillIdx=it==wanted.end()?-1:int(it-wanted.begin());
            routeTarget=row.target;
            routePillOffset=routeSkillIdx<0?int(std::distance(pins.counts.begin(),pins.counts.find(routeTarget))):
                int(pins.counts.size())+routeSkillIdx;
            skillDrillStack.clear();treeView=true;routeRecipeOpen=false;routeFocusOnly=true;page=0;cursor=-1;
        }
        if(action!=profileMenu)profileOpen=false;
        if(action==showAdvisor){
            if(!inAdvisor()){
                history.clear();tab=nearby;ranchView=showRanch;page=0;selected=bindMonster=bindUnit=0;
                filterOpen=sortOpen=preferenceOpen=false;advisorOpen=true;
            }
            hoverTrait.clear();hoverSkill=false;cursor=-1;
            populate();
            if(hwnd){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);UpdateWindow(hwnd);}
            return;
        }
        if(action!=replaceSlot)replacement.clear();
        if(action==cancelReplace)cursor=-1;
        if(action==profileMenu){
            filterOpen=sortOpen=preferenceOpen=false;profileOpen=!profileOpen;
            hoverTrait.clear();hoverSkill=false;cursor=-1;
            if(hwnd){SetFocus(hwnd);InvalidateRect(hwnd,nullptr,FALSE);UpdateWindow(hwnd);}
            return;
        }
        if(action>=setProfile && action<=setProfile+RanchProfile::maxSlots){
            int slot=action-setProfile;
            reserveLoadError=!book.switchProfile(directory,slot);
            advisor={};squad={};
            reserveSaveError=false;
            profileOpen=false;selectedUnit=0;bindUnit=0;cursor=-1;page=0;previewId=0;locked=false;
            if(onProfileChanged)onProfileChanged(slot);
            populate();hover=-1;
            if(hwnd){InvalidateRect(hwnd,nullptr,FALSE);UpdateWindow(hwnd);}
            return;
        }
        if(action==focusTalent && id<art.talentOrder.size()){
            previewTalent(int(id),true);
            return;
        }
        if(action==focusMonster && id<ids.size()){
            filterOpen=sortOpen=false;
            selectRow(int(id));
            if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
            return;
        }
        if((action>=attributes && action<=moreInfo) || action==monsterSkills || action==monsterUnits || action==monsterRoute){
            if(action==moreInfo)++infoPage;
            else {infoMode=action;infoPage=0;}
            hover=-1;hoverSkill=false;hoverTrait.clear();
            if(hwnd){InvalidateRect(hwnd,nullptr,FALSE);UpdateWindow(hwnd);}
            return;
        }
        if(action==wikiToggle){
            if(!art.canFetch)return;
            art.online=!art.online;art.retry.clear();
            std::ofstream out(directory/L"wiki.ini");out<<art.online;out.close();saveError=!out;
            if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
            return;
        }
        if(action==bulkCache){
            if(art.canFetch)art.startBulk(hwnd);
            return;
        }
        if(action==close){dismiss();return;}
        if(action>=showField && action<=showReserves && !(offline && action==showField)){
            if(tab!=nearby){history.clear();tab=nearby;selected=bindMonster=bindUnit=0;filterOpen=sortOpen=preferenceOpen=false;}
            advisorOpen=false;ranchView=action;page=0;cursor=-1;previewId=0;locked=false;infoPage=0;
        }
        if(inRanch() && (action==reserveLess || action==reserveMore) && !reserveLoadError && !book.waitingForSave &&
           std::find(ids.begin(),ids.end(),id)!=ids.end()){
            auto it=book.reserves.find(id);
            const int speciesKeep=it==book.reserves.end()?0:it->second;
            const int owned=frozen?frozen->lookup(id).owned.value_or(0):0;
            if(action==reserveMore && book.reserve(id)<std::min(owned,999))book.reserves[id]=book.reserve(id)+1;
            else if(action==reserveLess && speciesKeep>1)book.reserves[id]=speciesKeep-1;
            else if(action==reserveLess && speciesKeep==1)book.reserves.erase(id);
            else return;
            reserveSaveError=!book.saveReserves(directory);
            book.dirty=true;previewId=id;cursor=-1;
            if(!book.reserve(id) && ranchView==showReserves){previewId=0;locked=false;}
        }
        if(action>=unitAdd && action<=unitSkillRemove && !reserveLoadError && book.hasProfile()){
            auto saveUnits=[&](){
                reserveSaveError=!book.saveReserves(directory);
                book.dirty=true;
            };
            if(action==unitAdd && !book.liveRanch && book.entries.contains(id)){
                selectedUnit=book.addUnit(id);
                infoMode=monsterUnits;
                saveUnits();
            }else if(action==unitPickSkill){
                if(auto* unit=book.findUnit(selectedUnit); unit && !unit->synced){
                    enterPage(skills);loadoutFilter=0;bindUnit=selectedUnit;
                }
            }else if(action==unitFinishSkill && bindUnit){
                returnToPage();
            }else if(auto* unit=book.findUnit(selectedUnit)){
                auto siblings=book.unitsOf(unit->species);
                if(action==unitRemove && !unit->synced){
                    uint32_t old=unit->uid;
                    book.removeUnit(old);
                    auto remaining=book.unitsOf(infoId);
                    selectedUnit=remaining.empty()?0:remaining.front()->uid;
                    saveUnits();
                }else if((action==unitPrev || action==unitNext) && siblings.size()>1){
                    size_t idx=0;
                    for(size_t i=0;i<siblings.size();++i)if(siblings[i]->uid==unit->uid){idx=i;break;}
                    idx=(idx+(action==unitNext?1:siblings.size()-1))%siblings.size();
                    selectedUnit=siblings[idx]->uid;
                }else if(action==unitReserve){
                    book.setUnitReserved(*unit,!unit->reserved);
                    saveUnits();
                }else if(!unit->synced && action==unitParty){
                    unit->party=(unit->party+1)%4;
                    book.applyPartyPolicy();
                    saveUnits();
                }else if(!unit->synced && action==unitSize){
                    unit->size=(unit->size+1)%3;
                    saveUnits();
                }else if(!unit->synced && action==unitLevelMore){
                    unit->level=unit->level<0?10:std::min(100,unit->level+10);
                    saveUnits();
                }else if(!unit->synced && action==unitLevelLess){
                    unit->level=unit->level<=10?-1:unit->level-10;
                    saveUnits();
                }else if(!unit->synced && action==unitPlusMore){
                    unit->plus=unit->plus<0?0:std::min(100,unit->plus+25);
                    saveUnits();
                }else if(!unit->synced && action==unitPlusLess){
                    unit->plus=unit->plus<=0?-1:unit->plus-25;
                    saveUnits();
                }else if(!unit->synced && action==unitAddInnate && art.innateSkill.contains(unit->species)){
                    const auto& innate=art.innateSkill.at(unit->species);
                    if(!unit->hasSkill(innate) && unit->skills.size()<3){
                        unit->skills.push_back({innate,-1});
                        saveUnits();
                    }
                }else if(!unit->synced && action==unitSkillSpMore && id<unit->skills.size()){
                    auto& sp=unit->skills[id].sp;
                    sp=sp<0?0:std::min(200,sp+10);
                    saveUnits();
                }else if(!unit->synced && action==unitSkillSpLess && id<unit->skills.size()){
                    auto& sp=unit->skills[id].sp;
                    sp=sp<=0?-1:sp-10;
                    saveUnits();
                }else if(!unit->synced && action==unitSkillRemove && id<unit->skills.size()){
                    unit->skills.erase(unit->skills.begin()+id);
                    saveUnits();
                }
            }
        }
        if(action>=nearby && action<=settings){
            history.clear();inheritedStep=-1;inheritedGoal=0;tab=action;advisorOpen=false;routeRecipeOpen=false;routeRecipePage=0;page=0;cursor=-1;selected=bindMonster=0;bindUnit=0;
            if(action==nearby && !offline)ranchView=showField;
            filterOpen=sortOpen=hoverSkill=false;hoverTrait.clear();infoPage=0;infoMode=attributes;
        }
        if(action==back || (action==detail && !id) || (action==finishBindSkill && bindMonster) || (action==unitFinishSkill && bindUnit)){
            returnToPage();
        }else if((action==jump || action==findPlace || action==detail || action==inspectRecipe) && book.entries.contains(id)){
            const auto modeBefore=infoMode;
            enterPage(dex);advisorOpen=false;selected=id;
            if(action==findPlace || (action!=jump && book.entries.at(id).recipes.empty()))infoMode=habitats;
            else if(action==detail)infoMode=modeBefore;
            else if(action==jump)infoMode=monsterRoute;
        }else if(action==browseMonsters || action==browseSkills){
            enterPage(action==browseSkills?skills:dex);
            if(tab==skills){
                skillQuery.clear();skillEffect=skillScope=skillFilter=wishlistFilter=0;previewSkill=-1;
            }else{query.clear();view=rankFilter=familyFilter=0;}
            searchTab=0;
        }else if(action==startBindSkill && pins.counts.contains(id) && book.entries.contains(id) && (tab==dex || tab==goals)){
            if(tab==goals)previewId=id;
            enterPage(skills);loadoutFilter=0;bindMonster=id;
        }else if(action==viewSkillRoute && id<pins.skills.size()){
            enterPage(routes);
            auto wanted=pins.allWantedSkills();
            auto it=std::find(wanted.begin(),wanted.end(),pins.skills[id]);
            routeSkillIdx=it!=wanted.end()?int(it-wanted.begin()):0;
            skillDrillStack.clear();treeView=true;
        }else if(action==searchSkillOwners && previewSkill>=0 && previewSkill<int(art.talentOrder.size())){
            searchDex(art.talentOrder[previewSkill]);
        }else if(action==innateOwners && art.innateSkill.contains(id)){
            searchDex(art.innateSkill.at(id));
            infoMode=monsterSkills;
        }else if(action!=toggleSkillGoal && action!=filter && action!=sortMenu && action!=cancelReplace)skillLocked=false;
        if(action==filter){
            if(!filterOpen)skillLocked=false;
            sortOpen=false;filterOpen=!filterOpen;hoverTrait.clear();hoverSkill=false;cursor=-1;
            if(hwnd)SetFocus(hwnd);
        }
        if(action==sortMenu && !selected && (tab==skills || tab==dex)){
            filterOpen=false;sortOpen=!sortOpen;hoverTrait.clear();hoverSkill=false;cursor=-1;
            if(hwnd)SetFocus(hwnd);
        }
        if(action==toggleTree){treeView=!treeView;routeRecipeOpen=false;preferenceOpen=false;trainingOpen=false;hoverTrait.clear();hoverSkill=false;cursor=-1;}
        if(action==routeTabTree){treeView=true;routeRecipeOpen=false;preferenceOpen=false;trainingOpen=false;hoverTrait.clear();hoverSkill=false;cursor=-1;}
        if(action==routeTabRecipe){
            preferenceOpen=false;trainingOpen=false;
            if(isRouteSkillActive() && !id){routeRecipeOpen=false;treeView=false;}
            else{
                if(id && book.entries.contains(id)){routeTarget=id;routeSkillIdx=-1;}
                routeRecipeOpen=true;routeRecipePage=0;treeView=true;
            }
            hoverTrait.clear();hoverSkill=false;cursor=-1;
        }
        if(action==chooseRouteRecipe){
            Species rt=activeRouteMonster();
            if(rt && book.entries.contains(rt) && id<book.entries.at(rt).recipes.size()){
                if(book.chosen.contains(rt) && book.chosen.at(rt)==id)book.chosen.erase(rt);
                else book.chosen[rt]=id;
                preferences();
            }
        }
        if(action==routeRecipePrev && routeRecipePage>0){--routeRecipePage;cursor=-1;}
        if(action==routeRecipeNext){++routeRecipePage;cursor=-1;}
        if(action==selectRouteTarget && id && book.entries.contains(id)){routePillOffset=int(std::distance(pins.counts.begin(),pins.counts.find(id)));treeView=true;routeRecipeOpen=false;routeTarget=id;routeSkillIdx=-1;routeRecipePage=0;skillDrillStack.clear();preferenceOpen=false;trainingOpen=false;page=0;cursor=-1;}
        if(action==selectRouteSkill){if(!routeTarget)routeTarget=activeRouteMonster();treeView=true;routeSkillIdx=int(id);routeRecipeOpen=false;skillDrillStack.clear();preferenceOpen=false;trainingOpen=false;page=0;cursor=-1;}
        if(action==drillSkill && id<art.talentOrder.size()){skillDrillStack.push_back(art.talentOrder[id]);cursor=-1;}
        if(action==drillSkillBack && !skillDrillStack.empty()){skillDrillStack.pop_back();cursor=-1;}
        if(action==toggleRouteFocus){routeFocusOnly=!routeFocusOnly;page=0;cursor=-1;}
        if(action==routePillPrev && routePillOffset>0){--routePillOffset;cursor=-1;}
        if(action==routePillNext){++routePillOffset;cursor=-1;}
        if(action==goalsSubTab){goalsMode=int(id);page=0;cursor=-1;previewId=0;}
        if(action==toggleSkillGoal && bindUnit){
            if(previewSkill>=0 && previewSkill<int(art.talentOrder.size()) && !reserveLoadError){
                if(auto* unit=book.findUnit(bindUnit)){
                    if(unit->toggleSkill(art.talentOrder[previewSkill])){
                        reserveSaveError=!book.saveReserves(directory);
                        book.dirty=true;
                    }
                }
            }
        }else if(action==toggleSkillGoal || action==removeSkillGoal || action==innateWish || action==replaceSlot ||
           action==undoWish || action==prioritize || (action>=inc && action<=remove)){
            editWish(action,id);
            if(action==replaceSlot)replacement.clear();
        }
        if(tab==skills && action>=setSkillSource && action<setSkillSource+5){
            skillFilter=action-setSkillSource;page=0;previewSkill=-1;
        }
        if(tab==skills && action>=setSkillState && action<setSkillState+3){
            skillState()=action-setSkillState;page=0;previewSkill=-1;
        }
        if(tab==skills && action>=setEffect && action<setEffect+int(std::size(effects))){
            skillEffect=action-setEffect;page=0;previewSkill=-1;
        }
        if(tab==skills && action>=setScope && action<setScope+int(std::size(scopes))){
            skillScope=action-setScope;page=0;previewSkill=-1;
        }
        if(action==clearSearch){
            searchTerm().clear();
            searchTab=0;page=0;cursor=-1;previewId=0;locked=false;
            if(tab==skills)previewSkill=-1;
        }
        if(action>=setStatus && action<setStatus+5){view=action-setStatus;page=0;}
        if(action>=setRank && action<setRank+10){int r=action-setRank;rankFilter=(rankFilter==r && r!=0)?0:r;page=0;}
        if(action>=setFamily && action<setFamily+9){int f=action-setFamily;familyFilter=(familyFilter==f && f!=0)?0:f;page=0;}
        if(!selected && action>=setSort && action<setSort+orderCount()){
            currentOrder()=action-setSort;
            sortOpen=false;page=0;cursor=-1;previewId=0;locked=false;
            if(tab==skills)previewSkill=-1;
        }
        if(action==clearFilter){
            if(tab==skills){skillFilter=skillState()=skillEffect=skillScope=0;previewSkill=-1;}
            else if(tab==medals){spotView=0;potsOnly=false;}
            else if(tab==dex)view=rankFilter=familyFilter=0;
            page=0;
        }
        if(action==onlyPots){potsOnly=!potsOnly;page=0;}
        if(tab==medals && action>=setSpotSource && action<setSpotSource+3){spotView=action-setSpotSource;page=0;}
        if(action==trackSpot)filterOpen=false;
        const bool containerChoice=action>=setContainer && action<setContainer+3;
        if(action==trackSpot || action==alert || containerChoice || action==togglePlants || action==focusMedals){
            if(action==focusMedals){medalFocus=!medalFocus;if(medalFocus)notifyMedals=true;}
            else if(action==togglePlants)showPlants=!showPlants;
            else if(containerChoice)containerMode=action-setContainer;
            else if(action==alert){notifyMedals=!notifyMedals;if(!notifyMedals)medalFocus=false;}
            else if(id && id<=std::size(spots))tracked=tracked==id?0:id;
            std::ofstream out(directory/L"medals.ini");out<<tracked<<" "<<notifyMedals<<" "<<containerMode<<" "<<showPlants;out.close();saveError=!out;
        }
        if(action==chooseRecipe && selected && id<book.entries.at(selected).recipes.size()){
            if(book.chosen.contains(selected) && book.chosen.at(selected)==id)book.chosen.erase(selected);
            else book.chosen[selected]=id;
            preferences();
        }
        if(action==prefer){preferenceOpen=!preferenceOpen;if(preferenceOpen){trainingOpen=false;routeRecipeOpen=false;}cursor=-1;}
        if(action>=setPreference && action<setPreference+4){
            book.preference=action-setPreference;preferences();page=0;cursor=-1;
        }
        if(action==prev)--page;
        if(action==next)++page;
        if(action==quickMode){quickOpen=!quickOpen;cursor=-1;}
        if(action==editTags && !gameAdjustments){editLabels=!editLabels;cursor=-1;}
        if(action==editTag && id<tagCount)currentTag=Tag(id);
        if((action>=mode && action<=reset) || (action>=tagFormat && action<=peekKey)){
            bool resized=false;
            auto& choice=opts.styles[int(currentTag)];
            if(action==tagFormat && id<=(currentTag==Tag::checklist?2u:3u))choice.format=int(id);
            else if(action==tagSize && id<3)choice.size=int(id);
            else if(action==tagOpacity && id<3)choice.opacity=int(id);
            else if(action==restoreTag)choice={};
            else if(action==limitTags && id<std::size(Options::limits))opts.cap=int(id);
            else if(action==mergeTags)opts.merge=!opts.merge;
            else if(action==rankTags)opts.rank=!opts.rank;
            else if(action==peekKey && id<std::size(Options::keys))opts.key=int(id);
            else if(action==reset){
                Options defaults;
                defaults.curvePct=opts.curvePct;
                defaults.ringMinutes=opts.ringMinutes;
                opts=defaults;resized=true;medalFocus=false;
            }
            else if(action==display)opts.enabled=!opts.enabled;
            else if(action==list)opts.list=!opts.list;
            else if(action>reset)return;
            else if(action>=side)opts.side=action-side;
            else if(action>=alpha)opts.opacity=action-alpha;
            else if(action>=size)opts.size=action-size;
            else {opts.mode=action-mode;medalFocus=false;cursor=-1;}
            if(resized && opened())applyWindowZoom(game,false);
            saveError=!opts.save(directory/L"display.ini");
        }
        if(action==prev || action==next || action==filter || (action>=nearby && action<=settings)){previewId=0;locked=false;}
        if(action==inc || action==dec || action==remove)previewId=id;
        populate();hover=-1;
        if(hwnd){InvalidateRect(hwnd,nullptr,FALSE);UpdateWindow(hwnd);}
    }
    void focusResult(int index){
        cursor=index;hover=-1;
        const auto& item=hits[index];
        if(item.action==focusTalent){previewSkill=int(item.id);skillLocked=false;}
        else if(item.action==focusMonster && item.id<ids.size()){previewId=ids[item.id];locked=false;}
        else if(item.id && book.entries.contains(item.id) && !locked)previewId=item.id;
        if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
    }
    void navigate(WORD key){

        if(key==VK_PRIOR || key==VK_NEXT){
            act(nearby+(tab-nearby+(key==VK_NEXT?1:6))%7);
            return;
        }
        const int first=firstContent;
        const int end=int(hits.size());
        if(end<=first)return;
        if(quickOpen || sortOpen || preferenceOpen || profileOpen || !replacement.empty()){
            const int choice=quickOpen?mode:sortOpen?setSort:preferenceOpen?setPreference:profileOpen?setProfile:replaceSlot;
            const int count=quickOpen?6:sortOpen?orderCount():profileOpen?(RanchProfile::maxSlots+1):4;
            int option=-1;
            if(cursor>=first && cursor<end){
                const auto& item=hits[cursor];
                if(!replacement.empty())option=item.action==replaceSlot?int(item.id):3;
                else option=item.action-choice;
            }
            if(option<0 || option>=count)option=quickOpen?opts.mode:sortOpen?currentOrder():preferenceOpen?book.preference:profileOpen?book.activeSlot:3;
            if(key==VK_RETURN){
                if(!replacement.empty())act(option==3?cancelReplace:replaceSlot,Species(option));
                else act(choice+option);
                return;
            }
            int step=(key==VK_UP || key==VK_LEFT)?-1:1;
            option=(option+step+count)%count;
            for(int i=first;i<end;++i){
                bool match=replacement.empty()?hits[i].action==choice+option:
                    option==3?hits[i].action==cancelReplace:hits[i].action==replaceSlot && int(hits[i].id)==option;
                if(match){cursor=i;break;}
            }
            hover=-1;
            if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
            return;
        }
        hover=-1;
        bool initial=cursor<first || cursor>=end;
        if(initial)cursor=first;
        auto row=[&](int index){
            const auto& b=hits[index].rect;
            // Name, quantity and action buttons share a list row despite different heights.
            if(b.x<440 && b.y>=187 && b.y<517 && !selected && (tab==dex || tab==goals || (tab==nearby && !inAdvisor())))
                return (b.y-187)/66;
            return b.y;
        };
        if(!initial){
            if(key==VK_RETURN){
                const auto hit=hits[cursor];
                act(hit.action,hit.id);
                return;
            }
            if(key==VK_LEFT || key==VK_RIGHT){
                int action=hits[cursor].action;
                if(adjusting() && (action==curveSlider || action==ringSlider)){
                    const int value=action==curveSlider?opts.curvePct:opts.ringMinutes;
                    applyAdjustment(action,value+(key==VK_LEFT?-1:1));
                    return;
                }
                int i=cursor+(key==VK_LEFT?-1:1);
                if(i>=first && i<end && row(i)==row(cursor))cursor=i;
            }else{
                int step=key==VK_UP?-1:1;
                int i=cursor;
                while(i>=first && i<end && row(i)==row(cursor))i+=step;
                if(i>=first && i<end){
                    while(i>first && row(i-1)==row(i))--i;
                    cursor=i;
                    if(hits[i].action==dec)++cursor;
                }
            }
        }else if(hits[first].action==dec)++cursor;
        if(cursor>=first && cursor<end)focusResult(cursor);
    }
    template<class Button>
    void buildLinks(Button& button,Species id,bool stage){
        const bool trackedGoal=pins.counts.contains(id);
        button({478,508,84,34},L"看图鉴",stage?stageMemberDex:advisorDex,false,id);
        button({570,508,124,34},trackedGoal?L"推荐合成树":L"预览合成树",stage?trailStagePreview:trailBuildPreview,true,id);
        if(!stage && previewG)button({702,508,116,34},L"退出试看",huntPreview,true);
        else if(trackedGoal)button({702,508,116,34},L"我的合成树",trailOpen,false,id);
        else button({702,508,116,34},L"追踪并打开",stage?stageApplySlot:advisorWish,false,id);
    }
    template<class Button>
    void drawMember(Graphics& g,Button& button,const RanchBuild* b,bool team,int topY=150){
        const auto& first=b->stock.front();
        auto label=[&](size_t n){
            const auto& u=b->stock[n];
            return book.name(u.species)+(u.uid?L" #"+std::to_wstring(u.uid):L"(去抓)");
        };
        const auto& core=b->moves.front();
        const bool breath=b->role()==1 && art.abilities.contains(core.move) && art.abilities.at(core.move).kind==L"吐息";
        text(g,std::wstring(breath?L"吐息清场":RanchBuild::roles[b->role()])+L"  ·  "+b->stage(),478,topY,258,16,mint,true);
        if(!team)button({744,topY-4,74,30},advisor.locked?L"解锁":L"锁定",buildLock,bool(advisor.locked));
        auto baseline=b->role()<3?advisor.mainPower[b->role()]:0;
        const int gap=b->role()<3?advisor.mainGap[b->role()]:INT_MAX;
        std::wstring reason=baseline?(baseline>=core.value?L"主力够用，可暂不换":L"比当前主力更强"):
            gap==INT_MAX?std::wstring(L"正好补主力空缺"):gap?L"主力同类招式还差 "+std::to_wstring(gap)+L" SP":L"主力也能直接加点学会";
        if(team && squad.row>=0 && squad.row<int(squad.plan().roles.size())){
            int mask=squad.plan().roles[squad.row];
            if(squad.row<squad.plan().front)reason=L"负责："+PartyPlanner::names(mask);
            else{
                int missing=mask&~squad.plan().coverage;
                reason=missing?L"替补补缺："+PartyPlanner::names(missing):L"替补轮换："+PartyPlanner::names(mask);
            }
        }
        if(!core.trait.empty())reason+=L" · 特性 "+core.trait;
        text(g,reason,478,topY+30,340,14,skyBlue,true);
        rule(g,478,topY+58,338);
        int y=topY+68;
        for(const auto& m:b->moves){
            text(g,m.tree,478,y,126,m.tree.size()>8?11:13,white,true);
            text(g,std::to_wstring(m.goal)+L" SP → "+m.move,604,y,214,13,white);
            y+=26;
        }
        rule(g,478,topY+143,338);
        int sy=topY+148;
        if(!b->depth() && b->catches()){
            text(g,L"去抓 "+book.name(b->target)+L" ×1"+(b->estimated?L"（请先选地区）":L""),478,sy,340,16,gold,true);
            text(g,b->spots.at(b->target),478,sy+30,340,13,white);
            text(g,L"抓到后先点 "+core.tree+L" 到 "+std::to_wstring(core.goal)+L" SP",478,sy+64,340,14,mint,true);
            text(g,L"提示：按固有技能估算，抓到后核对体型与 SP。",478,sy+94,340,12,soft);
        }else if(!b->depth()){
            text(g,label(0)+L"  ·  "+Individual::partyLabel(first.party)+L"  Lv."+std::to_wstring(first.level),478,sy,340,15,white,true);
            text(g,L"还需 "+std::to_wstring(b->sp)+L" SP  ·  现有余点 "+(first.unspentSp<0?L"未知":std::to_wstring(first.unspentSp))
                +L"  ·  缺 "+std::to_wstring(b->gap()),478,sy+30,340,13,soft);
            auto todo=std::find_if(b->moves.begin(),b->moves.end(),[](const auto& m){return m.need>0;});
            auto nextStep=todo==b->moves.end()?std::wstring(first.party==1?L"已成型，继续留在主力":L"已成型，可直接上阵（留意体型格数）"):
                std::wstring(todo->need>first.unspentSp?L"升级攒点后再点 ":L"现在就点 ")+todo->tree+L"  +"+std::to_wstring(todo->need)+L" SP";
            text(g,nextStep,478,sy+58,340,14,gold,true);
            text(g,L"提示：按当前技能估算，加点前请在游戏内确认。",478,sy+84,340,12,soft);
        }else{
            auto result=book.name(b->mid?b->mid:b->target);
            text(g,label(0)+L" × "+label(1)+L" → "+result,478,sy,340,13,white,true);
            if(b->mid)text(g,result+L" × "+label(2)+L" → "+book.name(b->target),478,sy+24,340,13,white,true);
            std::wstring train;
            for(const auto& u:b->stock)if(u.uid && u.level<10)train+=L"#"+std::to_wstring(u.uid)+L" ";
            text(g,b->catches()?L"抓齐后将亲代练到 Lv.10":train.empty()?L"亲代都已满 Lv.10，可直接配种":L"先把 "+train+L"练到 Lv.10",478,sy+50,340,14,gold,true);
            auto keep=b->mid?L"中间代练到 Lv.10 · "+(b->carry.empty()?std::wstring(L"无需指定继承"):L"继承 "+b->carry):
                std::wstring(L"配种时优先选上方技能，按顺序加点。");
            text(g,keep,478,sy+76,340,keep.size()>25?11:13,skyBlue);
            std::wstring bench;
            for(const auto& u:b->stock)if(u.party==2)bench+=L"#"+std::to_wstring(u.uid)+L" ";
            if(b->catches()){
                int hy=sy+96;
                for(auto [id,n]:b->hunt()){
                    text(g,L"去抓 "+book.name(id)+L"×"+std::to_wstring(n)+L"："+b->spots.at(id),478,hy,340,12,gold,true);
                    hy+=20;
                    if(hy>=500)break;
                }
            }else{
                uint32_t shared=0;
                for(const auto& other:advisor.lists[advisor.filter])if(other.target!=b->target)
                    for(auto& x:other.stock)for(auto& u:b->stock)if(x.uid==u.uid)shared=x.uid;
                auto warn=!bench.empty()?L"注意：会消耗替补 "+bench+L"，配种前请确认":
                    shared?L"注意：#"+std::to_wstring(shared)+L" 与其他方案共用，请择一培养":
                    L"提示：配种前请在游戏内确认体型与继承技能。";
                text(g,warn,478,sy+96,340,12,(!bench.empty() || shared)?gold:soft);
            }
        }
        buildLinks(button,b->target,false);
    }
    template<class Button>
    void drawTrainingView(Graphics& g,Button& button){
        // Left pane: asymmetric roster (carry + 100%/50% trainees) & paddock summary
        pill(g,{24,180,418,378},0xff141e2e,edgeBlue);
        button({38,190,82,28},TrainingPlanner::modes[0],trainMode,trainer.mode==0,0);
        button({124,190,82,28},TrainingPlanner::modes[1],trainMode,trainer.mode==1,1);
        text(g,L"保姆",214,197,32,12,soft,true);
        int loC=trainer.minCarrySlots(),hiC=trainer.maxCarrySlots();
        button({248,190,42,28},std::to_wstring(loC)+L"格",trainCarryCap,trainer.carrySlots==loC,Species(loC));
        button({294,190,42,28},std::to_wstring(hiC)+L"格",trainCarryCap,trainer.carrySlots==hiC,Species(hiC));
        button({342,190,86,28},trainer.monitoring?L"原野提醒✓":L"原野提醒",trainMonitor,trainer.monitoring);

        if(trainer.mode==0){
            text(g,L"阶段",38,227,32,12,soft,true);
            button({72,222,46,24},TrainingPlanner::tiers[0],trainTier,trainer.tier==0,0);
            button({122,222,46,24},TrainingPlanner::tiers[1],trainTier,trainer.tier==1,1);
            button({172,222,58,24},TrainingPlanner::tiers[2],trainTier,trainer.tier==2,2);
            button({236,222,94,24},L"经验打手推荐",trainOpenGuide,trainer.rightMode==3);
            button({334,222,94,24},trainer.autoWishlist?L"接愿望单：开":L"接愿望单：关",trainAutoWish,trainer.autoWishlist);
        }else{
            button({38,222,150,24},trainer.autoWishlist?L"自动接愿望单：开":L"自动接愿望单：关",trainAutoWish,trainer.autoWishlist);
            button({194,222,110,24},L"经验打手推荐",trainOpenGuide,trainer.rightMode==3);
            text(g,L"其余主力格吃经验",310,227,120,12,soft);
        }

        for(int sideIndex=0;sideIndex<2;++sideIndex){
            int x=38+198*sideIndex;
            text(g,std::wstring(sideIndex?L"替补 50%   ":L"主力 100%  ")+std::to_wstring(trainer.slotsUsed[sideIndex])+L" / 4",
                 x+4,252,184,13,sideIndex?skyBlue:mint,true);
            int start=sideIndex?trainer.frontCount:0;
            int end=sideIndex?int(trainer.activeSlots.size()):trainer.frontCount;
            int rowIdx=0;
            for(int i=start;i<end && rowIdx<4;++i,++rowIdx){
                const auto& ts=trainer.activeSlots[i];
                int y=272+48*rowIdx;
                bool active=trainer.rightMode==0 && trainer.selectedSlot==i;
                std::wstring title;
                if(ts.isCarry)title=(ts.carry.locked?L"🔒 ":L"★ ")+book.name(ts.species())+L" #"+std::to_wstring(ts.uid());
                else title=(ts.ready?L"✓ ":L"")+book.name(ts.species())+L" #"+std::to_wstring(ts.uid());
                button({x,y,190,26},title,trainSlot,active,Species(i));
                std::wstring note;
                ARGB color=soft;
                if(ts.isCarry){
                    note=std::wstring(ts.size()==2?L"L · ":L"")+L"保姆 · "+ts.carry.summary;
                    color=gold;
                }else if(ts.unit){
                    note=std::wstring(ts.size()==2?L"L · ":L"")+ts.trainee.shortLabel(*ts.unit);
                    color=ts.ready?mint:soft;
                }
                text(g,note,x+4,y+27,184,12,color);
            }
            if(trainer.slotsUsed[sideIndex]<4 && rowIdx<4){
                int y=272+48*rowIdx;
                button({x,y,190,26},L"+ 空位 · 添加培养怪",trainOpenPicker,trainer.rightMode==1);
                text(g,sideIndex?L"可放替补吃 50% 经验":L"可放主力吃 100% 经验",x+4,y+27,184,12,soft);
            }
        }

        rule(g,38,468,390);
        auto padLabel=L"牧场挂机(25%)："+std::to_wstring(trainer.paddockSlots.size())+L" 只"+
                      (trainer.readyPaddock?L"（✓ "+std::to_wstring(trainer.readyPaddock)+L" 只已达标）":L"  ·  点此查看");
        button({38,474,390,28},padLabel,trainOpenPaddock,trainer.rightMode==2 || trainer.readyPaddock>0);
        button({38,510,126,34},L"+ 加培养怪",trainOpenPicker,trainer.rightMode==1);
        if(trainer.rotatable()>0)
            button({170,510,134,34},L"一键换下已达标("+std::to_wstring(trainer.rotatable())+L")",trainRotate,true);
        else
            button({170,510,134,34},L"看牧场挂机",trainOpenPaddock,trainer.rightMode==2);
        button({310,510,118,34},L"去配种路线",trainToRoutes);

        // Right pane: 3 context views (0=slot detail/editor, 1=ranch picker, 2=paddock monitor)
        if(trainer.rightMode==1){
            text(g,L"添加培养怪（点击入队）",478,194,240,16,white,true);
            button({756,190,62,28},L"返回",trainOpenPicker);
            static constexpr const wchar_t* filters[]={L"愿望单相关",L"未满 Lv.10",L"全部牧场"};
            for(int i=0;i<3;++i)
                button({478+114*i,224,108,28},filters[i],trainPickerFilter,trainer.pickerFilter==i,Species(i));
            auto list=trainer.pickerUnits(book,pins);
            int per=7,pages=std::max(1,(int(list.size())+per-1)/per);
            trainer.pickerPage=std::clamp(trainer.pickerPage,0,pages-1);
            if(list.empty()){
                text(g,L"当前筛选下没有可添加的牧场个体。",478,274,336,14,soft);
            }else{
                for(int i=0;i<per && trainer.pickerPage*per+i<int(list.size());++i){
                    int idx=trainer.pickerPage*per+i;
                    const auto* u=list[idx];
                    auto rowLabel=book.name(u->species)+L" #"+std::to_wstring(u->uid)+
                                  L"   Lv."+std::to_wstring(std::max(0,u->level))+
                                  (u->plus>0?L"  +"+std::to_wstring(u->plus):L"")+
                                  (u->size==2?L"  [L]":L"");
                    button({478,260+i*34,340,30},rowLabel,trainPickerAdd,false,Species(idx));
                }
            }
            if(trainer.pickerPage>0)button({478,512,92,32},L"上一页",trainPickerPage,false,Species(trainer.pickerPage-1));
            text(g,std::to_wstring(trainer.pickerPage+1)+L" / "+std::to_wstring(pages),608,520,80,14,white);
            if(trainer.pickerPage+1<pages)button({726,512,92,32},L"下一页",trainPickerPage,false,Species(trainer.pickerPage+1));
            return;
        }
        if(trainer.rightMode==3){
            auto recs=StageGuide::recommendMetalCarries(trainer.tier,exploration,book,art);
            int curSt=StageGuide::detectStage(exploration);
            text(g,std::wstring(L"阶段经验打手 · ")+TrainingPlanner::tiers[trainer.tier],478,192,268,16,gold,true);
            button({756,190,62,28},L"返回",trainOpenGuide);
            text(g,std::wstring(L"当前进度：")+StageGuide::stageNames[curSt]+L"  ·  点击右侧一键加愿望单含配招",478,220,340,12,soft);
            if(recs.empty()){
                text(g,L"当前进度暂无可推荐打手，请先在「游戏进度」勾选已到地区。",478,260,340,14,soft);
            }else{
                for(size_t i=0;i<recs.size() && i<4;++i){
                    const auto& rec=recs[i];
                    int y=244+int(i)*68;
                    bool wished=pins.counts.contains(rec.species);
                    text(g,book.name(rec.species)+L" ("+rec.rank+L")  ·  敏"+std::to_wstring(rec.speedCap),478,y,236,14,rec.owned?mint:white,true);
                    button({720,y-2,98,26},wished?L"✓ 已追踪":L"+ 设目标",trainGuideWish,wished,Species(i));
                    text(g,rec.traitsSummary+L"  ·  配："+rec.recSkills[0]+L"+"+rec.recSkills[1],478,y+21,340,12,skyBlue);
                    text(g,rec.acquireNote,478,y+39,340,12,rec.owned?mint:gold);
                    if(i+1<recs.size() && i+1<4)rule(g,478,y+60,340,0xff243348);
                }
            }
            text(g,TrainingPlanner::tierHints[trainer.tier],478,518,340,12,soft);
            return;
        }
        if(trainer.rightMode==2){
            text(g,L"牧场挂机(25% EXP) · "+std::to_wstring(trainer.paddockSlots.size())+L" 只",478,194,268,16,white,true);
            button({756,190,62,28},L"返回",trainOpenPaddock);
            int per=6,pages=std::max(1,(int(trainer.paddockSlots.size())+per-1)/per);
            trainer.paddockPage=std::clamp(trainer.paddockPage,0,pages-1);
            if(trainer.paddockSlots.empty()){
                text(g,L"当前没有排队在牧场挂机的培养对象。",478,250,336,14,soft);
                text(g,L"当培养队列超过队伍空位时，超出部分会在此监控 25% 经验进度。",478,280,336,13,soft);
            }else{
                for(int i=0;i<per && trainer.paddockPage*per+i<int(trainer.paddockSlots.size());++i){
                    int idx=trainer.paddockPage*per+i;
                    const auto& ts=trainer.paddockSlots[idx];
                    int y=232+i*44;
                    auto title=(ts.ready?L"✓ ":L"")+book.name(ts.species())+L" #"+std::to_wstring(ts.uid());
                    text(g,title,478,y,236,14,ts.ready?mint:white,true);
                    if(ts.unit)text(g,ts.trainee.shortLabel(*ts.unit),478,y+20,236,12,ts.ready?mint:soft);
                    button({722,y+2,96,30},ts.ready?L"已达标":L"顶进主力",trainPaddockPromote,ts.ready,Species(idx));
                }
            }
            if(trainer.paddockPage>0)button({478,512,92,32},L"上一页",trainPaddockPage,false,Species(trainer.paddockPage-1));
            text(g,std::to_wstring(trainer.paddockPage+1)+L" / "+std::to_wstring(pages),608,520,80,14,white);
            if(trainer.paddockPage+1<pages)button({726,512,92,32},L"下一页",trainPaddockPage,false,Species(trainer.paddockPage+1));
            return;
        }

        // RightMode == 0: detail/editor for selected active slot
        if(trainer.selectedSlot<0 || trainer.selectedSlot>=int(trainer.activeSlots.size())){
            text(g,L"点击左侧保姆或培养槽查看与调整",478,260,340,15,soft);
            return;
        }
        const auto& cur=trainer.activeSlots[trainer.selectedSlot];
        if(cur.isCarry){
            const auto& c=cur.carry;
            text(g,L"保姆 · "+book.name(c.species)+L" #"+std::to_wstring(c.uid),478,194,234,16,gold,true);
            int poolIdx=-1;
            for(int i=0;i<int(trainer.carryPool.size());++i)if(trainer.carryPool[i].uid==c.uid){poolIdx=i;break;}
            if(poolIdx>=0)button({718,190,100,28},c.locked?L"🔒 已锁定":L"锁定保姆",trainLockCarry,c.locked,Species(poolIdx));
            text(g,L"Lv."+std::to_wstring(c.level)+L"  ·  敏捷上限 "+std::to_wstring(c.speedCap)+
                   L"  ·  体型 "+(c.size==2?L"L(2格)":L"S(1格)"),478,224,340,13,white);
            text(g,L"特征："+c.summary,478,246,340,13,skyBlue);
            rule(g,478,272,340);
            text(g,L"牧场保姆候选（点选锁定/替换）",478,280,340,14,white,true);
            int shown=0;
            for(int i=0;i<int(trainer.carryPool.size()) && shown<4;++i){
                const auto& cand=trainer.carryPool[i];
                int y=306+shown*46;
                auto label=(cand.locked?L"🔒 ":L"")+book.name(cand.species)+L" #"+std::to_wstring(cand.uid)+
                           L"  Lv."+std::to_wstring(cand.level);
                button({478,y,246,26},label,trainLockCarry,cand.uid==c.uid,Species(i));
                button({730,y,88,26},cand.locked?L"解锁":L"锁定换上",trainLockCarry,cand.locked,Species(i));
                text(g,std::wstring(cand.size==2?L"L · ":L"")+cand.summary,482,y+27,334,12,soft);
                ++shown;
            }
            rule(g,478,496,340);
            text(g,trainer.mode==0?TrainingPlanner::tierHints[trainer.tier]:
                 L"推图带练按综合战力挑选保姆，剩余主力格全吃 100% 经验。",478,504,340,12,soft);
            return;
        }

        // Trainee graduation goal editor
        if(!cur.unit){
            text(g,L"该个体已不在当前牧场快照中",478,240,340,14,gold);
            return;
        }
        const auto& u=*cur.unit;
        const auto& tg=cur.trainee;
        text(g,std::wstring(cur.line==0?L"主力100% · ":L"替补50% · ")+book.name(u.species)+L" #"+std::to_wstring(u.uid),
             478,194,340,16,cur.ready?mint:white,true);
        text(g,L"Lv."+std::to_wstring(std::max(0,u.level))+L"   加值 +"+std::to_wstring(std::max(0,u.plus))+
               L"   余点 "+std::to_wstring(std::max(0,u.unspentSp))+L" SP",478,220,340,13,white);
        text(g,tg.shortLabel(u),478,242,340,13,cur.ready?mint:gold,true);
        rule(g,478,264,340);
        text(g,L"毕业线设置",478,272,120,13,soft,true);
        for(int k=0;k<4;++k)
            button({478+k*86,292,80,28},TraineeGoal::kindNames[k],trainGoalKind,tg.kind==k,Species(k));

        if(tg.kind==TraineeGoal::goalForever){
            text(g,L"常驻培养：不触发达标提醒，适合终极成品持续冲级。",478,334,340,13,soft);
        }else if(tg.grouped()){
            int rowY=329;
            auto goalLine=[&](const auto& tree,int value){
                int paid=u.skillSp(tree);
                text(g,tree+L"   "+(paid<0?L"?":std::to_wstring(paid))+L" → "+std::to_wstring(value)+L" SP",
                     478,rowY,340,14,white,true);rowY+=26;
            };
            goalLine(tg.skillTree,tg.targetValue);
            for(auto& [tree,value]:tg.extra)goalLine(tree,value);
            if(tg.minimumLevel)text(g,L"同时练至 Lv."+std::to_wstring(tg.minimumLevel),478,rowY,340,13,gold);
            text(g,L"上方切换毕业线会替换这组分摊。",478,438,340,13,soft);
        }else{
            button({478,330,50,28},L"-10",trainGoalDelta,false,0);
            button({532,330,44,28},L"-1",trainGoalDelta,false,1);
            std::wstring valLabel=tg.kind==TraineeGoal::goalLevel?L"目标 Lv."+std::to_wstring(tg.targetValue):
                                  tg.kind==TraineeGoal::goalPlus?L"目标 +"+std::to_wstring(tg.targetValue):
                                  L"目标 "+std::to_wstring(tg.targetValue)+L" SP";
            text(g,valLabel,584,335,126,15,gold,true);
            button({716,330,44,28},L"+1",trainGoalDelta,false,2);
            button({764,330,54,28},L"+10",trainGoalDelta,false,3);

            if(tg.kind==TraineeGoal::goalLevel){
                button({478,368,108,28},L"Lv.10 配种",trainGoalPreset,tg.targetValue==10,10);
                button({592,368,86,28},L"Lv.20",trainGoalPreset,tg.targetValue==20,20);
                button({684,368,134,28},L"Lv.30 凑加值",trainGoalPreset,tg.targetValue==30,30);
            }else if(tg.kind==TraineeGoal::goalPlus){
                button({478,368,78,28},L"+10",trainGoalPreset,tg.targetValue==10,10);
                button({562,368,78,28},L"+25",trainGoalPreset,tg.targetValue==25,25);
                button({646,368,78,28},L"+50",trainGoalPreset,tg.targetValue==50,50);
                button({730,368,88,28},L"+100",trainGoalPreset,tg.targetValue==100,100);
            }else if(tg.kind==TraineeGoal::goalSp){
                for(size_t k=0;k<u.skills.size() && k<3;++k){
                    const auto& sk=u.skills[k];
                    auto [evName,evSp]=TrainingPlanner::directEvolution(art,sk.name);
                    int goal=evSp?evSp:TrainingPlanner::treeMaxSp(art,sk.name);
                    auto skLabel=sk.name+L"  "+std::to_wstring(std::max(0,sk.sp))+L"/"+std::to_wstring(goal)+
                                 (evName.empty()?L"":L" → "+evName);
                    button({478,366+int(k)*30,340,26},skLabel,trainGoalSkill,tg.skillTree==sk.name,Species(k));
                }
                if(u.skills.empty())text(g,L"该个体暂无已同步技能树。",478,374,340,13,soft);
            }
        }
        button({478,466,164,32},tg.preferFront?L"取消优先主力":L"优先主力 100%",trainPromote,tg.preferFront);
        button({650,466,168,32},L"移出培养队列",trainRemove);
        if(cur.ready)
            button({478,508,340,34},L"✓ 已达标 · 点此前往配种路线",trainToRoutes,true);
        else
            text(g,L"达标后会在左侧高亮，并在原野浮窗提示换人。",478,516,340,12,soft);
    }

    void syncAdvisor(){
        if(reserveLoadError){advisor={};squad={};}
        else{
            if(exploration.save!=book.autoSaveHash || exploration.slot!=book.activeSlot){
                previewG=false;showHunt=false;exploring=false;
            }
            exploration.sync(book,directory);
            auto access=exploration.access();
            if(previewG)access.breeding=true;
            advisor.update(book,art,offline,access);
        }
    }
    template<class Button>
    void drawAdvisorFull(Graphics& g,Button& button){
        syncAdvisor();
        // Full-width sub-navigation bar (y=136)
        trainer.sync(advisor,book,art,pins,directory);
        button({24,136,100,34},L"整队推荐",partyToggle,partyView || roleView);
        button({130,136,100,34},L"阶段蓝图",stageToggle,stageView);
        auto trainTabLabel=trainer.totalReady()?L"刷级·"+std::to_wstring(trainer.totalReady())+L"✓":L"刷级代练";
        button({236,136,100,34},trainTabLabel,trainToggle,trainingView);
        button({342,136,100,34},(!exploration.manual && !exploring)?L"进度·待设":L"游戏进度",huntSetup,exploring);
        button({448,136,100,34},L"单体培养",advisorSingle,!partyView && !roleView && !exploring && !stageView && !trainingView && !riseView);
        button({554,136,100,34},L"牧场升阶",riseShow,riseView);
        text(g,StageGuide::stageNames[StageGuide::detectStage(exploration)],664,145,166,13,offline?gold:mint,true);
        if(!advisor.initialized && (!stageView || reserveLoadError || book.waitingForSave)){
            pill(g,{24,180,418,378},0xff141e2e,edgeBlue);
            pill(g,{462,180,370,378},0xff172233,edgeBlue);
            text(g,L"先看看想培养的怪物",46,216,366,19,white,true);
            text(g,L"可以直接查合成树，或从阶段蓝图挑选配招。",46,264,374,14,soft);
            button({46,311,174,40},L"搜索合成树",trailFind,true);
            if(!reserveLoadError && !book.waitingForSave)button({234,311,174,40},L"查看阶段蓝图",stageToggle);
            if(progressOrigin)button({46,384,362,40},desk.lineup.visible?L"返回队伍":L"返回合成树",trailHome);
            text(g,reserveLoadError?L"保留记录异常，已暂停推荐":L"等待识别存档并同步牧场",480,218,336,17,gold,true);
            text(g,L"读档进入游戏后会自动同步牧场个体与技能。",480,260,336,14,soft);
            text(g,L"离线时可在顶部选择档案，再设置游戏进度。",480,290,336,14,skyBlue);
            return;
        }
        // Right card backdrop for all subviews
        pill(g,{462,180,370,378},0xff172233,edgeBlue);
        if(riseView){
            if(!riseGeneration || riseGeneration!=advisor.generation || riseRevision!=book.revision){
                rises=frozen?Trail::upgrades(book,*frozen,pins):std::vector<Trail>{};
                riseGeneration=advisor.generation;riseRevision=book.revision;
                riseRow=std::clamp(riseRow,0,std::max(0,int(rises.size())-1));
            }
            pill(g,{24,180,418,378},0xff141e2e,edgeBlue);
            text(g,L"现有材料能升到哪一级？",38,193,252,16,white,true);
            text(g,std::to_wstring(rises.size())+L" 个目标",335,194,92,14,mint,true);
            if(rises.empty()){
                text(g,L"暂时没有找到升阶路线",40,247,372,16,gold,true);
                text(g,L"请核对牧场库存、主力和保留设置。",40,282,375,13,soft);
            }
            int start=riseRow/6*6;
            for(int i=start;i<std::min(start+6,int(rises.size()));++i){
                const auto& nodes=rises[i].nodes;auto id=nodes.front().id;
                int y=226+(i-start)*47;
                art.icon(g,id,38,y+1,36);
                button({80,y,218,37},wide(book.entries.at(id).rank)+L"  "+book.name(id),risePick,riseRow==i,Species(i));
                text(g,std::to_wstring(nodes.size()/2)+L" 次配种",318,y+8,106,14,skyBlue,true);
            }
            button({40,516,84,30},L"上一页",prev);
            button({338,516,84,30},L"下一页",next);
            text(g,std::to_wstring(start/6+1)+L" / "+std::to_wstring(std::max<size_t>(1,(rises.size()+5)/6)),201,522,110,13,soft);
            text(g,L"按顺序配种",478,195,318,17,white,true);
            text(g,L"最多三次 · 不消耗主力和保留个体",478,227,336,13,soft);
            if(!rises.empty()){
                int step=0;
                for(auto [first,second,child]:rises[riseRow].pairings()){
                    int y=266+step*69;++step;
                    text(g,std::to_wstring(step)+L".  "+book.name(first)+L" × "+book.name(second),478,y,338,14,white,true);
                    text(g,L"→ "+wide(book.entries.at(child).rank)+L"  "+book.name(child),502,y+25,307,14,mint,true);
                }
                text(g,exploration.breeding?L"每次配种前请将双亲练到 Lv.10":L"仅供预览 · 请先确认配种已解锁",478,476,332,13,gold);
                button({478,508,338,34},L"查看合成树与材料图鉴",riseTree,true,Species(riseRow));
            }
            return;
        }
        if(trainingView){
            drawTrainingView(g,button);
            return;
        }
        if(stageView){
            const auto& archs=StageGuide::archetypes();
            stageArchIdx=std::clamp(stageArchIdx,0,int(archs.size())-1);
            stageTierIdx=std::clamp(stageTierIdx,0,3);
            stageSlotIdx=std::clamp(stageSlotIdx,0,3);
            const auto& arch=archs[stageArchIdx];
            auto ev=StageGuide::evaluate(stageArchIdx,stageTierIdx,exploration,book,art);
            int curSt=StageGuide::detectStage(exploration);

            // Left pane: archetype bar + 4-stage bar + 4 slot evolution cards + bottom CTA
            pill(g,{24,180,418,378},0xff141e2e,edgeBlue);
            for(size_t i=0;i<archs.size() && i<4;++i)
                button({38+int(i)*99,190,93,28},archs[i].shortName,stageArch,int(i)==stageArchIdx,Species(i));
            for(int s=0;s<4;++s){
                std::wstring lbl=std::wstring(s==curSt?L"★":L"")+StageGuide::stageShort[s];
                button({38+s*99,224,93,26},lbl,stageTier,s==stageTierIdx,Species(s));
            }
            for(int i=0;i<4;++i){
                const auto& se=ev.slots[i];
                int y=258+i*62;
                bool sel=(stageRightMode==1 && stageSlotIdx==i);
                std::wstring head=std::wstring(se.largeCore?L"[L] ":L"")+se.roleLabel+L" · "+book.name(se.target);
                button({38,y,390,28},head,stageSlot,sel,Species(i));
                ARGB stColor=se.state==2?mint:se.state==1?gold:soft;
                text(g,se.statusText,42,y+29,384,12,stColor);
                std::wstring skBrief=se.skills[0].targetName+L" · "+se.skills[1].targetName+L" · "+se.skills[2].targetName;
                text(g,skBrief,42,y+44,384,11,skyBlue);
            }
            rule(g,38,506,390);
            auto listLabel=L"行动清单("+std::to_wstring(ev.doneActions)+L"/"+std::to_wstring(ev.actions.size())+L")";
            button({38,514,132,34},listLabel,stageRightToggle,stageRightMode==0);
            button({176,514,140,34},L"整套加愿望单",stageApply,true);
            button({322,514,106,34},L"去配种路线",trainToRoutes);

            // Right pane: Mode 0 = Dynamic Auto-Checked Action Queue; Mode 1 = Selected Slot 3-Skill Blueprint
            if(stageRightMode==0){
                text(g,std::wstring(arch.title)+L" · "+StageGuide::stageShort[stageTierIdx],478,190,340,16,white,true);
                pill(g,{476,214,342,40},0xff1e2c40,gold);
                text(g,L"本阶段技能凹点方向",486,218,160,11,gold,true);
                text(g,arch.stageFocus[stageTierIdx],486,234,324,12,white);

                text(g,L"实时牧场行动清单  ·  已完成 "+std::to_wstring(ev.doneActions)+L" / "+std::to_wstring(ev.actions.size())+
                       L"  （怪 "+std::to_wstring(ev.readySlots)+L"/4 · 技 "+std::to_wstring(ev.readySkills)+L"/"+std::to_wstring(ev.totalSkills)+L"）",
                     478,262,340,12,ev.backupSafe?mint:gold,true);

                int y=284;
                for(size_t i=0;i<ev.actions.size() && i<5;++i){
                    const auto& a=ev.actions[i];
                    bool hasBtn=!a.ctaLabel.empty();
                    text(g,a.title,478,y,hasBtn?246:340,13,a.done?mint:white,true);
                    text(g,a.detail,478,y+19,hasBtn?246:340,11,a.done?soft:skyBlue);
                    if(hasBtn)button({732,y+2,86,28},a.ctaLabel,stageAction,!a.done,Species(i));
                    if(i+1<ev.actions.size() && i+1<5)rule(g,478,y+40,340,0xff243348);
                    y+=44;
                }
                text(g,L"点击左侧任意槽位，可查看 4 阶段演进链与三栏技能 SP 进度。",478,518,340,12,soft);
            }else{
                const auto& se=ev.slots[stageSlotIdx];
                text(g,std::wstring(se.largeCore?L"[L] ":L"")+se.roleLabel+L" · "+book.name(se.target),478,190,264,17,white,true);
                button({748,188,70,28},L"行动清单",stageRightToggle);
                text(g,L"演进链："+se.chainText,478,218,340,12,gold,true);
                text(g,se.statusText,478,238,340,12,se.state==2?mint:se.state==1?gold:soft);
                if(!se.acquireHint.empty())text(g,se.acquireHint,478,256,340,12,soft);
                rule(g,478,278,340);
                text(g,se.focus,478,286,340,12,skyBlue,true);
                for(int k=0;k<3;++k){
                    const auto& sk=se.skills[k];
                    int y=310+k*60;
                    bool canTrain=(sk.state==1 && sk.carrierUid!=0);
                    text(g,std::wstring(sk.slotKind)+L" · "+sk.targetName,478,y,canTrain?246:340,14,sk.state==3?mint:white,true);
                    text(g,sk.summary,478,y+22,canTrain?246:340,12,sk.state==3?mint:sk.state==2?gold:skyBlue);
                    if(canTrain)button({730,y+4,88,28},sk.compareParents?L"看分摊":L"送去代练",stageTrainSkill,true,Species(k));
                    if(k<2)rule(g,478,y+48,340,0xff243348);
                }
                buildLinks(button,se.target,true);
            }
            return;
        }
        if(exploring){
            auto& e=exploration;
            // Left pane: progress toggles & 6 region bulk switches
            pill(g,{24,180,418,378},0xff141e2e,edgeBlue);
            text(g,L"剧情与补抓设置",40,194,200,16,white,true);
            button({40,224,186,34},e.breeding?L"配种：已解锁":L"配种：未解锁",huntBreed,e.breeding);
            button({238,224,186,34},e.logCleared?L"原木地区：已通关":L"原木地区：未通关",huntStory,e.logCleared);
            button({40,266,186,34},Exploration::times[e.time],huntTime,e.time!=0);
            button({238,266,186,34},e.limit?L"最多去抓 "+std::to_wstring(e.limit)+L" 只":L"禁止去抓",huntLimit,e.limit>0);
            if(!e.breeding)button({40,308,384,32},previewG?L"退出试看配种方案":L"还没解锁配种？点此试看配种方案",huntPreview,previewG);
            text(g,L"按大区一键全选 / 取消",40,e.breeding?316:350,260,15,white,true);
            int ry=e.breeding?346:378;
            for(int i=0;i<6;++i)
                button({40+(i%3)*130,ry+(i/3)*40,122,34},Exploration::regions[i],huntRegion,e.regionSelected(i),Species(i));
            bool bredUnit=std::any_of(book.units.begin(),book.units.end(),[](const auto& u){return u.synced && u.plus>0;});
            if(!e.manual && !e.guesses.empty())button({40,470,384,34},L"一键确认推测的 "+std::to_wstring(e.guesses.size())+L" 个枯木地点",huntConfirm,true);
            text(g,e.error?L"进度文件读写异常，请重新确认":
                (!e.breeding && bredUnit)?L"检测到配种记录，可点上方开启「配种：已解锁」":
                L"右侧可逐个微调子地图；昼夜切换仅本次有效。",40,516,384,13,(e.error || (!e.breeding && bredUnit))?gold:soft);
            // Right pane: sub-zone checklist (9 per page)
            text(g,L"细分子地图（已选 "+std::to_wstring(e.open.size())+L" 个）",478,194,217,16,white,true);
            if(progressOrigin)button({700,186,116,32},desk.lineup.visible?L"返回队伍":L"返回合成树",trailHome,true);
            int per=9,pages=std::max(1,(int(e.zones.size())+per-1)/per);
            e.page=std::clamp(e.page,0,pages-1);
            for(int i=0;i<per && e.page*per+i<int(e.zones.size());++i){
                int k=e.page*per+i;
                const auto& zone=e.zones[k];
                bool on=e.manual?e.open.contains(zone):e.guesses.contains(zone);
                button({478,224+i*31,338,27},(on?(e.manual?L"✓  ":L"推测  "):L"")+zone,huntArea,e.manual && on,Species(k));
            }
            if(e.page)button({478,510,92,32},L"上一页",huntPage,false,Species(e.page-1));
            text(g,std::to_wstring(e.page+1)+L" / "+std::to_wstring(pages),608,518,80,14,white);
            if(e.page+1<pages)button({724,510,92,32},L"下一页",huntPage,false,Species(e.page+1));
            return;
        }
        if(partyView){
            squad.sync(advisor,book,art);
            const auto& team=squad.plan();
            if(!team.members.empty() && (squad.row<0 || squad.row>=int(team.members.size())))squad.row=0;
            // Left pane: controls + 8-slot roster + bottom actions
            pill(g,{24,180,418,378},0xff141e2e,edgeBlue);
            if(!squad.viewing){
                for(int i=0;i<3;++i){
                    button({38+64*i,192,58,30},PartyPlanner::scenes[i],partyScene,squad.scene==i,Species(i));
                }
                button({236,192,92,30},L"主力体检",buildRoles,false);
                button({334,192,94,30},!advisor.access.breeding?L"配种未解锁":squad.budget?L"配种≤"+std::to_wstring(squad.budget):std::wstring(L"零配种"),
                       advisor.access.breeding?partyCost:huntSetup,squad.budget>0,Species((squad.budget+1)%3));
            }else{
                text(g,std::wstring(PartyPlanner::scenes[team.scene])+L" · 已采用方案",40,197,220,16,mint,true);
                button({296,192,130,30},L"看新推荐",partySaved);
            }
            for(int sideIndex=0;sideIndex<2;++sideIndex){
                int x=38+198*sideIndex;
                text(g,std::wstring(sideIndex?L"替补   ":L"主力   ")+std::to_wstring(team.slots[sideIndex])+L" / 4",x+4,230,180,14,sideIndex?skyBlue:mint,true);
                int start=sideIndex?team.front:0,end=sideIndex?int(team.members.size()):team.front;
                for(int i=start;i<end;++i){
                    const auto& b=team.members[i];
                    int y=252+52*(i-start);
                    button({x,y,190,28},PartyPlanner::identity(book,b),partyRow,squad.row==i && !showHunt,Species(i));
                    auto note=std::wstring(PartyPlanner::size(b)==2?L"L · ":L"")+PartyPlanner::labels[b.role()]+L" · "+b.moves.front().move;
                    if(squad.checklist)note=squad.nextAction(book,i);
                    text(g,note,x+4,y+29,184,12,b.depth() || b.catches()?gold:soft);
                }
            }
            rule(g,38,464,390);
            auto added=team.coverage&~team.before,lost=team.before&~team.coverage;
            std::wstring summary;
            if(added)summary+=L"补上 "+PartyPlanner::names(added);
            if(lost)summary+=(summary.empty()?L"":L" · ")+std::wstring(L"失去 ")+PartyPlanner::names(lost);
            int missingRoles=(team.scene==2?37:team.scene==1?29:7)&~team.coverage;
            if(summary.empty())summary=missingRoles?L"仍缺 "+PartyPlanner::names(missingRoles):L"主力职责覆盖不变";
            int catches=0;
            for(auto [id,count]:team.catches)catches+=count;
            text(g,L"补抓 "+std::to_wstring(catches)+L" 只 · 配种 "+std::to_wstring(team.steps)+L" 次   "+summary,38,470,390,12,skyBlue,true);
            button({230,492,94,28},L"去哪抓",huntList,showHunt);
            if(!squad.viewing)button({328,492,98,28},!advisor.access.limit?L"补抓上限 0":squad.withCatch?L"允许补抓":L"仅牧场",
                advisor.access.limit?huntParty:huntSetup,squad.withCatch);
            else button({328,492,98,28},L"撤销采用",partyUndo);
            button({230,524,94,28},squad.checklist?L"看职责":L"看怎么练",partySteps,squad.checklist);
            if(squad.viewing){
                text(g,squad.changed?L"牧场已变化 · 请复核":L"本次会话已采用",38,528,184,13,squad.changed?gold:mint,true);
            }else{
                if(previewG)button({38,492,184,56},L"退出试看配种",huntPreview);
                else if(team.estimated)button({38,492,184,56},L"先选已到地区",huntSetup,true);
                else if(team.canAdopt())button({38,492,184,56},team.full()?L"采用此阵容":L"采用 · 替补可留空",partyAdopt,true);
                else text(g,L"可用怪不足，先去抓怪或放宽条件",38,510,186,13,gold);
                if(squad.adopted)button({328,524,98,28},L"回已采用",partySaved);
            }
            // Right pane: either hunt list or selected member details (no page jump!)
            if(showHunt){
                auto missing=team.missing(book);
                text(g,team.estimated?L"地点尚未确认，请先去「游戏进度」勾选":L"整队需要去抓的怪",478,194,340,17,gold,true);
                int y=232;
                for(auto [id,n]:team.catches){
                    std::wstring use;
                    for(auto& m:team.members)if(m.spots.contains(id)){
                        if(!use.empty())use+=L"、";
                        use+=m.depth()?L"用于配 "+book.name(m.target):L"直接培养";
                    }
                    text(g,book.name(id)+L" ×"+std::to_wstring(n)+L"  ·  "+(missing[id]?L"还缺 "+std::to_wstring(missing[id])+L" 只":L"已抓齐，可重算"),478,y,340,15,mint,true);
                    text(g,team.spots.at(id),478,y+24,340,13,white);
                    text(g,use,478,y+46,340,13,soft);
                    y+=80;
                }
                if(team.catches.empty())text(g,squad.withCatch?L"暂无补抓方案，请检查已选地区和上限。":L"无需补抓。可在「游戏进度」设置补抓上限。",478,242,340,14,soft);
                button({478,510,130,32},L"看队员详情",huntList);
            }else if(squad.row>=0 && squad.row<int(team.members.size())){
                const auto& b=team.members[squad.row];
                auto title=std::wstring(squad.row<team.front?L"主力 · ":L"替补 · ")+PartyPlanner::identity(book,b);
                text(g,title,478,192,340,17,white,true);
                const auto& alt=team.alternatives[squad.row];
                text(g,squad.viewing && squad.changed?L"旧方案已过期，请返回查看新阵容":
                     alt.empty()?L"队外暂无同体型替代":L"同定位可换："+alt,478,220,340,13,gold);
                drawMember(g,button,&b,true,248);
            }else{
                text(g,L"点击左侧任意队员查看配招与配种步骤",478,260,340,15,soft);
            }
            return;
        }
        if(roleView){
            // Left pane: 4 core role checks
            pill(g,{24,180,418,378},0xff141e2e,edgeBlue);
            text(g,L"主力四大职责体检",40,194,260,17,white,true);
            int y=230;
            for(const auto& row:ranchAdvice(book,art)){
                text(g,row.role,40,y,106,15,white,true);
                if(auto u=row.unit){
                    auto status=row.covered?L"主力已有":row.invest==0?L"直接上阵":row.missing()?L"需再练级":L"现在可点";
                    text(g,std::wstring(status)+L" · "+book.name(u->species)+L" #"+std::to_wstring(u->uid),148,y,278,14,row.covered?mint:gold,true);
                    text(g,row.skill+L"  "+std::to_wstring(row.threshold)+L" SP → "+row.move,40,y+23,384,13,white);
                    auto next=row.invest?L"还需 "+std::to_wstring(row.invest)+L" SP（缺 "+std::to_wstring(row.missing())+L" SP）":
                        std::wstring(Individual::partyLabel(u->party))+L" · 已学会";
                    text(g,next,40,y+44,384,12,soft);
                }else text(g,L"暂无已确认候选",148,y,278,14,soft);
                y+=80;
            }
            // Right pane: summary & quick jump
            text(g,L"怎么用体检结果？",478,198,336,17,white,true);
            text(g,L"1. 标绿「主力已有」表示当前主力已覆盖该职责。",478,238,336,14,mint);
            text(g,L"2. 标金表示牧场里有现成候选，按提示加点或换上阵即可。",478,274,336,14,gold);
            text(g,L"3. 四项各自独立，不可共用同一只怪的剩余 SP。",478,310,336,14,soft);
            text(g,L"想看当前进度该做什么毕业队或凹什么技能？",478,366,336,14,skyBlue,true);
            button({478,402,162,36},L"返回整队推荐",partyToggle,true);
            button({650,402,162,36},L"去看阶段目标",stageToggle);
            return;
        }
        // Single-monster build advisor (left: filters + 3 rich candidate cards; right: full details)
        pill(g,{24,180,418,378},0xff141e2e,edgeBlue);
        const auto* b=advisor.current();
        if(!advisor.locked){
            static constexpr const wchar_t* modes[]={L"综合",L"现有",L"配1次",L"配2次",L"去抓"};
            for(int i=0;i<5;++i){
                if(!advisor.access.breeding && (i==2 || i==3))continue;
                button({38+79*i,194,73,32},modes[i],buildFilter,advisor.filter==i,Species(i));
            }
            if(!advisor.access.breeding)button({196,194,152,32},L"试看配种方案",huntPreview);
            const auto& list=advisor.lists[advisor.filter];
            for(int i=0;i<int(list.size());++i){
                const auto& cand=list[i];
                int cy=242+96*i;
                bool sel=i==advisor.index;
                auto tag=cand.depth()?(cand.catches()?L"抓+配"+std::to_wstring(cand.depth()):L"配"+std::to_wstring(cand.depth())+L"次"):cand.catches()?L"去抓":L"现有";
                button({38,cy,390,34},book.name(cand.target)+L"  ·  "+RanchBuild::roles[cand.role()]+L"  ·  "+tag,buildSelect,sel,Species(i));
                const auto& core=cand.moves.front();
                text(g,std::wstring(cand.stage())+L"  ·  "+core.tree+L" "+std::to_wstring(core.goal)+L" SP → "+core.move,46,cy+40,378,13,sel?gold:soft);
                if(i+1<int(list.size()))rule(g,44,cy+80,378,0xff243348);
            }
            if(list.empty()){
                text(g,advisor.filter==4?L"当前没有更值得去抓的怪":advisor.filter>1?L"没有找到符合条件的配种方案":L"暂无可推荐的培养方案",44,264,378,16,white,true);
                text(g,advisor.filter==4?L"点上方「游戏进度」选好已到达地区、昼夜和补抓上限。":L"请先同步牧场技能，或放宽保留/配种设置。",44,300,378,14,soft);
            }
        }else{
            text(g,L"已锁定方案  ·  "+book.name(b->target),40,204,384,18,gold,true);
            text(g,advisor.changed?L"牧场或材料已变化，请先在右侧解锁重新核对":L"本次会话内固定此方案，方便对照培养，不会改动愿望单。",40,244,384,14,advisor.changed?gold:soft);
        }
        if(b){
            text(g,book.name(b->target),478,194,250,19,white,true);
            drawMember(g,button,b,false,232);
        }else{
            text(g,L"在左侧选择一个培养方案查看详情",478,260,340,15,soft);
        }
    }
    void paint(Graphics& g){
        if(trailView && !hwnd && (!itinerary.nodes.empty() || desk.picker.active)){
            auto saved=g.Save();g.ScaleTransform(.65f,.65f);
            desk.paint(*this,g,1316,947);g.Restore(saved);return;
        }
        configure(g);g.Clear(Color(journalInk));hits.clear();art.wanted.clear();
        art.skillHit={};art.skillHitName.clear();art.traitHits.clear();
        art.stepHits.clear();
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        SolidBrush divider{Color(edgeBlue)},accent{Color(gold)};
        if(art.banner)g.DrawImage(art.banner.get(),229,0,288,63);
        rule(g,0,63,width);
        crestIcon(g,41,31,19);
        text(g,L"原野手记",68,14,109,22,white,true);
        if(searchable()){
            bool searchFocused=search && GetFocus()==search;
            int sx=24,sw=182;
            if(tab==medals){sx=24;sw=offline?246:178;}
            else if(inRanch()){sx=24;sw=238;}
            else if(tab==dex || tab==skills){sx=128;sw=126;}
            pill(g,{sx,139,sw,38},panelBlue,searchFocused?gold:edgeBlue);
            Pen glass{Color(searchFocused?gold:soft),1.5f};g.DrawEllipse(&glass,sx+13,150,12,12);g.DrawLine(&glass,sx+23,161,sx+28,166);
        }
        auto button=[&](Box b,const std::wstring& title,int action,bool on=false,Species id=0){
            const bool focus=int(hits.size())==cursor;
            const bool over=focus || int(hits.size())==hover;
            hits.push_back({b,action,id});
            const bool mainTab=b.y==84 && b.h==42;
            const bool infoTab=(action>=attributes && action<=uses) || action==monsterSkills;
            const bool subTab=action==displayPage || action==gamePage;
            const bool quiet=action==detail || action==inspectRecipe || action==jump || action==findPlace || action==prev || action==next;
            const bool wish=(action==inc || (action==remove && tab==dex && !selected)) && ((tab==dex && !selected) || (tab==nearby && !pins.counts.contains(id)));
            const bool pinned=wish && pins.counts.contains(id);
            DWORD ink=on?gold:over?white:soft;
            if(mainTab){
                if(on || over)pill(g,{b.x+1,b.y+2,b.w-3,b.h-5},on?gold:0xff24334a,on?0xffffe4b6:0xff4a6485);
                if(on)ink=journalInk;
            }else if(subTab){
                if(over || on)pill(g,b,on?0xff332e2a:panelBlue,focus?white:on?0xff8b6b42:edgeBlue);
                if(on)g.FillRectangle(&accent,b.x+48,b.y+b.h-2,b.w-96,2);
            }else if(infoTab){
                if(over && !on)pill(g,{b.x+4,b.y+4,b.w-8,b.h-8},0xff2b3b55,0xff476082);
                if(on)g.FillRectangle(&accent,b.x+18,b.y+b.h-3,b.w-36,2);
            }else if(action==close){
                pill(g,b,over?0xff4d2833:panelBlue,focus?gold:over?0xffc46273:edgeBlue);
                ink=over?white:soft;
            }else if(wish){
                ink=pinned?journalInk:over?0xffffe4b0:gold;
                pill(g,b,pinned?(over?0xffffdda8:gold):over?0xff3e352d:0xff232833,focus?white:over || pinned?gold:0xff6c5a40);
            }else if(quiet){
                if(over)pill(g,b,0xff26364d,focus?gold:0xff4c698c);
                ink=over?white:skyBlue;
            }else{
                pill(g,b,on?(over?0xffffdda8:gold):(over?0xff2d3f58:panelBlue),
                         focus?(on?white:gold):over?skyBlue:on?0xffffe5b1:edgeBlue);
                if(on)ink=journalInk;
            }
            if(focus && !infoTab){
                Pen ring{Color(on?white:gold),1.6f};
                GraphicsPath fp;int r=std::min({18,b.w,b.h});
                fp.AddArc(b.x-1,b.y-1,r,r,180,90);fp.AddArc(b.x+b.w-r+1,b.y-1,r,r,270,90);
                fp.AddArc(b.x+b.w-r+1,b.y+b.h-r+1,r,r,0,90);fp.AddArc(b.x-1,b.y+b.h-r+1,r,r,90,90);
                fp.CloseFigure();g.DrawPath(&ring,&fp);
            }
            Font f(L"Microsoft YaHei",mainTab?15.f:14.f,on || mainTab || infoTab || subTab?FontStyleBold:FontStyleRegular,UnitPixel);
            SolidBrush brush{Color(ink)};
            StringFormat fmt;fmt.SetAlignment(StringAlignmentCenter);fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);fmt.SetTrimming(StringTrimmingEllipsisCharacter);
            g.DrawString(title.c_str(),-1,&f,RectF(REAL(b.x),REAL(b.y),REAL(b.w),REAL(b.h)),&fmt,&brush);
        };
        int known=0;
        if(frozen)for(auto& [id,row]:frozen->inventory)if(id>=Book::offset && row.owned)++known;
        SolidBrush statusDot{Color(offline || !known?soft:mint)};
        g.FillEllipse(&statusDot,508,28,7,7);
        text(g,offline?(stockStamp.empty()?L"离线  ·  无记录":stockStamp):L"快照  "+std::to_wstring(known)+L" / "+std::to_wstring(book.entries.size()),522,20,130,13,soft);

        button({656,13,58,36},L"设置",settings,tab==settings);
        if(!progressOrigin)button({720,13,116,36},offline?L"关闭  ×":L"F10 返回",close);
        const bool onExplore=(tab==nearby && !inRanch() && !advisorOpen) || tab==medals;
        const bool onDex=tab==dex || tab==skills;
        const bool onPlan=tab==goals || tab==routes;
        button({24,84,59,42},L"探索",offline?medals:nearby,onExplore);
        {
            const auto mainGoal=deskGoal();
            if(progressOrigin || mainGoal){
                auto hint=progressOrigin?std::wstring(!desk.picker.active?L"‹  返回合成树":
                        desk.lineup.visible?(desk.lineup.page==LineupPage::plans?L"‹  返回计划":L"‹  返回队伍"):
                        desk.picker.group==TrailPicker::team?L"‹  返回配队推荐":
                        desk.picker.group==TrailPicker::ranch?L"‹  返回牧场选材":L"‹  返回选目标"):
                        std::wstring(!itinerary.nodes.empty()?L"继续 · ":!storedTrail.nodes.empty()?L"固定 · ":L"追踪 · ")+book.name(mainGoal);
                button(progressOrigin?Box{720,13,116,36}:Box{178,13,157,36},hint,trailHome,progressOrigin.has_value());
            }
            // The main button resumes work. Search is always available, even without a goal.
            const int idx=int(hits.size());
            const bool hot=cursor==idx || hover==idx;
            const bool searchHot=cursor==idx+1 || hover==idx+1;
            pill(g,{87,85,138,40},hot || searchHot?0xff344156:0xff1e2b3d,hot || searchHot?white:gold);
            Pen stem{Color(gold),1.6f};
            g.DrawLine(&stem,100,105,106,105);g.DrawLine(&stem,106,99,106,111);
            for(int y:{99,111}){
                g.DrawLine(&stem,106,y,113,y);g.FillEllipse(&accent,111,y-2,5,5);
            }
            g.FillEllipse(&accent,97,102,6,6);
            text(g,L"合成树",123,94,62,16,gold,true);
            hits.push_back({{87,84,99,42},trailHome,0});
            hits.push_back({{186,84,39,42},trailFind,0});
            Pen sep{Color(edgeBlue),1.f};g.DrawLine(&sep,186,93,186,117);
            Pen glass{Color(searchHot?gold:white),1.8f};
            g.DrawEllipse(&glass,197,97,12,12);g.DrawLine(&glass,207,107,213,113);
        }
        button({230,84,60,42},L"队伍",lineupHome,inAdvisor());
        button({294,84,59,42},L"图鉴",dex,onDex);
        auto planLabel=pins.totalGoals()?L"规划 "+std::to_wstring(pins.totalGoals()):std::wstring(L"规划");
        button({360,84,78,42},planLabel,goals,onPlan);
        firstContent=int(hits.size());
        if(tab==goals)button({188,138,66,34},L"选目标",trailFind);
        auto filterButton=[&](int used,const wchar_t* selection=L""){
            std::wstring label=used==1 && *selection?selection:L"筛选";
            if(used>1 || (used==1 && !*selection))label+=L"("+std::to_wstring(used)+L")";
            label+=L" · "+std::to_wstring(ids.size())+L" ▾";
            if(tab==medals){
                if(offline)button({282,139,156,38},filterOpen?L"完成筛选  ✓":label,filter,filterOpen || used>0);
                else{
                    button({208,139,114,38},filterOpen?L"完成筛选  ✓":label,filter,filterOpen || used>0);
                    button({328,139,110,38},L"附近怪物",nearby,false);
                }
                return;
            }
            if(!selected && (tab==dex || tab==skills)){
                button({24,139,48,38},L"怪物",dex,tab==dex);
                button({74,139,48,38},L"技能",skills,tab==skills);
                button({260,139,88,38},filterOpen?L"完成 ✓":(used?L"筛选("+std::to_wstring(used)+L")":L"筛选 ▾"),filter,filterOpen || used>0);
                std::wstring order=tab==skills?skillOrders[skillSort]:dexOrders[sortMode];
                button({354,139,84,38},order+(sortOpen?L"▴":L"▾"),sortMenu,sortOpen);
                return;
            }
            button({213,139,114,38},filterOpen?L"完成筛选  ✓":label,filter,filterOpen || used>0);
            std::wstring order=tab==skills?skillOrders[skillSort]:dexOrders[sortMode];
            button({334,139,104,38},order+(sortOpen?L"  ▴":L"  ▾"),sortMenu,sortOpen);
        };
        auto orderPanel=[&](){
            Profiles::backdrop(g,0xff265359);
            text(g,tab==skills?L"技能排序":L"怪物排序",480,96,180,20,white,true);
            text(g,std::to_wstring(ids.size())+(tab==skills?L" 项技能":L" 种怪物"),719,102,100,14,gold,true);
            text(g,L"选择后立即排序，保留搜索词和筛选条件。",480,136,340,14,soft);
            const wchar_t* skillNotes[]={
                L"查效果时优先牧场和原野来源",L"优先有未保留来源怪的固有技能",
                L"先看最早能学会的招式",L"先看固定消耗最低的招式",L"按技能图鉴原顺序浏览",L"先看缺口，再看地点和合成步数"};
            static_assert(std::size(skillNotes)==std::size(skillOrders));
            for(int i=0;i<orderCount();++i){
                int y=178+i*(tab==skills?45:41);
                const auto* label=tab==skills?skillOrders[i]:dexOrders[i];
                std::wstring note;
                if(tab==skills)note=skillNotes[i];
                else if(i==0)note=L"按图鉴编号从小到大";
                else if(i==dexRanch)note=offline?L"上次同步时持有的怪物靠前":L"牧场持有的怪物靠前";
                else{
                    const auto& leader=statLeaders[i-1];
                    note=leader.id?L"最高 "+std::to_wstring(leader.cap)+L"  ·  "+
                        (leader.ties>1?std::to_wstring(leader.ties)+L" 种并列":book.name(leader.id)):L"暂无可比较的怪物";
                }
                button({480,y,115,33},label,setSort+i,currentOrder()==i);
                text(g,note,607,y+7,211,13,currentOrder()==i?mint:soft);
            }
            if(tab==skills){
                rule(g,480,451,332);
                text(g,L"获取难度按单项估算，排除主力和保留个体。",480,463,339,13,soft);
                text(g,L"地点仅作线索，合成步数只计算技能前置。",480,487,339,13,soft);
            }
            text(g,L"↑ ↓ 选择    ·    Enter 确认    ·    Esc 收起",480,519,336,13,skyBlue);
        };
        auto filterFooter=[&](){
            button({480,504,116,34},L"清空筛选",clearFilter);
            button({685,504,126,34},L"完成筛选",filter,true);
        };
        auto profilePanel=[&](){
            Profiles::backdrop(g,0xff274863);
            text(g,L"本地档案  ·  存档隔离",480,96,320,20,white,true);
            int baseY=166;
            if(book.autoSaveHash){
                pill(g,{478,130,342,68},0xff183238,mint);
                text(g,(book.liveRanch?L"自动识别（实时同步） · ":L"自动识别（上次存档） · ")+book.autoLabel,488,137,322,13,mint,true);
                std::wstring meta=L"个体 "+std::to_wstring(book.units.size())+L" 只  ·  保留 "+std::to_wstring(book.reservedSpeciesCount())+L" 种";
                if(book.autoPlaySeconds){
                    meta+=L"  ·  游玩 "+std::to_wstring(book.autoPlaySeconds/3600)+L"h"+std::to_wstring((book.autoPlaySeconds%3600)/60)+L"m";
                }
                text(g,meta,488,164,322,12,gold);
                baseY=212;
            }else{
                text(g,L"连接游戏后自动识别当前存档；离线可切换手动档案。",480,130,336,13,soft);
            }
            const int stepY=book.autoSaveHash?62:72;
            for(int slot=0;slot<=RanchProfile::maxSlots;++slot){
                int y=baseY+slot*stepY;
                bool active=!book.autoSaveHash && book.activeSlot==slot;
                button({480,y,118,36},RanchProfile::slotLabel(slot),setProfile+slot,active);
                std::wstring desc;
                if(slot==0){
                    auto s=RanchProfile::peekSlot(directory,0,[&](Species id){return book.entries.contains(id);},book.entries.size());
                    desc=s.corrupted?L"reserves.txt 格式异常":L"共用保留 "+std::to_wstring(s.reserves)+L" 种 · 不启用个体";
                }else{
                    auto s=RanchProfile::peekSlot(directory,slot,[&](Species id){return book.entries.contains(id);},book.entries.size());
                    desc=s.corrupted?L"profile-"+std::to_wstring(slot)+L".txt 格式异常":
                        L"独立保存 · 保留 "+std::to_wstring(s.reserves)+L" 种 · 个体 "+std::to_wstring(s.units)+L" 只";
                }
                text(g,desc,608,y+8,214,13,active?mint:soft);
            }
            text(g,L"不同档案之间不会互相推荐已确认掌握的技能。",480,480,336,13,gold);
            text(g,L"↑ ↓ 选择    ·    Enter 确认    ·    Esc 收起",480,516,336,13,skyBlue);
        };
        auto sourcePanel=[&](){
            auto counted=[](const wchar_t* name,int n){return std::wstring(name)+L"  "+std::to_wstring(n);};
            if(tab==skills){
                Profiles::backdrop(g,0xff265359);
                text(g,L"技能筛选",480,96,148,20,white,true);
                text(g,L"符合条件  "+std::to_wstring(ids.size())+L" 项",686,102,131,14,gold,true);
                text(g,L"特技效果",480,134,184,14,soft,true);
                for(int k=0;k<int(std::size(effects));++k)
                    button({480+k%4*85,157+k/4*33,78,28},effects[k],setEffect+k,skillEffect==k);
                text(g,L"作用范围",480,260,180,14,soft,true);
                for(int k=0;k<int(std::size(scopes));++k)
                    button({480+k*68,283,61,28},scopes[k],setScope+k,skillScope==k);
                text(g,L"获得方式",480,318,180,14,soft,true);
                for(int k=0;k<5;++k)
                    button({480+k%3*113,341+k/3*33,106,28},counted(skillSources[k],sourceCounts[k]),setSkillSource+k,skillFilter==k);
                const auto* unitBound=bindUnit?book.findUnit(bindUnit):nullptr;
                text(g,unitBound?L"为"+book.name(unitBound->species)+L" #"+std::to_wstring(unitBound->uid)+L"确认技能":
                     bindMonster?L"为"+book.name(bindMonster)+L"配招":L"愿望单",480,410,334,14,soft,true);
                const wchar_t* labels[]={L"全部",(bindMonster || bindUnit)?L"已选":L"已加入",(bindMonster || bindUnit)?L"未选":L"未加入"};
                for(int k=0;k<3;++k)button({480+k*113,433,106,28},counted(labels[k],stateCounts[k]),setSkillState+k,skillState()==k);
                text(g,ids.empty()?L"没有匹配的技能，试试其他条件或关键词。":
                     !skillQuery.empty()?L"清空筛选会保留搜索词。":
                     skillEffect || skillScope?L"点击左侧技能，符合条件的招式会标成金色。":L"想给全队加血？选「回血」和「全体」。",480,471,334,13,soft);
            }else{
                Profiles::backdrop(g,0xff735133);
                text(g,L"小徽章筛选",480,104,326,20,white,true);
                text(g,L"符合条件  "+std::to_wstring(ids.size())+L" 条  ·  点击左侧「追踪」标记地点",480,138,340,13,gold);
                text(g,L"线索类型",480,180,180,14,soft,true);
                for(int k=0;k<3;++k){
                    int x=k==0?480:480+(k-1)*170,y=k==0?205:251;
                    button({x,y,k==0?332:162,38},counted(spotSources[k],sourceCounts[k]),setSpotSource+k,spotView==k);
                }
                text(g,L"容器",480,315,220,14,soft,true);
                button({480,341,332,38},counted(potsOnly?L"只看罐子  ✓":L"只看罐子",stateCounts[1]),onlyPots,potsOnly);
                if(ids.empty())text(g,L"没有匹配的结果，试试其他选项或关键词。",480,451,334,13,soft);
                else if(!spotQuery.empty())text(g,L"清空筛选会保留搜索词。",480,451,334,13,soft);
            }
            filterFooter();
        };
        int active=cursor>=7?cursor:hover;
        if(tab!=settings && !inAdvisor())for(int i=0;i<4 && page*perPage+i+1<int(ids.size());++i)
            rule(g,28,249+i*66,406,0xff243348);
        if(inAdvisor()){
            if(profileOpen)profilePanel();
            else drawAdvisorFull(g,button);
        }else if(tab==medals){
            if(!search)text(g,spotQuery.empty()?L"搜索地点、容器   Ctrl+F":spotQuery,60,146,207,14,soft);
            if(ids.empty()){
                text(g,L"没有匹配的线索",55,258,360,19,white,true);
                text(g,L"试试缩短地点名称，或调整线索类型。",55,299,360,14,soft);
                if(spotView || potsOnly)button({55,340,122,34},L"清空筛选",clearFilter);
                if(!spotQuery.empty())button({188,340,122,34},L"清空搜索",clearSearch);
            }
            filterButton((spotView!=0)+int(potsOnly),potsOnly?L"只看罐子":spotSources[spotView]);

            for(int i=0;i<perPage && page*perPage+i<int(ids.size());++i){
                auto id=ids[page*perPage+i];int y=196+66*i;
                auto& spot=spots[id-1];
                text(g,spot.type,26,y+1,48,13,spot.fixed?gold:lilac,true);
                text(g,spot.area,78,y,251,16,white,true);
                text(g,spot.hint,78,y+24,263,13,soft);
                button({350,y+4,88,34},tracked==id?L"取消追踪":L"追踪",trackSpot,tracked==id,id);
            }
            if(profileOpen)profilePanel();
            else if(filterOpen)sourcePanel();
            else{
                Profiles::backdrop(g,0xff735133);
                LinearGradientBrush shine(Point(490,108),Point(530,162),Color(0xffffed91),Color(0xffe48624));
                SolidBrush coin{Color(0xffb77824)};
                g.FillEllipse(&coin,483,109,57,57);g.FillEllipse(&shine,485,107,53,53);
                Pen rim{Color(0xff9a5417),1.6f};g.DrawEllipse(&rim,489,111,45,45);
                text(g,L"★",496,114,44,29,0xff89531d,true);
                text(g,L"★",496,112,44,29,0xfffff5a0,true);
                text(g,L"小徽章",559,110,180,22,white,true);
                text(g,L"探索指南   /   "+std::to_wstring(std::size(spots))+L" 条线索",559,145,200,13,gold);
                text(g,tracked?L"追踪中  ·  "+std::wstring(spots[tracked-1].type):L"地点追踪",482,225,190,14,mint,true);
                text(g,tracked?spots[tracked-1].area:L"选择左侧地点",482,258,320,18,white,true);
                text(g,tracked?spots[tracked-1].hint:L"追踪后在原野清单显示地点",482,288,320,14,soft);
                g.FillRectangle(&divider,482,319,326,1);
                text(g,scanSummary(),480,334,326,15,stars?gold:containerFeed?mint:soft,true);
                text(g,scanTip(),480,359,330,13,soft);
                text(g,L"物件",480,397,40,14,soft,true);
                button({518,389,38,37},L"关",setContainer,containerMode==0);
                button({560,389,64,37},L"仅徽章",setContainer+1,containerMode==1);
                button({628,389,50,37},L"全部",setContainer+2,containerMode==2);
                button({686,389,126,37},showPlants?L"树根与花  开":L"树根与花  关",togglePlants,showPlants);
                text(g,L"怪物掉落机会",480,437,326,14,gold,true);
                text(g,L"宝箱怪、食人箱、恶魔罐、罐子怪",480,460,328,13,soft);
                button({482,492,152,40},notifyMedals?L"掉落提醒   开":L"掉落提醒   关",alert,notifyMedals);
                if(!offline)button({644,492,163,40},medalFocus?L"显示全部目标":L"只看徽章",focusMedals,medalFocus);
            }
        }else if(tab==skills){
            if(!search)text(g,skillQuery.empty()?L"技能或效果，如群奶":skillQuery,60,146,138,14,soft);
            const wchar_t* stateLabel=skillState()==1?((bindMonster || bindUnit)?L"已选":L"已加入"):((bindMonster || bindUnit)?L"未选":L"未加入");
            std::wstring effectLabel=skillScope?scopes[skillScope]:L"";
            if(skillEffect)effectLabel+=effects[skillEffect];
            filterButton((skillFilter!=0)+(skillState()!=0)+!effectLabel.empty(),
                         !effectLabel.empty()?effectLabel.c_str():skillFilter?skillSources[skillFilter]:stateLabel);
            if(skillIds.empty())text(g,L"未找到符合条件的技能",42,267,395,16,soft);
            int rowFocus=previewSkill;
            if(page*perPage<int(skillIds.size())){
                bool onPage=false;
                for(int j=page*perPage;j<std::min(int(skillIds.size()),page*perPage+perPage);++j)
                    if(skillIds[j]==rowFocus){onPage=true;break;}
                if(!onPage)rowFocus=skillIds[page*perPage];
            }
            for(int i=0;i<perPage && page*perPage+i<int(skillIds.size());++i){
                int tidx=skillIds[page*perPage+i],y=196+66*i;
                const auto& tn=art.talentOrder[tidx];
                const auto& ti=art.talentInfo.at(tn);
                if(rowFocus==tidx)pill(g,{23,y-8,420,60},0xff223248,skillLocked || cursor==int(hits.size())?gold:0xff56708c);
                if(!filterOpen && !sortOpen)hits.push_back({{24,y-8,415,60},focusTalent,Species(tidx)});
                bool hasEvo=!ti.evo.empty();
                const auto* activeUnit=bindUnit?book.findUnit(bindUnit):nullptr;
                bool starred=activeUnit?activeUnit->hasSkill(tn):bindMonster?pins.hasMonsterSkill(bindMonster,tn):pins.hasSkill(tn);
                text(g,(starred?L"★ ":L"")+tn,32,y,290,16,starred?gold:white,true);
                if(skillSort==acquisition && skillCosts.contains(tn)){
                    const auto& cost=skillCosts.at(tn);
                    text(g,cost.note(),32,y+25,401,13,cost.missing || cost.pending?gold:mint);
                    if(skillMatches[tidx].count)text(g,ti.steps[skillMatches[tidx].first].effect,305,y+1,130,13,skyBlue);
                    continue;
                }
                if(skillMatches[tidx].count)text(g,skillMatchLine(tidx),32,y+25,317,13,gold);
                else text(g,hasEvo?ti.evo:(ti.summary.empty()?L"暂无说明":ti.summary),32,y+25,310,13,hasEvo?gold:soft);
                const auto& node=art.skillCtx.talents.at(tn);
                if(skillMatches[tidx].confirmed){
                    auto label=skillMatches[tidx].confirmedSp>=0?
                        L"已确认 SP "+std::to_wstring(skillMatches[tidx].confirmedSp):std::wstring(L"已确认掌握");
                    text(g,label,336,y+12,104,13,mint,true);
                }else if(skillMatches[tidx].confirmedReserved){
                    text(g,L"已确认·保留",342,y+12,96,13,gold,true);
                }else if(skillMatches[tidx].hasSource){
                    text(g,offline?L"上次有对应怪物":L"牧场有对应怪物",332,y+12,108,13,mint,true);
                }else if(skillMatches[tidx].wild){
                    text(g,L"有原野地点",350,y+12,88,13,mint,true);
                }else if(!ti.owners.empty() && node.kind!=SkillNode::random){
                    text(g,std::to_wstring(ti.owners.size())+L" 种怪物",354,y+12,82,13,mint,true);
                }else{
                    pill(g,{356,y+8,74,26},0xff2c2920,gold);
                    text(g,node.sourceLabel(),363,y+13,64,12,gold,true);
                }
            }
        }else if(tab==dex || tab==routes){
            static const wchar_t* filters[]={L"全部",L"未收集",L"持有",L"缺料",L"未知"};
            if(tab==routes){
                bool hasAnyGoal=!pins.counts.empty() || !pins.allWantedSkills().empty();
                button({24,138,88,34},L"目标 "+std::to_wstring(pins.totalGoals()),goals,false);
                button({116,138,68,34},L"路线",routes,true);
                if(hasAnyGoal){
                    button({192,138,96,34},routeFocusOnly?L"仅看当前":L"全部步骤",toggleRouteFocus,routeFocusOnly);
                    button({294,138,144,34},std::wstring(L"策略·")+prefs[book.preference]+(preferenceOpen?L" ▴":L" ▾"),prefer,preferenceOpen);
                }else{
                    text(g,L"添加目标后自动规划路线",196,145,238,13,soft);
                }
            }else if(selected){
                button({24,138,62,34},L"返回",detail);
                bool pinned=pins.counts.contains(selected);
                text(g,book.name(selected),94,143,pinned?154:220,16,white,true);
                if(pinned){
                    int bcnt=pins.monsterSkills.contains(selected)?int(pins.monsterSkills.at(selected).size()):0;
                    button({252,138,66,34},bcnt?L"配招"+std::to_wstring(bcnt):L"配招",startBindSkill,bcnt>0,selected);
                }
                button({324,138,114,34},pinned?L"移出愿望单":L"加入愿望单",pinned?remove:inc,pinned,selected);
            }else{
                if(!search)text(g,query.empty()?L"名字、技能":query,162,147,87,14,soft);
                filterButton(activeDexFilters());
            }
            Species rowFocus=0;
            if(tab==dex && !selected && page*perPage<int(ids.size())){
                int end=std::min(int(ids.size()),page*perPage+perPage);
                for(int j=page*perPage;j<end;++j)if(ids[j]==previewId){rowFocus=previewId;break;}
                if(!rowFocus)rowFocus=ids[page*perPage];
            }
            if(ids.empty()){
                auto hint=tab==routes?(pins.totalGoals()?L"当前目标暂无路线步骤":L"还没有配种目标"):
                    selected?L"没有已收录的配方，请看右侧获取地点":L"没有符合条件的怪物";
                text(g,hint,42,258,395,18,tab==routes && !pins.totalGoals()?white:soft,tab==routes && !pins.totalGoals());
                if(tab==routes){
                    if(!pins.totalGoals()){
                        text(g,L"先去图鉴挑选想培养的怪物或技能，这里会自动算出缺口与配种顺序。",42,292,390,13,soft);
                        button({42,340,120,36},L"去选怪物",browseMonsters,true);
                        button({174,340,120,36},L"去选技能",browseSkills);
                    }else if(routeFocusOnly)button({42,306,136,36},L"显示全部步骤",toggleRouteFocus);
                }
            }
            const Species activeMon=tab==routes?activeRouteMonster():0;
            const auto wantedSkillsNow=tab==routes?pins.allWantedSkills():std::vector<std::wstring>{};
            const bool activeIsSkill=tab==routes && routeSkillIdx>=0 && routeSkillIdx<int(wantedSkillsNow.size());
            for(int i=0;i<perPage && page*perPage+i<int(ids.size());++i){
                int index=page*perPage+i,y=196+66*i;
                auto id=ids[index];
                if(tab==routes){
                    size_t ridx=routeRowMap[index];
                    auto& line=book.lines[ridx];
                    bool link=book.links.contains(ridx);
                    bool isSkillGoal=book.skillGoalLines.contains(ridx);
                    bool isGoal=line.starts_with(L"目标") || line.starts_with(L"优先") || isSkillGoal;
                    bool isActiveGoal=isSkillGoal?(activeIsSkill && wantedSkillsNow[routeSkillIdx]==book.skillGoalLines.at(ridx)):
                        (isGoal && !activeIsSkill && link && book.links.at(ridx)==activeMon);
                    if(isGoal)pill(g,{23,y-6,420,56},isSkillGoal?0xff183238:0xff1b2b40,isActiveGoal?gold:(isSkillGoal?0xff3c7a78:0xff3b5878));
                    auto color=isGoal || line.starts_with(L"可直接配种") || line.starts_with(L"已选个体") || line.starts_with(L"亲代继承") || line.starts_with(L"共同继承") || line.starts_with(L"目标已掌握") || line.starts_with(L"已达标")?mint:
                        line.starts_with(L"去驯服") || line.starts_with(L"还") || line.starts_with(L"请查看牧场") || line.starts_with(L"去抓来源怪") || line.starts_with(L"另找来源怪") || line.starts_with(L"未确认") || line.starts_with(L"可能持有")?gold:white;
                    auto arrow=line.find(L" → ");
                    if(arrow!=std::wstring::npos){
                        auto step=line.find(L".  ");
                        auto start=step==std::wstring::npos?size_t(0):step+3;
                        text(g,line.substr(0,start)+line.substr(arrow+3),26,y,412,15,color,true);
                        auto ingredients=line.substr(start,arrow-start);
                        if(book.tips.contains(ridx))ingredients+=L"  ·  "+book.tips.at(ridx);
                        text(g,ingredients,26,y+24,412,ingredients.size()>28?12:14,book.tips.contains(ridx)?mint:soft);
                    }else{
                        bool hasBtn=link || isSkillGoal;
                        int textW=hasBtn?321:412;
                        text(g,line,26,y+3,textW,14,color,true);
                        if(book.tips.contains(ridx))text(g,book.tips.at(ridx),26,y+25,textW,13,book.tips.at(ridx).find(L"可继承")!=std::wstring::npos || book.tips.at(ridx).find(L"配招")!=std::wstring::npos?mint:soft);
                    }
                    if(isSkillGoal){
                        auto it=std::find(wantedSkillsNow.begin(),wantedSkillsNow.end(),book.skillGoalLines.at(ridx));
                        int si=it!=wantedSkillsNow.end()?int(it-wantedSkillsNow.begin()):0;
                        button({354,y+4,84,34},L"技能树",selectRouteSkill,activeIsSkill && routeSkillIdx==si && !preferenceOpen && !trainingOpen && treeView,Species(si));
                    }else if(link){
                        if(isGoal)button({354,y+4,84,34},L"配方预览",selectRouteTarget,isActiveGoal && treeView && !routeRecipeOpen && !preferenceOpen && !trainingOpen,book.links.at(ridx));
                        else button({354,y+4,84,34},L"看地点",findPlace,false,book.links.at(ridx));
                    }
                }else if(selected){
                    auto& rec=book.entries.at(id).recipes[index];
                    const bool fixed=book.chosen.contains(id) && book.chosen.at(id)==size_t(index);
                    auto label=book.describe(rec);
                    auto status=book.availability(rec,frozen.get());
                    if(!rec.condition.empty())status+=L"   ·   "+rec.condition;
                    if(label.size()>21){
                        text(g,label,26,y,409,label.size()>28?12:14,white,true);
                        text(g,status,26,y+23,310,13,soft);
                    }else{
                        text(g,label,26,y,319,14,white,true);
                        text(g,status,26,y+23,319,13,status.starts_with(L"材料已齐")?mint:gold);
                    }
                    button({354,y+(label.size()>21?21:4),84,label.size()>21?28:34},fixed?L"已采用":L"采用",chooseRecipe,fixed,Species(index));
                }else{
                    auto& e=book.entries.at(id);
                    auto st=frozen?frozen->lookup(id):Stock{};
                    auto state=st.owned?L"持有 "+std::to_wstring(*st.owned):L"库存未知";
                    if(st.record==Record::unseen || st.record==Record::seen)state=L"未收集";
                    if(book.reserve(id))state+=L" · 保留 "+std::to_wstring(book.reserve(id));
                    if(rowFocus==id){
                        pill(g,{23,y-8,420,60},0xff223248,locked || cursor==int(hits.size())?gold:0xff56708c);
                        Pen ring{Color(gold),1.4f};g.DrawEllipse(&ring,31,y-4,52,52);
                    }
                    art.icon(g,id,34,y-1,46);
                    if(!filterOpen && !sortOpen)hits.push_back({{24,y-8,247,60},focusMonster,Species(index)});
                    if(locked && previewId==id)spark(g,78,y+38,8,gold);
                    text(g,wide(e.label),91,y-6,183,15,white,true);
                    auto innate=art.innateSkill.find(id);
                    spark(g,97,y+23,4,mint);
                    text(g,innate==art.innateSkill.end()?L"技能未知":innate->second,107,y+14,163,13,mint,true);
                    auto summary=wide(e.rank)+L"   "+Book::family(e.family)+L"   ·   "+state;
                    if(sortMode>0 && sortMode<dexRanch && art.profiles.contains(id))
                        summary=std::wstring(dexOrders[sortMode])+L" "+std::to_wstring(art.profiles.at(id).cap[sortMode-1])+L"   ·   "+state;
                    text(g,summary,91,y+33,181,12,soft);
                    button({274,y+4,74,34},e.recipes.empty()?L"来源":L"配方 "+std::to_wstring(e.recipes.size()),detail,false,id);
                    bool pinned=pins.counts.contains(id);
                    button({354,y+4,84,34},pinned?L"移出愿望单":L"加入愿望单",pinned?remove:inc,pinned,id);
                }
            }
        }else if(tab==settings){
            button({24,137,204,38},L"显示设置",displayPage,!gameAdjustments);
            button({234,137,204,38},L"游戏调整",gamePage,gameAdjustments);
            if(gameAdjustments){
                auto slider=[&](const AdjustmentScale& scale,int action,int value){
                    const int index=int(hits.size());
                    hits.push_back({scale.bounds(),action,0});
                    scale.draw(g,value,hover==index || draggingSlider==action,cursor==index);
                };
                const int pct=curveValue(),mins=cooldownValue();
                taskLine(g,25,196,411,L"地面曲率",std::to_wstring(pct)+L"%",18,white,gold,true);
                slider(curveScale,curveSlider,pct);
                button({26,294,106,34},L"完全平坦",setCurvePct,pct==0,0);
                button({330,294,106,34},L"恢复默认",setCurvePct,pct==curveScale.limit,curveScale.limit);
                rule(g,26,352,410);
                taskLine(g,25,377,411,L"金属变身戒指冷却",std::to_wstring(mins)+L" 分钟",18,white,gold,true);
                slider(ringScale,ringSlider,mins);
                button({26,475,106,34},L"无冷却",setRingMinutes,mins==0,0);
                button({330,475,106,34},L"恢复默认",setRingMinutes,mins==ringScale.limit,ringScale.limit);
                text(g,L"曲率实时预览，戒指冷却在松开滑块后生效。",25,528,418,13,soft);
            }else if(editLabels){
                text(g,L"分类显示",26,187,180,17,white,true);
                text(g,L"独立设置大小与透明度",214,190,220,13,soft);
                for(int i=0;i<tagCount;++i){
                    int x=26+(i%2)*209,y=223+(i/2)*39;
                    button({x,y,198,34},tagNames[i],editTag,currentTag==Tag(i),Species(i));
                }
                button({235,457,198,34},L"恢复本类默认",restoreTag);
                button({26,511,407,37},L"←   返回显示设置    Esc",editTags);
            }else{
                auto segment=[&](int y,const wchar_t* title,int base,int choice,std::vector<std::wstring> labels){
                    text(g,title,25,y+7,102,14,white,true);
                    int step=311/int(labels.size());
                    for(int i=0;i<int(labels.size());++i)button({133+i*step,y,step-7,36},labels[i],base+i,i==choice);
                };
                segment(191,L"原野模式",mode,opts.mode,{Options::modes[0],Options::modes[1],Options::modes[2]});
                segment(234,L"",mode+3,opts.mode-3,{Options::modes[3],Options::modes[4],Options::modes[5]});
                text(g,L"文字上限",25,287,102,14,white,true);
                for(int i=0;i<4;++i)button({133+77*i,280,70,34},std::to_wstring(Options::limits[i])+L" 条",limitTags,opts.cap==i,Species(i));
                button({26,326,130,35},opts.merge?L"同种合并  开":L"同种合并  关",mergeTags,opts.merge);
                button({166,326,130,35},opts.rank?L"显示阶级  开":L"显示阶级  关",rankTags,opts.rank);
                button({306,326,130,35},L"分类设置  ›",editTags);
                segment(370,L"清单位置",side,opts.side,{L"左侧",L"右侧"});
                text(g,L"原野提示",25,422,100,14,white,true);
                button({133,415,95,36},opts.enabled?L"已开启":L"已关闭",display,opts.enabled);
                text(g,L"愿望清单",246,422,90,14,white,true);
                button({335,415,103,36},opts.list?L"已开启":L"已关闭",list,opts.list);
                text(g,L"按住看详情",25,467,103,14,white,true);
                for(int i=0;i<4;++i)button({133+77*i,461,70,34},Options::keyNames[i],peekKey,opts.key==i,Species(i));
                button({26,516,130,34},L"恢复显示默认",reset);
                text(g,L"可拖动窗口右下角缩放面板",169,522,269,14,soft);
            }
        }else{
            if(tab==goals){
                button({24,138,88,34},L"目标 "+std::to_wstring(pins.totalGoals()),goals,true);
                button({116,138,68,34},L"路线",routes,false);
                button({258,138,88,34},L"怪物 "+std::to_wstring(pins.counts.size()),goalsSubTab,goalsMode==0,0);
                button({350,138,88,34},L"技能 "+std::to_wstring(pins.skills.size()),goalsSubTab,goalsMode==1,1);
            }else{
                if(inRanch()){
                    if(!search)text(g,ranchQuery.empty()?L"搜索牧场名字、技能、地点":ranchQuery,60,146,196,14,soft);
                    button({272,139,80,38},L"持有",showRanch,ranchView!=showReserves);
                    button({358,139,80,38},L"保留",showReserves,ranchView==showReserves);
                }else{
                    button({24,139,206,38},std::wstring(L"原野 · ")+(medalFocus?L"只看徽章":Options::modes[opts.mode])+L"  ▾",quickMode,quickOpen);
                    button({238,139,98,38},L"附近怪物",showField,true);
                    button({342,139,96,38},L"小徽章",medals,false);
                }
            }
            if(ids.empty() && inRanch()){
                bool filtered=!ranchQuery.empty(),held=ranchView==showReserves;
                text(g,filtered?L"没有匹配的怪物":held?L"还没有保留的怪物":L"暂无持有记录",60,259,370,19,white,true);
                text(g,filtered?L"换个名字、技能或地点再试。":held?L"在持有列表点「＋」设置要留下的数量。":L"连接助手并进入原野后会自动同步。",60,303,370,15,soft);
                if(filtered)button({60,350,148,38},L"清空搜索",clearSearch,true);
                else if(held)button({60,350,148,38},L"查看持有",showRanch,true);
                else button({60,350,148,38},L"去选怪物",browseMonsters,true);
            }else if(ids.empty()){
                text(g,tab==nearby?(offline?L"暂无持有记录":L"附近没有可显示的怪物"):(goalsMode==1?L"还没选好想学的技能":L"还没选好想要的怪物"),60,259,370,19,white,true);
                text(g,tab==nearby?(offline?L"连接助手并进入原野后会自动同步。":L"返回原野靠近怪物后，再打开面板。"):L"选好目标后，点「加入愿望单」。",60,303,370,15,soft);
                if(tab==goals || offline){
                    const bool pickSkill=tab==goals && goalsMode==1;
                    button({60,350,148,38},pickSkill?L"去选技能":L"去选怪物",pickSkill?browseSkills:browseMonsters,true);
                }
            }
            if(tab==goals && goalsMode==1){
                for(int i=0;i<perPage && page*perPage+i<int(pins.skills.size());++i){
                    int sidx=page*perPage+i,y=196+66*i;
                    const auto& tn=pins.skills[sidx];
                    bool hasInfo=art.talentInfo.contains(tn);
                    bool focused=previewSkill>=0 && previewSkill<int(art.talentOrder.size()) && art.talentOrder[previewSkill]==tn;
                    if(focused)pill(g,{23,y-8,420,60},0xff223248,skillLocked || cursor==int(hits.size())?gold:0xff56708c);
                    auto talent=std::find(art.talentOrder.begin(),art.talentOrder.end(),tn);
                    if(talent!=art.talentOrder.end())
                        hits.push_back({{24,y-8,262,60},focusTalent,Species(talent-art.talentOrder.begin())});
                    text(g,tn,32,y,252,16,gold,true);
                    std::wstring sub=hasInfo && !art.talentInfo.at(tn).evo.empty()?art.talentInfo.at(tn).evo:(hasInfo?art.talentInfo.at(tn).summary:L"技能目标");
                    text(g,sub,32,y+25,252,13,soft);
                    button({292,y+5,74,33},L"查路线",viewSkillRoute,false,Species(sidx));
                    button({372,y+5,64,33},L"移除",removeSkillGoal,false,Species(sidx));
                }
            }else{
                Species listFocus=0;
                if(page*perPage<int(ids.size())){
                    int end=std::min(int(ids.size()),page*perPage+perPage);
                    for(int j=page*perPage;j<end;++j)if(ids[j]==previewId){listFocus=previewId;break;}
                    if(!listFocus)listFocus=ids[page*perPage];
                }
                for(int i=0;i<perPage && page*perPage+i<int(ids.size());++i){
                    auto id=ids[page*perPage+i];int y=196+66*i;
                    auto stock=frozen?frozen->lookup(id):Stock{};
                    auto name=book.entries.contains(id)?book.name(id):names.contains(id)?wide(names.at(id)):pins.labels.contains(id)?wide(pins.labels.at(id)):L"#"+std::to_wstring(id);
                    int n=pins.counts.contains(id)?pins.counts.at(id):0;
                    bool portrait=book.entries.contains(id);
                    if(portrait){
                        if(listFocus==id)pill(g,{23,y-8,420,60},0xff223248,locked || cursor==int(hits.size())?gold:0xff56708c);
                        art.icon(g,id,32,y,43);
                        hits.push_back({{24,y-8,tab==goals?156:inRanch()?191:n?216:308,60},focusMonster,Species(page*perPage+i)});
                    }
                    int left=portrait?82:26;
                    if(tab==goals){
                        int bcnt=pins.monsterSkills.contains(id)?int(pins.monsterSkills.at(id).size()):0;
                        int room=180-left;
                        text(g,name,left,y-1,room,name.size()*15>size_t(room)?13:15,white,true);
                        button({184,y-3,46,26},book.priority==id?L"优先✓":L"优先",prioritize,book.priority==id,id);
                        if(portrait)button({234,y-3,58,26},bcnt?L"配招"+std::to_wstring(bcnt):L"配招",startBindSkill,bcnt>0,id);
                        else text(g,L"待识别",239,y,54,12,soft);
                        button({296,y-3,26,26},L"−",dec,false,id);
                        text(g,std::to_wstring(n),323,y,25,14,white,true);
                        button({349,y-3,26,26},L"＋",inc,false,id);
                        button({380,y-3,56,26},L"移除",remove,false,id);
                        auto desc=stock.owned?L"持有 "+std::to_wstring(*stock.owned):L"库存未知";
                        if(bcnt){
                            desc+=L"  ·  配招：";
                            const auto& bl=pins.monsterSkills.at(id);
                            for(size_t k=0;k<bl.size();++k)desc+=(k?L" / ":L"")+bl[k];
                        }else if(stock.record==Record::unseen || stock.record==Record::seen)desc+=L"   ·   未收集";
                        text(g,desc,left,y+27,348-left,12,bcnt?mint:gold);
                        if(portrait)button({352,y+25,84,26},L"合成树",trailOpen,false,id);
                    }else if(inRanch()){
                        int count=book.reserve(id);
                        int speciesKeep=book.reserves.contains(id)?book.reserves.at(id):0;
                        text(g,name,left,y,132,name.size()>8?13:16,white,true);
                        const int freeUnits=ranchAvailable.contains(id)?std::max(0,ranchAvailable.at(id)):0;
                        auto desc=stock.owned?L"持有 "+std::to_wstring(*stock.owned)+L"  ·  可用 "+std::to_wstring(freeUnits):L"库存未知";
                        text(g,desc,left,y+27,137,13,!freeUnits || count?gold:soft);
                        auto adjust=[&](int x,bool enabled,const wchar_t* title,int action){
                            if(enabled && !reserveLoadError && !book.waitingForSave)button({x,y+5,31,33},title,action,false,id);
                            else text(g,title,x+8,y+11,23,15,0xff677482);
                        };
                        adjust(218,speciesKeep>0,L"−",reserveLess);
                        text(g,L"保留 "+std::to_wstring(count),254,y+11,62,13,count?gold:soft,true);
                        adjust(315,count<std::min(999,stock.owned.value_or(0)),L"＋",reserveMore);
                        if(freeUnits)button({353,y-4,84,26},L"用它升阶",trailUpgrades,false,id);
                        else{
                            bool guarded=std::any_of(book.units.begin(),book.units.end(),[&](const auto& u){
                                return u.species==id && !u.reserved && u.protectedParent();
                            });
                            text(g,!stock.owned?L"库存待核":!*stock.owned?L"未持有":guarded?L"队伍保护":count?L"已保留":L"规划占用",362,y,74,13,gold);
                        }
                        button({353,y+25,84,26},n?L"移出愿望单":L"加入愿望单",n?remove:inc,n>0,id);
                    }else{
                        int room=(n?242:335)-left;
                        text(g,name,left,y,room,name.size()*16>size_t(room)?13:16,white,true);
                        auto desc=stock.owned?L"持有 "+std::to_wstring(*stock.owned):L"库存未知";
                        if(stock.record==Record::unseen || stock.record==Record::seen)desc+=L"   ·   未收集";
                        if(n && desc.find(L"未收集")==std::wstring::npos)desc+=L"   ·   目标 "+std::to_wstring(n);
                        text(g,desc,left,y+27,n?242-left:335-left,13,n?gold:soft);
                        if(!n)button({338,y+5,99,33},L"＋ 添加",inc,false,id);
                        else{
                            button({245,y+5,34,33},L"−",dec,false,id);
                            text(g,std::to_wstring(n),288,y+11,41,15,white,true);
                            button({327,y+5,34,33},L"＋",inc,false,id);
                            button({370,y+5,67,33},L"移除",remove,false,id);
                        }
                    }
                }
            }
        }
        if(tab!=medals && !inAdvisor()){
            Species showId=selected;
            if(!showId && !locked && active>=firstContent && active<int(hits.size()) && hits[active].rect.x<440 && book.entries.contains(hits[active].id))showId=hits[active].id;
            if(!showId && previewId && std::find(ids.begin(),ids.end(),previewId)!=ids.end())showId=previewId;
            if(!showId && int(ids.size())>page*perPage)showId=ids[page*perPage];
            if(!showId && tab==routes && !book.links.empty()){
                auto link=book.links.lower_bound(size_t(page*perPage));
                showId=(link==book.links.end()?book.links.begin():link)->second;
            }
            const bool routeHasGoal=tab==routes && (!pins.counts.empty() || !pins.allWantedSkills().empty());
            auto drawRouteTabs=[&]{
                if(!routeHasGoal)return;
                auto skTargets=pins.allWantedSkills();
                const bool skMode=routeSkillIdx>=0 && routeSkillIdx<int(skTargets.size());
                int doneCnt=int(std::count_if(book.training.begin(),book.training.end(),[](const auto& r){return r.complete();}));
                int totalCnt=int(book.training.size());
                bool onTree=!preferenceOpen && !trainingOpen && !routeRecipeOpen && treeView;
                bool onSecond=!preferenceOpen && !trainingOpen && (skMode?!treeView:routeRecipeOpen);
                button({478,92,76,28},skMode?L"技能树":L"配方预览",routeTabTree,onTree);
                button({558,92,80,28},skMode?L"技能详情":L"换配方",routeTabRecipe,onSecond);
                button({642,92,86,28},L"方案对比",prefer,preferenceOpen);
                std::wstring progLabel=totalCnt?L"进度 "+std::to_wstring(doneCnt)+L"/"+std::to_wstring(totalCnt):L"培养进度";
                button({732,92,86,28},progLabel,showTraining,trainingOpen);
            };
            auto drawMonsterTabs=[&](int tabY=210){
                button({460,tabY,58,43},L"能力",attributes,infoMode==attributes);
                button({518,tabY,78,43},L"技能详情",monsterSkills,infoMode==monsterSkills);
                button({596,tabY,79,43},L"获取地点",habitats,infoMode==habitats);
                button({675,tabY,79,43},L"配方预览",monsterRoute,infoMode==monsterRoute);
                button({754,tabY,79,43},L"配种用途",uses,infoMode==uses);
            };
            if(profileOpen)profilePanel();
            else if(quickOpen){
                Profiles::backdrop(g,0xff265359);
                text(g,L"原野显示",480,98,314,20,white,true);
                text(g,L"切换后关闭菜单即可生效",480,140,324,14,soft);
                for(int i=0;i<6;++i)
                    button({480,182+i*54,328,42},Options::modes[i],mode+i,!medalFocus && opts.mode==i);
                button({480,508,328,34},L"详细设置",settings);
            }
            else if(preferenceOpen){
                Profiles::backdrop(g,0xff274863);
                const bool compare=!pins.counts.empty() || !pins.allWantedSkills().empty();
                if(routeHasGoal){
                    drawRouteTabs();
                    text(g,L"全部目标  ·  保留已采用配方  ·  点选立即应用",480,136,336,13,soft);
                }else{
                    text(g,compare?L"方案对比":L"配种策略",480,98,320,21,white,true);
                    text(g,compare?L"全部目标  ·  保留已采用配方  ·  点选立即应用":L"选好目标后，这里会对比各策略的材料缺口。",480,139,334,13,soft);
                }
                const wchar_t* notes[]={L"兼顾配种步数与抓怪数量",L"尽量减少中间配种步数",
                    L"尽量用牧场现有库存",L"野外能抓的怪优先直接抓"};
                const wchar_t* shortNotes[]={L"均衡省步数",L"少走中间配种",L"优先用库存",L"能抓就不配"};
                for(int i=0;i<4;++i){
                    int y=194+i*68;
                    bool selectedMode=book.preference==i;
                    button({480,y,104,38},prefs[i],setPreference+i,selectedMode);
                    if(compare){
                        const auto& estimate=estimates[i];
                        text(g,estimate.summary(),594,y-2,228,13,selectedMode?mint:white,true);
                        std::wstring detail=shortNotes[i];
                        if(estimate.check)detail+=L" · 未确认 "+std::to_wstring(estimate.check);
                        else if(!estimate.example.empty())detail+=L" · "+estimate.example;
                        text(g,detail,594,y+20,228,12,soft);
                    }else text(g,notes[i],594,y+8,228,14,selectedMode?mint:soft);
                    if(i<3)rule(g,480,y+53,334);
                }
                if(compare){
                    auto note=book.plan.limited?L"仅比较前 80 只。技能缺口按全部目标估算。":
                        pins.counts.empty()?L"只有技能目标，配种策略不会改变技能合成条件。":
                        L"缺怪含同系材料。未同步库存的怪物暂按缺少计算。";
                    text(g,note,480,465,336,12,gold);
                }
                text(g,L"↑ ↓ 选择    ·    Enter 确认    ·    Esc 返回",480,512,336,13,skyBlue);
            }else if(trainingOpen && tab==routes){
                Profiles::backdrop(g,0xff274863);
                drawRouteTabs();
                const auto& rows=book.training;
                int done=int(std::count_if(rows.begin(),rows.end(),[](const auto& r){return r.complete();}));
                auto note=book.waitingForSave?L"正在识别存档，暂停确认进度":book.liveRanch?L"牧场同步中  ·  已达标 "+std::to_wstring(done)+L"/" +std::to_wstring(rows.size()):
                    book.hasProfile()?L"档案记录  ·  已达标 "+std::to_wstring(done)+L"/"+std::to_wstring(rows.size())+L"  ·  按同一个体配招确认":L"仅有数量记录  ·  选定档案后可核对技能";
                text(g,note,480,136,336,13,soft);
                const int pages=std::max(1,(int(rows.size())+3)/4);
                trainingPage=std::clamp(trainingPage,0,pages-1);
                for(int k=0;k<4 && trainingPage*4+k<int(rows.size());++k){
                    int index=trainingPage*4+k;
                    const auto& row=rows[index];
                    int y=181+81*k;
                    auto color=row.complete()?mint:row.unknown?soft:gold;
                    text(g,row.title,480,y,156,15,white,true);
                    auto ratio=row.unknown?L"未同步":std::to_wstring(row.done)+L" / "+std::to_wstring(row.total);
                    text(g,ratio,636,y+1,94,14,color,true);
                    text(g,row.detail,480,y+25,328,13,soft);
                    pill(g,{480,y+53,332,5},0xff30445b,0xff30445b);
                    if(row.done>0)pill(g,{480,y+53,std::max(5,332*row.done/row.total),5},color,color);
                    button({728,y-5,86,28},row.skill.empty()?L"看路线":L"看技能",openTrainingRow,false,Species(index));
                }
                if(pages>1){
                    if(trainingPage>0)button({480,510,86,30},L"上一页",trainingPrev);
                    text(g,std::to_wstring(trainingPage+1)+L" / "+std::to_wstring(pages),623,515,90,13,soft);
                    if(trainingPage+1<pages)button({728,510,86,30},L"下一页",trainingNext);
                }else text(g,L"按当前库存实时估算，材料齐备后仍需在游戏内完成配种。",480,517,336,12,skyBlue);
            }else if(routeRecipeOpen && routeHasGoal && !isRouteSkillActive() && activeRouteMonster()){
                Profiles::backdrop(g,0xff274863);
                drawRouteTabs();
                Species rt=activeRouteMonster();
                const auto& entry=book.entries.at(rt);
                text(g,book.name(rt)+L"  ·  选择配方",480,133,246,15,white,true);
                button({738,128,80,28},L"看图鉴",jump,false,rt);
                if(entry.recipes.empty()){
                    text(g,L"这只怪物没有已收录的配种配方",480,218,334,15,white,true);
                    text(g,L"请点右上角「看图鉴」查看野外获取地点或特殊途径。",480,250,334,13,soft);
                }else{
                    const int rPer=4;
                    const int rPages=std::max(1,(int(entry.recipes.size())+rPer-1)/rPer);
                    routeRecipePage=std::clamp(routeRecipePage,0,rPages-1);
                    for(int k=0;k<rPer && routeRecipePage*rPer+k<int(entry.recipes.size());++k){
                        int ridx=routeRecipePage*rPer+k;
                        const auto& rec=entry.recipes[ridx];
                        const bool fixed=book.chosen.contains(rt) && book.chosen.at(rt)==size_t(ridx);
                        int y=172+k*82;
                        pill(g,{478,y,340,70},fixed?0xff1d3548:0xff162233,fixed?gold:0xff30445b);
                        auto label=book.describe(rec);
                        auto status=book.availability(rec,frozen.get());
                        if(!rec.condition.empty())status+=L"  ·  "+rec.condition;
                        text(g,label,490,y+10,232,label.size()>18?12:14,white,true);
                        text(g,status,490,y+38,232,12,status.starts_with(L"材料已齐")?mint:status==L"未同步库存"?soft:gold);
                        button({726,y+18,82,34},fixed?L"已采用":L"采用",chooseRouteRecipe,fixed,Species(ridx));
                    }
                    if(rPages>1){
                        if(routeRecipePage>0)button({480,508,86,30},L"上一页",routeRecipePrev);
                        text(g,std::to_wstring(routeRecipePage+1)+L" / "+std::to_wstring(rPages),623,513,90,13,soft);
                        if(routeRecipePage+1<rPages)button({728,508,86,30},L"下一页",routeRecipeNext);
                    }else text(g,L"未指定时按当前策略自动挑选最优配方。",480,516,336,12,skyBlue);
                }
            }else if(!replacement.empty()){
                Profiles::backdrop(g,0xff265359);
                text(g,L"替换一项技能",480,100,318,21,white,true);
                text(g,book.name(bindMonster)+L" 已选满 3 项",480,143,331,15,soft);
                text(g,L"新技能  ·  "+replacement,480,186,331,17,mint,true);
                text(g,L"选择要换下的技能，另外两项保留。",480,227,331,14,soft);
                const auto& listSkills=pins.monsterSkills.at(bindMonster);
                for(int i=0;i<3;++i)
                    button({480,266+i*56,330,42},L"换下  "+listSkills[i],replaceSlot,false,Species(i));
                button({480,457,122,36},L"取消  Esc",cancelReplace);
                text(g,L"替换只修改手记中的配招计划。",480,515,330,13,soft);
            }else if(sortOpen)orderPanel();
            else if(tab==skills && filterOpen)sourcePanel();
            else if(tab==skills || (tab==goals && goalsMode==1)){
                Profiles::backdrop(g,0xff265359);
                const auto* activeUnit=bindUnit?book.findUnit(bindUnit):nullptr;
                if(activeUnit && book.entries.contains(activeUnit->species)){
                    int bcnt=int(activeUnit->skills.size());
                    pill(g,{474,88,346,48},0xff1b3340,mint);
                    text(g,L"为 "+book.name(activeUnit->species)+L" #"+std::to_wstring(activeUnit->uid)+L" 确认技能 ("+std::to_wstring(bcnt)+L"/3)",484,92,258,13,mint,true);
                    std::wstring chosenStr=L"已确认：";
                    if(bcnt){
                        for(size_t k=0;k<activeUnit->skills.size();++k)chosenStr+=(k?L" / ":L"")+activeUnit->skills[k].name;
                    }else chosenStr=L"选好技能后，点右侧「确认掌握」";
                    text(g,chosenStr,484,113,258,11,bcnt?gold:soft);
                    button({748,96,66,30},L"完成",unitFinishSkill,true);
                }else if(bindMonster && book.entries.contains(bindMonster)){
                    int bcnt=pins.monsterSkills.contains(bindMonster)?int(pins.monsterSkills.at(bindMonster).size()):0;
                    pill(g,{474,88,346,48},0xff1b3340,mint);
                    text(g,L"为 "+book.name(bindMonster)+L" 配招 ("+std::to_wstring(bcnt)+L"/3)",484,92,258,13,mint,true);
                    std::wstring chosenStr=L"已选：";
                    if(bcnt){
                        const auto& bl=pins.monsterSkills.at(bindMonster);
                        for(size_t k=0;k<bl.size();++k)chosenStr+=(k?L" / ":L"")+bl[k];
                    }else chosenStr=L"选好技能后，点右侧「选用技能」";
                    text(g,chosenStr,484,113,258,11,bcnt?gold:soft);
                    button({748,96,66,30},L"完成",finishBindSkill,true);
                }
                if(previewSkill>=0 && previewSkill<int(art.talentOrder.size())){
                    const auto& tn=art.talentOrder[previewSkill];
                    const auto& ti=art.talentInfo.at(tn);
                    int yoff=(bindMonster || activeUnit)?50:0;
                    const auto& node=art.skillCtx.talents.at(tn);
                    bool chance=node.kind==SkillNode::random;
                    text(g,node.sourceLabel()+(ti.owners.empty()?L"":L"   ·   "+std::to_wstring(ti.owners.size())+L" 种怪物"),480,98+yoff,225,13,ti.owners.empty()?gold:mint,true);
                    if(tab==skills){
                        if(activeUnit){
                            bool confirmed=activeUnit->hasSkill(tn);
                            bool full=!confirmed && activeUnit->skills.size()>=3;
                            if(full)text(g,L"已满 3 项",724,102+yoff,88,13,gold,true);
                            else button({712,94+yoff,104,32},confirmed?L"取消确认":L"确认掌握",toggleSkillGoal,confirmed);
                        }else{
                            bool pinned=bindMonster?pins.hasMonsterSkill(bindMonster,tn):pins.hasSkill(tn);
                            bool full=bindMonster && !pinned && pins.monsterSkills.contains(bindMonster) && pins.monsterSkills.at(bindMonster).size()>=3;
                            if(full)button({712,94+yoff,104,32},L"替换一项",toggleSkillGoal);
                            else{
                                std::wstring btnText=bindMonster?(pinned?L"取消选用":L"选用技能"):(pinned?L"移出愿望单":L"加入愿望单");
                                button({712,94+yoff,104,32},btnText,toggleSkillGoal,pinned);
                            }
                        }
                    }
                    text(g,tn,480,122+yoff,225,tn.size()>10?17:21,white,true);
                    text(g,L"可习得的特技与效果",480,159+yoff,220,14,skyBlue,true);
                    art.drawSkillSteps(g,ti,183+yoff,tab==skills?skillMatches[previewSkill].mask:0);
                    if(!art.drawStepTooltip(g,ti,{470,278+yoff,354,132-yoff})){
                        rule(g,480,281+yoff,334);
                        text(g,L"获得方法与进化路线",480,288+yoff,220,14,gold,true);
                        Font f(L"Microsoft YaHei",13.f,ti.evo.empty()?FontStyleRegular:FontStyleBold,UnitPixel);
                        SolidBrush brush{Color(ti.evo.empty()?soft:gold)};
                        StringFormat fmt;fmt.SetTrimming(StringTrimmingEllipsisCharacter);
                        std::wstring evo=ti.evo.empty()?L"用下方的怪物作亲代，配种时可让子代继承这项技能。":ti.evo;
                        g.DrawString(evo.c_str(),-1,&f,RectF(480.f,REAL(310+yoff),334.f,REAL(104-yoff)),&fmt,&brush);
                    }
                    rule(g,480,414,334);
                    if(ti.owners.empty()){
                        auto conf=book.confirmSkill(tn,frozen?frozen.get():nullptr);
                        if(conf.usableCount>0 && book.entries.contains(conf.bestSpecies)){
                            std::wstring cnote=L"★ 已确认掌握 · "+book.activeLabel()+L" · "+book.name(conf.bestSpecies)+L" #"+std::to_wstring(conf.bestUid);
                            if(conf.bestSp>=0)cnote+=L" (SP "+std::to_wstring(conf.bestSp)+L")";
                            text(g,cnote,480,426,334,13,mint,true);
                        }else{
                            text(g,node.inputs.empty()?L"获取提示":L"配种提示",480,426,225,13,mint,true);
                        }
                        text(g,node.kind==SkillNode::reward?L"请在游戏里确认是否已经获得这项奖励。":
                            node.inputs.empty()?L"暂未核实获取途径。":L"加入愿望单后，可在「路线」中查看合成步骤。",480,456,334,13,soft);
                    }else{
                        Snapshot empty{};const auto& snap=frozen?*frozen:empty;
                        auto sorted=book.sortedSkillOwners(ti.owners,snap);
                        auto conf=book.confirmSkill(tn,frozen?frozen.get():nullptr);
                        const bool hasSource=!chance && book.usable(sorted.front(),snap)>0;
                        std::wstring hint;
                        if(conf.usableCount>0 && book.entries.contains(conf.bestSpecies)){
                            hint=L"★ 已确认 · "+book.name(conf.bestSpecies)+L" #"+std::to_wstring(conf.bestUid);
                            if(conf.bestSp>=0)hint+=L" SP "+std::to_wstring(conf.bestSp);
                        }else if(conf.reservedCount>0){
                            hint=L"已确认但保留 · 需另找亲代";
                        }else if(chance)hint=L"随机技能 · 请核对个体技能";
                        else if(!hasSource)hint=L"来源怪物 · 点击查看获取地点";
                        else hint=offline?L"● 上次持有 · 请核对个体技能":L"● 牧场持有 · 请核对个体技能";
                        text(g,hint,480,426,228,13,conf.usableCount>0?mint:conf.reservedCount>0?gold:mint,true);
                        int nshow=std::min(int(sorted.size()),4);
                        for(int i=0;i<nshow;++i){
                            Species oid=sorted[i];
                            bool own=!chance && book.usable(oid,snap)>0;
                            bool protectedOnly=book.reserve(oid) && snap.lookup(oid).owned.value_or(0)>0 && !book.usable(oid,snap);
                            button({480+(i%2)*170,454+(i/2)*38,162,32},(own?L"● ":protectedOnly?L"已保留 · ":L"")+book.name(oid),findPlace,false,oid);
                        }
                        button({712,422,104,26},L"全部 "+std::to_wstring(ti.owners.size())+L" 种 ›",searchSkillOwners);
                    }
                }else{
                    text(g,tab==goals?L"还没有技能目标":L"没有匹配的技能",480,188,325,19,white,true);
                    if(tab==goals)text(g,L"在「技能」页选择技能，再加入愿望单。",480,228,328,14,soft);
                    else{
                        const bool noneSelected=bindMonster && loadoutFilter==1 && !pins.monsterSkills.contains(bindMonster);
                        text(g,noneSelected?L"还没选用技能，清空筛选后即可挑选。":L"换个关键词，或调整左侧的筛选条件。",480,228,328,14,soft);
                        if(skillFilter || skillState() || skillEffect || skillScope)button({480,276,116,34},L"清空筛选",clearFilter);
                        if(!skillQuery.empty())button({610,276,116,34},L"清空搜索",clearSearch);
                    }
                }
            }else if(tab==dex && !selected && filterOpen){
                Profiles::backdrop(g);
                text(g,L"怪物筛选",480,104,220,20,white,true);
                text(g,L"符合条件  "+std::to_wstring(ids.size())+L" / "+std::to_wstring(book.entries.size())+L" 种  ·  点击左侧怪物查看详情",480,138,340,13,gold);
                static const wchar_t* filters[]={L"全部",L"未收集",L"持有",L"缺料",L"未知"};
                static const wchar_t* rankLabels[]={L"全部",L"G",L"F",L"E",L"D",L"C",L"B",L"A",L"S",L"X"};
                static const wchar_t* famLabels[]={L"全部",L"史莱姆",L"龙",L"自然",L"魔兽",L"物质",L"恶魔",L"不死",L"？？？"};
                text(g,L"收集状态",480,180,90,13,soft,true);
                for(int k=0;k<5;++k)button({480+k*67,202,63,28},filters[k],setStatus+k,view==k);
                text(g,L"阶级",480,242,90,13,soft,true);
                for(int k=0;k<10;++k)button({480+(k%5)*67,264+(k/5)*33,63,28},rankLabels[k],setRank+k,rankFilter==k);
                text(g,L"系别",480,338,90,13,soft,true);
                for(int k=0;k<9;++k)button({480+(k%5)*67,360+(k/5)*33,63,28},famLabels[k],setFamily+k,familyFilter==k);
                text(g,L"清空筛选会保留搜索词和排序。",480,463,330,13,soft);
                filterFooter();
            }else if((tab==routes && treeView && (!pins.counts.empty() || !pins.allWantedSkills().empty())) ||
                     (tab==dex && showId && infoMode==monsterRoute) ||
                     (tab==goals && goalsMode==0 && showId && book.entries.contains(showId))){
                Profiles::backdrop(g,0xff274863);
                drawRouteTabs();
                std::vector<Species> targets;
                for(auto& [pid,_]:pins.counts)if(book.entries.contains(pid))targets.push_back(pid);
                auto skillTargets=pins.allWantedSkills();
                if(tab==routes && targets.empty() && !skillTargets.empty() && routeSkillIdx<0)routeSkillIdx=0;
                if(tab==routes && routeSkillIdx>=int(skillTargets.size()))routeSkillIdx=skillTargets.empty()?-1:0;
                Species rootId=0;
                if(routeSkillIdx<0){
                    if(routeTarget && std::find(targets.begin(),targets.end(),routeTarget)!=targets.end())rootId=routeTarget;
                    else if(book.priority && std::find(targets.begin(),targets.end(),book.priority)!=targets.end())rootId=book.priority;
                    else if(!targets.empty())rootId=targets.front();
                }
                if(tab!=routes)rootId=showId;
                bool showSkillTree=tab==routes && routeSkillIdx>=0 && routeSkillIdx<int(skillTargets.size());
                struct PillItem { bool isSkill; Species id; int sidx; std::wstring label; };
                std::vector<PillItem> pills;
                for(auto pid:targets)pills.push_back({false,pid,-1,book.name(pid)});
                for(int k=0;k<int(skillTargets.size());++k)pills.push_back({true,0,k,skillTargets[k]});
                if(tab!=routes){
                    if(tab==dex)drawMonsterTabs(94);
                    if(tab==goals){
                        text(g,L"合成与配招",478,100,170,18,white,true);
                        button({668,96,150,32},L"查看材料与步骤",planMonster,true,rootId);
                    }
                }else if(showSkillTree && !skillDrillStack.empty()){
                    button({478,128,88,28},L"← 返回上级",drillSkillBack);
                    text(g,L"下钻查看："+skillDrillStack.back(),576,133,240,13,gold,true);
                }else if(pills.size()>1){
                    int maxShow=3;
                    int maxOff=std::max(0,int(pills.size())-maxShow);
                    routePillOffset=std::clamp(routePillOffset,0,maxOff);
                    bool needNav=int(pills.size())>maxShow;
                    int x0=needNav?506:480, avail=needNav?284:336;
                    if(needNav){
                        button({476,128,26,28},L"‹",routePillPrev,false);
                        button({794,128,26,28},L"›",routePillNext,false);
                    }
                    int shown=std::min(int(pills.size())-routePillOffset,maxShow);
                    int bw=avail/std::max(1,shown);
                    for(int i=0;i<shown;++i){
                        auto& p=pills[routePillOffset+i];
                        bool on=p.isSkill?(showSkillTree && routeSkillIdx==p.sidx):(!showSkillTree && p.id==rootId);
                        button({x0+i*bw,128,bw-4,28},p.label,p.isSkill?selectRouteSkill:selectRouteTarget,on,p.isSkill?Species(p.sidx):p.id);
                    }
                }else{
                    text(g,L"点「合成树」查看所有亲代，点材料查配方",480,132,340,13,soft);
                }
                auto connect=[&](int x1,int y1,int x2,int y2){
                    Pen lp{Color(0xff4f6a8a),1.4f};
                    int my=(y1+y2)/2;
                    g.DrawLine(&lp,x1,y1,x1,my);
                    g.DrawLine(&lp,x1,my,x2,my);
                    g.DrawLine(&lp,x2,my,x2,y2);
                };
                if(showSkillTree){
                    const auto& rootSkill=skillDrillStack.empty()?skillTargets[routeSkillIdx]:skillDrillStack.back();
                    Snapshot empty{};const auto& snap=frozen?*frozen:empty;
                    auto findTalentIdx=[&](const std::wstring& sname)->int{
                        auto it=std::find(art.talentOrder.begin(),art.talentOrder.end(),sname);
                        return it!=art.talentOrder.end()?int(it-art.talentOrder.begin()):-1;
                    };
                    auto route=book.skillRoutes.find(skillTargets[routeSkillIdx]);
                    auto supplyFor=[&](const std::wstring& key)->const SkillSupply*{
                        if(route==book.skillRoutes.end() || !route->second.sources.contains(key))return nullptr;
                        return &route->second.sources.at(key);
                    };
                    auto drawSkillNode=[&](Box nb,const std::wstring& sname,bool isRoot){
                        Species owner=0;bool owned=false,hasSub=false,chance=false;
                        auto supply=supplyFor(sname);
                        if(art.skillCtx.talents.contains(sname)){
                            const auto& nd=art.skillCtx.talents.at(sname);
                            hasSub=!nd.inputs.empty();
                            owner=book.bestSkillOwner(nd.owners,snap);
                            chance=nd.kind==SkillNode::random;
                            if(supply){
                                owned=!supply->missing && !supply->expanded && !supply->pending() &&
                                      (supply->confirmed() || supply->onTarget);
                                if(!supply->picks.empty())owner=supply->picks.front().species;
                            }
                        }
                        DWORD col=owned?mint:hasSub?skyBlue:gold;
                        bool over=int(hits.size())==hover;
                        if(!isRoot && hasSub){
                            int ti=findTalentIdx(sname);
                            if(ti>=0)hits.push_back({nb,drillSkill,Species(ti)});
                        }else if(owner){
                            hits.push_back({nb,findPlace,owner});
                        }
                        pill(g,nb,over?0xff2e425c:0xff162133,over?white:col);
                        SolidBrush dot{Color(col)};g.FillEllipse(&dot,nb.x+8,nb.y+nb.h/2-3,6,6);
                        text(g,sname,nb.x+18,nb.y+(nb.h-14)/2-1,nb.w-22,nb.w<95?11:13,white,isRoot);
                        if(!isRoot && supply && owned){
                            text(g,supply->onTarget?L"目标已掌握":L"已选个体",nb.x+4,nb.y+nb.h+3,nb.w-4,11,mint);
                        }else if(!isRoot && supply && supply->pending() && !supply->missing){
                            text(g,L"未确认",nb.x+4,nb.y+nb.h+3,nb.w-4,11,gold);
                        }else if(!hasSub && !owner && !isRoot && art.skillCtx.talents.contains(sname)){
                            text(g,art.skillCtx.talents.at(sname).sourceLabel(),nb.x+4,nb.y+nb.h+3,nb.w-4,11,gold);
                        }else if(!hasSub && owner && !isRoot){
                            auto hint=chance?L"（随机）":supply && supply->missing?L"（缺）":L"";
                            text(g,book.name(owner)+hint,nb.x+4,nb.y+nb.h+3,nb.w-4,11,owned?mint:gold);
                        }else if(!isRoot && hasSub){
                            text(g,L"点此展开 ›",nb.x+4,nb.y+nb.h+3,nb.w-4,10,skyBlue);
                        }
                    };
                    Box rbox{546,166,200,36};
                    drawSkillNode(rbox,rootSkill,true);
                    if(art.skillCtx.talents.contains(rootSkill)){
                        const auto& n0=art.skillCtx.talents.at(rootSkill);
                        auto rootSupply=supplyFor(rootSkill);
                        if(!n0.requirement.empty() && (!rootSupply || rootSupply->expanded || rootSupply->missing))
                            text(g,n0.requirement,480,210,334,12,gold);
                        if(rootSupply && !rootSupply->expanded && !rootSupply->missing){
                            std::wstring note=rootSupply->innate?L"新目标自带，获得时保留此技能":rootSupply->onTarget?L"目标已掌握，保留该技能":L"";
                            if(!rootSupply->picks.empty()){
                                const auto& pick=rootSupply->picks.front();
                                note=(pick.uid?L"已选个体  ":L"未确认  ")+book.name(pick.species);
                                if(pick.uid)note+=L" #"+std::to_wstring(pick.uid);
                                if(pick.sp>=0)note+=L"  ·  已投 "+std::to_wstring(pick.sp)+L" SP";
                            }
                            text(g,note,480,248,334,13,rootSupply->pending()?gold:mint);
                        }else if(n0.inputs.empty() && !n0.owners.empty()){
                            auto owner=book.bestSkillOwner(n0.owners,snap);
                            auto hint=n0.kind==SkillNode::random?L"可能持有这项技能的怪物  ":L"另找来源怪  ";
                            text(g,hint+book.name(owner),480,248,334,13,soft);
                        }
                        const auto& inputs=book.chosenInputs(n0);
                        int cnt=rootSupply && !rootSupply->expanded?0:std::min(int(inputs.size()),2);
                        for(int i=0;i<cnt;++i){
                            Box nb{cnt==1?556:(474+i*182),254,164,34};
                            connect(646,202,nb.x+nb.w/2,nb.y);
                            drawSkillNode(nb,inputs[i],false);
                            if(art.skillCtx.talents.contains(inputs[i])){
                                const auto& n1=art.skillCtx.talents.at(inputs[i]);
                                const auto& sub=book.chosenInputs(n1);
                                auto supply=supplyFor(inputs[i]);
                                int c2=supply && !supply->expanded?0:std::min(int(sub.size()),2);
                                for(int j=0;j<c2;++j){
                                    Box sb{c2==1?(nb.x+12):(nb.x+j*84),346,c2==1?140:80,32};
                                    connect(nb.x+nb.w/2,nb.y+nb.h,sb.x+sb.w/2,sb.y);
                                    drawSkillNode(sb,sub[j],false);
                                }
                            }
                        }
                        if(route!=book.skillRoutes.end() && !route->second.nextTraining.empty())
                            text(g,route->second.nextTraining,480,432,334,13,gold,true);
                        else if(n0.optionalPair())
                            text(g,n0.kind==SkillNode::requiredPair?L"必须有全体恢复，另一项可选ＨＰ恢复或异常解除":L"任选两项点满即可。上方优先推荐牧场已有的组合。",480,432,334,12,soft);
                    }
                    if(route!=book.skillRoutes.end()){
                        text(g,L"技能素材    "+route->second.summary(),480,461,334,13,white,true);
                        if(routeTarget && pins.hasMonsterSkill(routeTarget,skillTargets[routeSkillIdx]))
                            button({480,484,334,28},L"返回 "+book.name(routeTarget)+L" 的合成规划",selectRouteTarget,false,routeTarget);
                        else text(g,L"主力和保留个体不作亲代，未确认项请在牧场核对。",480,487,334,12,soft);
                    }
                    SolidBrush dm{Color(mint)},dg{Color(gold)},ds{Color(skyBlue)};
                    g.FillEllipse(&dm,480,523,7,7);text(g,L"已确认",492,518,86,12,soft);
                    g.FillEllipse(&dg,586,523,7,7);text(g,L"未确认/缺",598,518,74,12,soft);
                    g.FillEllipse(&ds,680,523,7,7);text(g,L"需先合成",692,518,64,12,soft);
                }else{
                    const bool drilling=tab==dex && selected==rootId && inheritedStep>=0 && inheritedStep<int(book.plan.actions.size()) &&
                        book.plan.actions[inheritedStep].goal==inheritedGoal && book.plan.actions[inheritedStep].result==rootId;
                    const Species goal=drilling?inheritedGoal:rootId;
                    auto planStep=[&](Species id)->const Plan::Step*{
                        if(drilling && id==rootId)return &book.plan.actions[inheritedStep];
                        for(const auto& step:book.plan.actions)if(step.goal==rootId && step.result==id)return &step;
                        return nullptr;
                    };
                    auto pickRec=[&](Species id)->const Recipe*{
                        if(!book.entries.contains(id))return nullptr;
                        auto& recs=book.entries.at(id).recipes;
                        if(recs.empty())return nullptr;
                        auto step=planStep(id);
                        size_t idx=book.chosen.contains(id)?book.chosen.at(id):step?step->recipe:0;
                        return &recs[std::min(idx,recs.size()-1)];
                    };
                    if(rootId){
                        const auto* recipe=pickRec(rootId);
                        const auto& entry=book.entries.at(rootId);
                        const int y0=tab==routes?166:146;
                        button({465,y0+5,76,39},L"合成树",trailOpen,true,rootId);
                        if(storedTrail.nodes.empty() || storedTrail.nodes.front().id!=rootId){
                            if(tab!=goals)button({756,y0+5,74,39},L"换目标",trailFind);
                        }else text(g,L"已固定",763,y0+14,65,13,mint,true);
                        Box rootBox{544,y0,209,50};
                        hits.push_back({rootBox,jump,rootId});
                        pill(g,rootBox,0xff243a50,gold);
                        art.icon(g,rootId,544,y0+5,40);
                        text(g,book.name(rootId),590,y0+4,162,15,white,true);
                        std::wstring caption=L"暂无配方";
                        if(recipe){
                            caption=recipe->parents.size()==4?L"四祖配种":recipe->parents.empty()?L"一方须为 "+wide(recipe->rank)+L" 级":L"配种";
                            caption+=L"  "+std::to_wstring(recipe-entry.recipes.data()+1)+L" / "+std::to_wstring(entry.recipes.size());
                            if(!recipe->condition.empty())caption+=L"  "+recipe->condition;
                        }
                        text(g,caption,590,y0+26,162,11,gold);
                        struct Material {Species id;std::wstring label;};
                        auto ingredients=[&](Species result,const Recipe& r){
                            std::vector<Material> out;
                            for(auto pid:r.parents)out.push_back({pid,book.name(pid)});
                            auto step=planStep(result);
                            auto familyNode=[&](const std::string& fam,Species chosen){
                                if(fam.empty())return;
                                auto label=Book::family(fam);
                                if(!chosen && r.parents.empty() && step){
                                    auto mate=step->left?step->left:step->right;
                                    if(mate && book.entries.at(mate).rank!=r.rank)label=wide(r.rank)+L" 级"+label;
                                }
                                out.push_back({chosen,chosen?wide(book.entries.at(chosen).rank)+L" "+book.name(chosen):label});
                            };
                            familyNode(r.a,step?step->left:0);
                            familyNode(r.b,step?step->right:0);
                            return out;
                        };
                        std::map<Species,int> drawn;
                        auto bound=pins.monsterSkills.find(goal);
                        const auto* current=planStep(rootId);
                        const Book::BranchNeeds emptyNeeds{};
                        auto tasksFor=[&](const Plan::Step* step)->const Book::BranchNeeds&{
                            if(!step)return emptyNeeds;
                            auto it=book.branchNeeds.find(size_t(step-book.plan.actions.data()));
                            return it==book.branchNeeds.end()?emptyNeeds:it->second;
                        };
                        auto material=[&](const Material& m,Box box,bool compact,Species via,const Plan::Step* step,int slot){
                            const int branch=step?step->branch[slot]:-1;
                            const auto* unit=step && !book.waitingForSave?book.findUnit(step->uid[slot]):nullptr;
                            const bool tracked=pins.counts.contains(goal);
                            bool ready=step && step->held[slot];
                            if(!tracked && m.id && frozen && !book.waitingForSave){
                                int n=drawn[m.id]++;
                                ready=n<frozen->lookup(m.id).owned.value_or(0)-book.planningKeep(m.id);
                                if(ready)for(auto u:book.unitsOf(m.id))
                                    if(!TargetRoster::protectedUnit(*u) && n--==0){unit=u;break;}
                            }
                            auto transfers=step?book.transfers(*step,slot):std::vector<Book::Transfer>{};
                            std::map<std::wstring,std::wstring> destinations;
                            for(const auto& transfer:transfers)destinations[transfer.skill]=transfer.target;
                            bool known=m.id && frozen && frozen->lookup(m.id).owned.has_value();
                            DWORD color=!m.id?skyBlue:ready?mint:gold;
                            bool over=m.id && (int(hits.size())==hover || int(hits.size())==cursor);
                            const auto& jobs=tasksFor(step)[slot];
                            if(!jobs.empty() && box.h>100){
                                hits.push_back({{box.x+6,box.y+109,box.w-12,28},findPlace,jobs.front().donor});
                                over=over || int(hits.size())==hover || int(hits.size())==cursor;
                            }
                            if(branch>=0)hits.push_back({box,openBranch,Species(branch)});
                            else if(m.id)hits.push_back({box,jump,m.id});
                            pill(g,box,over?0xff304966:0xff152437,over?white:color);
                            int ix=box.x+6;
                            if(m.id){
                                int sz=compact?24:32;
                                art.icon(g,m.id,ix,box.y+(box.h>100?3:(box.h-sz)/2),sz);ix+=sz+4;
                            }
                            int w=box.x+box.w-ix-3;
                            text(g,m.label,ix,box.y+2,w,m.label.size()>7?11:13,white,true);
                            std::wstring state=!m.id?L"按系别选亲代":ready?L"可用":!known?L"库存未知":book.planningKeep(m.id)?L"需另找 · 有保留":L"待获取";
                            if(branch>=0)state=L"中间代 · 展开";
                            if(unit)state+=(tracked?L" #":L"候选 #")+std::to_wstring(unit->uid);
                            if(!compact)text(g,state,ix,box.y+20,w,11,color);
                            auto skills=unit?unit->skills:std::vector<LearnedSkill>{};
                            if(branch>=0)for(const auto& t:transfers)skills.push_back({t.skill,-1});
                            std::stable_partition(skills.begin(),skills.end(),[&](const auto& sk){return destinations.contains(sk.name);});
                            const bool full=box.h>100;
                            int lineY=box.y+(compact?19:37);
                            if(!jobs.empty()){
                                const auto& job=jobs.front();
                                auto source=book.name(job.donor)+(job.uid?L" #"+std::to_wstring(job.uid):L"");
                                if(full){
                                    rule(g,box.x+8,box.y+39,box.w-16);
                                    int y=box.y+44;
                                    for(const auto& task:jobs){
                                        text(g,L"需传 "+task.carry,box.x+8,y,154,12,gold,true);
                                        y+=20;
                                    }
                                    for(const auto& transfer:transfers){
                                        if(y>box.y+86)break;
                                        text(g,L"留 "+transfer.skill,box.x+8,y,154,12,mint,true);y+=20;
                                    }
                                    if(y<=box.y+86)text(g,(job.random?L"随机 · ":job.uid?L"选用 ":L"来源 ")+source,box.x+8,y,154,11,skyBlue);
                                    if(y<=box.y+66)text(g,job.skill+(job.firstSp?L" · "+std::to_wstring(job.firstSp)+L" SP":L""),box.x+8,y+20,154,11,white);
                                    text(g,job.generations?L"需加代 · 查来源 ›":job.uid?L"查看来源图鉴 ›":L"查捕获地点 ›",box.x+8,box.y+114,154,12,skyBlue,true);
                                }else text(g,L"需传 "+job.carry,ix,lineY,w,11,gold,true);
                                if(!over)return;
                                pill(g,{22,184,422,337},0xff111f32,edgeBlue);
                                text(g,m.label+L" · 继承计划",40,195,390,16,white,true);
                                int y=226;
                                for(const auto& task:jobs){
                                    const auto& donor=book.entries.at(task.donor);
                                    auto origin=book.name(task.donor)+(task.uid?L" #"+std::to_wstring(task.uid):L"");
                                    text(g,origin+L" · "+task.skill+(task.random?L"（随机，抓到后核对）":task.uid?L"（已持有）":L"（固有）"),40,y,388,13,gold,true);
                                    text(g,task.formula.empty()?L"传给 "+book.name(rootId)+L" · 选留 "+task.carry:task.formula,40,y+22,388,12,white);
                                    text(g,task.skill+L"  "+task.training,40,y+43,388,12,mint);
                                    if(!task.uid && !donor.locations.empty())text(g,donor.locations.front(),40,y+63,388,11,skyBlue);
                                    y+=86;
                                }
                                text(g,job.generations?L"现有代数不足，还需额外配种。":L"按目标推算，配种前核对个体、阶级和 SP。",40,490,386,12,soft);
                                return;
                            }
                            if(skills.empty()){
                                std::wstring msg=branch>=0?L"按配方合成":ready?L"待核对个体技能":bound!=pins.monsterSkills.end()?L"仅作配种材料":L"先指定目标技能";
                                if(!m.id)msg=L"按系别选择";
                                text(g,msg,ix,lineY,w,11,soft);
                                if(full){
                                    text(g,branch>=0?L"展开查看上代":L"核对牧场或补抓",box.x+9,lineY+29,148,12,skyBlue);
                                    if(!tracked)text(g,L"加入规划后匹配配招",box.x+9,lineY+53,150,11,soft);
                                }
                            }else if(full){
                                rule(g,box.x+8,box.y+39,box.w-16);
                                int sy=box.y+46;
                                for(const auto& sk:skills){
                                    if(sy>box.y+105)break;
                                    bool keep=destinations.contains(sk.name);
                                    auto label=std::wstring(keep?L"留 ":L"可选 ")+sk.name;
                                    text(g,label,box.x+7,sy,115,11,keep?gold:white,keep);
                                    text(g,sk.sp>=0?std::to_wstring(sk.sp):L"—",box.x+124,sy,40,11,soft);
                                    sy+=25;
                                }
                                if(skills.size()>3)text(g,L"超过三栏，需拆分",box.x+8,box.y+119,150,11,gold);
                                else text(g,branch>=0?L"中间代选留 · 展开查看":L"可继承技能 / 已投 SP",box.x+8,box.y+119,150,11,soft);
                            }else{
                                auto line=std::wstring(destinations.empty()?L"可选 ":L"留 ")+skills.front().name;
                                if(skills.size()>1)line+=L" 等"+std::to_wstring(skills.size())+L"项";
                                text(g,line,ix,lineY,w,11,destinations.empty()?white:gold,true);
                            }
                            if(!over)return;
                            pill(g,{25,185,416,333},0xff111f32,edgeBlue);
                            art.icon(g,m.id,41,201,44);
                            text(g,m.label+L"  ·  "+state,94,202,332,16,white,true);
                            text(g,branch>=0?L"本代要选留的技能 · SP 需在配种后核对":L"本次继承候选 · 已投入 SP",94,227,330,13,soft);
                            int y=263;
                            for(const auto& skill:skills){
                                if(y>400)break;
                                bool keep=destinations.contains(skill.name);
                                text(g,skill.name,44,y,256,15,keep?gold:white,true);
                                text(g,skill.sp<0?L"SP 未确认":std::to_wstring(skill.sp)+L" SP",313,y,112,13,soft);
                                std::wstring note=L"可选 · 当前方案无需保留";
                                if(keep){
                                    note=branch>=0?L"中间代选留":L"保留";
                                    if(via)note+=L" → "+book.name(via);
                                    note+=L" → "+destinations.at(skill.name);
                                    if(skill.sp>=0)for(const auto& [skillKey,route]:book.skillRoutes){
                                        if(!pins.hasMonsterSkill(goal,skillKey))continue;
                                        for(const auto& stageKey:route.steps){
                                            const auto& node=art.skillCtx.talents.at(stageKey);
                                            if(node.inputs.size()!=1 || node.inputs.front()!=skill.name || node.requiredSp<=0)continue;
                                            const auto pair=route.joint.find(stageKey);
                                            if(unit && pair!=route.joint.end() &&
                                               (pair->second.uid[0]==unit->uid || pair->second.uid[1]==unit->uid))
                                                note+=L" · "+pair->second.progress();
                                            else{
                                                int gap=node.requiredSp-skill.sp;
                                                note+=gap>0?L" · 单只差 "+std::to_wstring(gap)+L" SP":L" · SP 已够";
                                            }
                                            break;
                                        }
                                    }
                                }
                                text(g,note,44,y+23,380,13,keep?mint:soft);
                                y+=62;
                            }
                            if(skills.empty())text(g,L"暂无技能记录，请在牧场核对。",44,264,380,14,soft);
                            rule(g,44,454,376);
                            text(g,L"金色为本次要留的技能，白色可按需替换。",44,469,378,13,gold);
                            text(g,L"点击材料展开配方，移开鼠标返回步骤。",44,493,378,12,soft);
                        };
                        if(recipe){
                            auto parents=ingredients(rootId,*recipe);
                            bool four=parents.size()==4;
                            for(int i=0;i<int(parents.size());++i){
                                auto& m=parents[i];
                                bool full=!four && (!tasksFor(current)[i].empty() || (current && (current->uid[i] || !book.transfers(*current,i).empty())) ||
                                    (!current && m.id && !book.unitsOf(m.id).empty()));
                                Box box{474+(i%2)*179,y0+62+(i/2)*63,167,full?140:55};
                                if(i<2)connect(647,y0+50,box.x+83,box.y);
                                else{
                                    Pen branch{Color(0xff537493),1.4f};
                                    int bx=i==2?468:826;
                                    g.DrawLine(&branch,box.x+83,y0+56,bx,y0+56);
                                    g.DrawLine(&branch,bx,y0+56,bx,box.y+24);
                                    g.DrawLine(&branch,bx,box.y+24,i==2?box.x:box.x+box.w,box.y+24);
                                }
                                material(m,box,false,0,current,i);
                                if(full || four || !m.id)continue;
                                auto child=current && current->branch[i]>=0?&book.plan.actions[current->branch[i]]:nullptr;
                                auto sub=child?&book.entries.at(m.id).recipes.at(child->recipe):pickRec(m.id);
                                if(sub && sub->parents.size()!=4){
                                    auto parts=ingredients(m.id,*sub);
                                    Pen branch{Color(0xff537493),1.4f};
                                    for(int j=0;j<int(parts.size());++j){
                                        int by=box.y+59+40*j;
                                        g.DrawLine(&branch,box.x+7,box.y+55,box.x+7,by+16);
                                        g.DrawLine(&branch,box.x+7,by+16,box.x+16,by+16);
                                        material(parts[j],{box.x+16,by,151,38},true,m.id,child,j);
                                    }
                                }else if(sub)button({box.x,box.y+62,167,32},L"展开四祖配方",jump,false,m.id);
                                else button({box.x,box.y+62,167,32},L"查获取地点",findPlace,false,m.id);
                            }
                            if(four)text(g,L"四祖先两两配种，中间代保留所需技能。",478,y0+183,342,12,gold);
                        }else{
                            text(g,entry.locations.empty()?L"未收录配种方式，请查看获取线索。":entry.locations.front(),478,y0+80,334,14,white);
                            button({554,y0+127,184,34},L"查看获取地点",findPlace,false,rootId);
                        }
                        rule(g,478,373,338);
                        if(bound!=pins.monsterSkills.end() && !bound->second.empty()){
                            text(g,drilling?L"最终目标 · "+book.name(goal):std::wstring(L"目标技能 · 继承条件"),478,380,200,14,mint,true);
                            text(g,L"点技能查看前置",684,382,138,12,soft);
                            int sy=405;
                            for(const auto& key:bound->second){
                                auto it=std::find(skillTargets.begin(),skillTargets.end(),key);
                                if(it==skillTargets.end())continue;
                                button({478,sy,134,39},key,planSkill,false,Species(it-skillTargets.begin()));
                                std::wstring hint;
                                if(art.skillCtx.talents.contains(key)){
                                    const auto& node=art.skillCtx.talents.at(key);
                                    for(const auto& input:book.chosenInputs(node))hint+=(hint.empty()?L"":L" + ")+input;
                                    if(hint.empty())hint=node.sourceLabel();
                                    if(node.requiredSp>0)hint+=L" · "+std::to_wstring(node.requiredSp)+L" SP";
                                }
                                text(g,hint,620,sy+1,201,11,white,true);
                                if(book.goalRoutes.contains(goal) && book.goalRoutes.at(goal).contains(key)){
                                    const auto& route=book.goalRoutes.at(goal).at(key);
                                    auto todo=route.summary();
                                    DWORD tone=soft;
                                    for(const auto& [leaf,source]:route.sources){
                                        if(source.innate){todo=L"子代自带 · 选留";tone=mint;}
                                        if(source.onTarget){todo=L"目标已学会";tone=mint;}
                                        if(source.missing){
                                            todo=L"缺 "+leaf+L" ×"+std::to_wstring(source.missing)+L" · 查来源";
                                            tone=gold;break;
                                        }
                                        for(const auto& pick:source.picks)if(pick.goal==goal){
                                            todo=pick.uid?(pick.parent?L"亲代 #":L"未接入 #")+std::to_wstring(pick.uid):L"待核对 "+book.name(pick.species);
                                            todo+=L" · "+leaf;
                                            tone=pick.uid && pick.parent?mint:gold;
                                            for(const auto& nextKey:route.steps){
                                                const auto& nextNode=art.skillCtx.talents.at(nextKey);
                                                if(nextNode.inputs.size()!=1 || nextNode.inputs.front()!=leaf || !nextNode.requiredSp)continue;
                                                if(auto pair=route.joint.find(nextKey);pair!=route.joint.end()){
                                                    todo=leaf+L" · "+pair->second.progress();
                                                    tone=pair->second.gap()?gold:mint;
                                                }else if(pick.sp<0){todo+=L" · 核对 SP";tone=gold;}
                                                else if(pick.sp<nextNode.requiredSp){
                                                    todo+=L" 差"+std::to_wstring(nextNode.requiredSp-pick.sp)+L" SP";tone=gold;
                                                }
                                                break;
                                            }
                                            break;
                                        }
                                    }
                                    std::wstring sides;
                                    for(int k=0;k<4;++k)for(const auto& job:tasksFor(current)[k])if(job.target==key){
                                        if(!sides.empty())sides+=L" + ";
                                        sides+=(recipe && recipe->parents.size()==4?std::to_wstring(k+1)+L"号":std::wstring(k?L"右支 ":L"左支 "))+job.carry;
                                    }
                                    if(!sides.empty()){todo=sides;tone=gold;}
                                    text(g,todo,620,sy+20,201,11,tone);
                                }
                                sy+=47;
                            }
                        }else{
                            text(g,L"悬停材料看全部技能，点击查看配方",478,388,340,14,white,true);
                            text(g,L"绿色边框表示有可用个体，金色需补齐或核对。",478,418,340,12,soft);
                            if(pins.counts.contains(rootId) && tab!=routes)
                                button({478,464,158,36},L"为它选技能",startBindSkill,false,rootId);
                            if(tab==dex && !selected)button({654,464,164,36},L"查看全部配方",jump,false,rootId);
                            else if(tab==routes)button({478,464,158,36},L"查看可选配方",routeTabRecipe,false,rootId);
                        }
                    }
                }
            }else if(tab==settings && gameAdjustments){
                ringStatus=ringLink.status();
                const bool live=liveCurve && !offline;
                auto label=draggingSlider==ringSlider?L"松开应用":!live?L"连接游戏后生效":
                           ringStatus<0?L"未生效，检查插件":ringStatus?L"已生效":L"等待插件响应";
                DWORD tone=draggingSlider==ringSlider?gold:!live?soft:ringStatus<0?gold:ringStatus?mint:soft;
                drawAdjustmentPreview(g,curveValue(),cooldownValue(),label,tone);
            }else if(tab==settings){
                Profiles::backdrop(g);
                auto sample=[](Tag t){
                    field::Card card{{10004,"多拉奇",.5f,.5f,12},false,0,0,1};
                    card.rank="B";
                    switch(t){
                        case Tag::focus:case Tag::material:card.target=2;card.shortage=1;break;
                        case Tag::done:card.target=1;break;
                        case Tag::newMonster:card.uncollected=true;card.owned=0;card.actor.label="妖精史莱姆";break;
                        case Tag::family:card.candidate=true;break;
                        case Tag::skill:card.skillTag=L"全体恢复";card.actor.label="妖精史莱姆";break;
                        case Tag::drop:card.medal=true;card.actor.label="宝箱怪";break;
                        case Tag::root:case Tag::flower:case Tag::medal:case Tag::inspect:
                            card.container=true;card.medal=t==Tag::medal;card.meters=16;
                            card.plant=t==Tag::root?1:t==Tag::flower?2:0;
                            card.actor.label=card.plant==1?"生命树之根  16m":card.plant==2?"生命树之花  16m":
                                card.medal?"小徽章 · 罐子  16m":"待调查 · 宝箱  16m";break;
                        default:break;
                    }
                    return card;
                };
                auto preview=[&](Tag t,Style look,int cy){
                    if(!look.format)return;
                    Bitmap buffer(284,108);
                    {
                        Graphics p(&buffer);p.Clear(Color(0));
                        if(t==Tag::checklist){
                            Panel panel;
                            panel.box={5,2,274,look.format==1?34:104};
                            if(look.format==1)panel.summary=L"待完成 1 项   ·   多拉奇 1 / 2";
                            panel.rows.push_back({L"多拉奇",L"1 / 2",false});panel.total=1;
                            paintPanel(p,panel);
                        }else{
                            auto c=sample(t);
                            decorate(c,t,look,opts.rank,false);
                            auto b=tagBox(c);b.x=(284-b.w)/2;b.y=4;
                            paintCards(p,{{c,b,142,b.y+b.h+13}});
                        }
                    }
                    ColorMatrix matrix{};for(int i=0;i<5;++i)matrix.m[i][i]=1;
                    matrix.m[3][3]=look.alpha()/255.f;
                    ImageAttributes fx;fx.SetColorMatrix(&matrix);
                    float scale=look.scale();
                    int w=int(284*scale),h=int(108*scale);
                    g.DrawImage(&buffer,Rect(646-w/2,cy,w,h),0,0,284,108,UnitPixel,&fx);
                };
                if(editLabels){
                    text(g,tagNames[int(currentTag)],480,100,310,20,white,true);
                    Options base=opts;base.mode=Options::smart;base.enabled=true;base.list=true;
                    auto look=base.style(currentTag);
                    auto choices=[&](int y,const wchar_t* title,int action,int value,std::vector<std::wstring> names){
                        text(g,title,480,y,320,14,soft);
                        int step=338/int(names.size());
                        for(int i=0;i<int(names.size());++i)
                            button({480+i*step,y+24,step-6,34},names[i],action,i==value,Species(i));
                    };
                    if(currentTag==Tag::checklist)
                        choices(144,L"清单内容",tagFormat,look.format,{L"隐藏",L"摘要",L"展开"});
                    else choices(144,L"标签内容",tagFormat,look.format,{L"隐藏",L"图标",L"单行",L"详情"});
                    choices(214,L"大小",tagSize,look.size,{L"小",L"标准",L"大"});
                    choices(284,L"不透明度",tagOpacity,look.opacity,{L"65%",L"85%",L"100%"});
                    rule(g,480,360,332);
                    if(look.format)preview(currentTag,look,376);
                    else text(g,L"此类标签已隐藏",486,400,300,15,soft);
                    bool blocked=(currentTag==Tag::checklist && !opts.list) ||
                        ((currentTag==Tag::root || currentTag==Tag::flower) && !showPlants) ||
                        (currentTag==Tag::medal && !containerMode) || (currentTag==Tag::inspect && containerMode!=2) ||
                        (currentTag==Tag::drop && !notifyMedals);
                    text(g,blocked?(currentTag==Tag::checklist?L"原野设置中的愿望清单已关闭":L"请先在小徽章页开启对应提醒"):
                        L"分类设置用于智能精简，专注模式另有筛选。",480,518,336,13,blocked?gold:soft);
                }else{
                    text(g,L"原野预览",480,105,260,19,white,true);
                    bool visible=opts.enabled && opts.mode!=Options::quiet;
                    text(g,visible?L"模拟数据   /   "+std::wstring(Options::modes[opts.mode]):L"已隐藏全部原野提示",480,153,324,14,soft);
                    auto checklist=opts.style(Tag::checklist);
                    int y=225;
                    int listHeight=checklist.format?int((checklist.format==1?40:108)*checklist.scale()):0;
                    for(Tag t:{Tag::material,Tag::newMonster,Tag::skill,Tag::medal,Tag::root,Tag::flower,Tag::ordinary}){
                        if((t==Tag::medal && !containerMode) || ((t==Tag::root || t==Tag::flower) && !showPlants))continue;
                        auto look=opts.style(t);
                        if(!look.format)continue;
                        int dy=int((look.format==3?90:look.format==1?40:58)*look.scale());
                        if(y+dy>524-listHeight)break;
                        preview(t,look,y);y+=dy;
                    }
                    if(listHeight)preview(Tag::checklist,checklist,532-listHeight);
                    else if(y==225)text(g,L"F10 仍可打开手记",485,315,310,16,soft);
                }
            }else if(tab==routes && !treeView && isRouteSkillActive()){
                Profiles::backdrop(g,0xff265359);
                drawRouteTabs();
                const auto skTargets=pins.allWantedSkills();
                const auto& tn=skTargets[routeSkillIdx];
                if(art.talentInfo.contains(tn)){
                    const auto& ti=art.talentInfo.at(tn);
                    const auto& node=art.skillCtx.talents.at(tn);
                    text(g,tn,480,132,260,18,white,true);
                    text(g,node.sourceLabel()+(ti.owners.empty()?L"":L"  ·  "+std::to_wstring(ti.owners.size())+L" 种怪物"),480,158,334,12,ti.owners.empty()?gold:mint,true);
                    art.drawSkillSteps(g,ti,182,0);
                    rule(g,480,290,334);
                    text(g,L"获得方法与进化路线",480,298,220,13,gold,true);
                    std::wstring evo=ti.evo.empty()?L"用下方的怪物作亲代，配种时可让子代继承这项技能。":ti.evo;
                    text(g,evo,480,320,334,13,ti.evo.empty()?soft:gold);
                    if(!ti.owners.empty()){
                        rule(g,480,404,334);
                        text(g,L"来源怪物（点击查看获取地点）",480,414,240,13,mint,true);
                        Snapshot empty{};const auto& snap=frozen?*frozen:empty;
                        auto sorted=book.sortedSkillOwners(ti.owners,snap);
                        int nshow=std::min(int(sorted.size()),4);
                        for(int i=0;i<nshow;++i){
                            Species oid=sorted[i];
                            bool own=node.kind!=SkillNode::random && book.usable(oid,snap)>0;
                            button({480+(i%2)*170,444+(i/2)*38,162,32},(own?L"● ":L"")+book.name(oid),findPlace,false,oid);
                        }
                    }
                }
            }else if(tab==routes && !routeHasGoal){
                Profiles::backdrop(g,0xff274863);
                text(g,L"配种规划怎么用？",480,116,320,21,white,true);
                text(g,L"三步完成目标怪与技能的配种路线：",480,152,326,13,soft);
                text(g,L"1. 添加目标",480,200,320,15,gold,true);
                text(g,L"在「图鉴」挑怪物或技能加入愿望单，也可从「配队」一键导入。",480,224,330,13,soft);
                text(g,L"2. 补齐缺口",480,282,320,15,mint,true);
                text(g,L"左侧会自动列出还缺的怪、捕获地点与待投入的 SP。",480,306,330,13,soft);
                text(g,L"3. 按树配种",480,364,320,15,skyBlue,true);
                text(g,L"点「合成树」看亲代，也可以换配方或对比方案。",480,388,330,13,soft);
            }else if(!showId && tab==dex){
                Profiles::backdrop(g);
                text(g,L"没有匹配的怪物",480,188,325,19,white,true);
                if(activeDexFilters()){
                    text(g,L"可以先清空筛选，保留当前搜索词。",480,228,328,14,soft);
                    button({480,276,116,34},L"清空筛选",clearFilter);
                }else text(g,L"试试缩短名字，或只搜一个地点或特性。",480,228,330,14,soft);
                if(!query.empty())button({610,276,116,34},L"清空搜索",clearSearch);
            }else if(!showId){
                Profiles::backdrop(g);
                for(int i=0;i<3;++i)if(book.entries.contains(Book::offset+1+i))
                    art.icon(g,Book::offset+1+i,483+i*91,159,82);
                text(g,L"怪物图鉴",484,289,260,20,white,true);
                text(g,std::to_wstring(book.entries.size())+L" 个物种    /    按名称或特性搜索",484,333,272,14,mint);
                text(g,L"选择怪物，点「合成树」查看亲代。",484,378,314,14,soft);
            }else{
                if(infoId!=showId){
                    infoId=showId;infoPage=0;
                    if(!book.findUnit(selectedUnit) || book.findUnit(selectedUnit)->species!=showId)selectedUnit=0;
                }
                art.draw(g,book,showId,infoMode==attributes,hoverTrait,hoverSkill);
                if(book.entries.contains(showId)){
                    auto& e=book.entries.at(showId);
                    auto unitsHere=book.unitsOf(showId);
                    button({538,92,66,27},unitsHere.empty()?L"登记个体":L"个体 "+std::to_wstring(unitsHere.size()),monsterUnits,infoMode==monsterUnits);
                    button({609,92,62,27},L"合成树",trailOpen,true,showId);
                    if(infoMode==monsterUnits){
                        if(!book.hasProfile()){
                            text(g,L"请先选择本地档案",480,270,320,17,white,true);
                            text(g,L"连接游戏后会自动识别当前存档；离线可先选本地档案再登记个体。",480,305,334,13,soft);
                            for(int slot=1;slot<=RanchProfile::maxSlots;++slot)
                                button({480+(slot-1)*114,364,104,36},RanchProfile::slotLabel(slot),setProfile+slot,false);
                        }else{
                            if(!selectedUnit || !book.findUnit(selectedUnit) || book.findUnit(selectedUnit)->species!=showId)
                                selectedUnit=unitsHere.empty()?0:unitsHere.front()->uid;
                            const auto* currentUnit=book.findUnit(selectedUnit);
                            if(!book.liveRanch && (!currentUnit || !currentUnit->synced))
                                button({480,262,102,30},L"＋ 登记个体",unitAdd,false,showId);
                            if(unitsHere.empty()){
                                text(g,book.activeLabel()+(book.liveRanch?L" 未持有此物种个体":L" 暂未登记个体"),480,312,334,15,white,true);
                                text(g,book.liveRanch?L"招募或配种获得该怪物后会自动同步个体技能与 SP。":
                                     L"登记后可确认每只个体的保留状态、已学技能与投入 SP。未填字段保持留空。",480,344,334,13,soft);
                            }else if(const auto* unit=currentUnit){
                                size_t pos=0;
                                for(size_t k=0;k<unitsHere.size();++k)if(unitsHere[k]->uid==unit->uid){pos=k;break;}
                                if(unit->synced){
                                    std::wstring title=L"#"+std::to_wstring(unit->uid)+(unit->nickname.empty()?L"":L" "+unit->nickname);
                                    if(unitsHere.size()>1){
                                        button({480,262,28,30},L"‹",unitPrev);
                                        text(g,title+L" ("+std::to_wstring(pos+1)+L"/"+std::to_wstring(unitsHere.size())+L")",514,268,170,13,gold,true);
                                        button({688,262,28,30},L"›",unitNext);
                                    }else{
                                        text(g,title+L"  ·  "+(book.liveRanch?L"实时同步":L"上次同步"),480,268,236,13,book.liveRanch?mint:gold,true);
                                    }
                                    button({724,262,90,30},unit->reserved?L"保留 ✓":L"未保留",unitReserve,unit->reserved);
                                    std::wstring meta=std::wstring(L"位置：")+Individual::partyLabel(unit->party)+
                                        L"   ·   尺寸："+Individual::sizeLabel(unit->size)+
                                        (unit->level>0?L"   ·   Lv "+std::to_wstring(unit->level):L"")+
                                        (unit->plus>=0?L"   ·   +"+std::to_wstring(unit->plus):L"");
                                    text(g,meta,480,306,334,13,white,true);
                                    std::wstring spLine=L"已学技能 ("+std::to_wstring(unit->skills.size())+L"/3)";
                                    if(unit->unspentSp>=0)spLine+=L"   ·   剩余 SP "+std::to_wstring(unit->unspentSp);
                                    text(g,spLine,480,340,334,13,mint,true);
                                    if(unit->skills.empty()){
                                        text(g,L"未读取到已学技能。",480,378,334,13,soft);
                                    }else for(size_t k=0;k<unit->skills.size() && k<3;++k){
                                        int sy=374+int(k)*42;
                                        const auto& sk=unit->skills[k];
                                        pill(g,{480,sy,334,34},0xff18283a,0xff34506e);
                                        text(g,sk.name,492,sy+8,210,14,white,true);
                                        text(g,sk.sp<0?L"SP 未知":L"已投 "+std::to_wstring(sk.sp)+L" SP",706,sy+8,98,13,sk.sp>0?gold:soft,true);
                                    }
                                    text(g,unit->reserved?L"已保留此个体，不作亲代。":unit->lineup?L"主力或计划用料，已自动保留。":
                                         unit->protectedParent()?L"受出战保护，可在游戏出战中调整。":L"点右上「保留」可保护这只个体。",480,508,222,12,soft);
                                    if(!book.liveRanch)button({708,502,106,30},L"＋ 登记个体",unitAdd,false,showId);
                                }else{
                                    if(unitsHere.size()>1){
                                        button({590,262,28,30},L"‹",unitPrev);
                                        text(g,L"#"+std::to_wstring(unit->uid)+L" ("+std::to_wstring(pos+1)+L"/"+std::to_wstring(unitsHere.size())+L")",622,268,94,13,gold,true);
                                        button({718,262,28,30},L"›",unitNext);
                                    }else{
                                        text(g,L"个体 #"+std::to_wstring(unit->uid)+L"  ·  "+book.activeLabel(),592,268,150,13,gold,true);
                                    }
                                    button({754,262,60,30},L"删除",unitRemove);
                                    button({480,302,80,28},unit->reserved?L"保留 ✓":L"未保留",unitReserve,unit->reserved);
                                    button({566,302,80,28},std::wstring(L"队伍:")+Individual::partyLabel(unit->party),unitParty,unit->party!=0);
                                    button({652,302,72,28},std::wstring(L"尺寸:")+Individual::sizeLabel(unit->size),unitSize,unit->size!=0);
                                    button({480,336,26,26},L"−",unitLevelLess);
                                    text(g,unit->level<0?L"Lv 未填":L"Lv "+std::to_wstring(unit->level),510,340,62,12,unit->level<0?soft:white,true);
                                    button({574,336,26,26},L"＋",unitLevelMore);
                                    button({616,336,26,26},L"−",unitPlusLess);
                                    text(g,unit->plus<0?L"+值 未填":L"+"+std::to_wstring(unit->plus),646,340,62,12,unit->plus<0?soft:white,true);
                                    button({710,336,26,26},L"＋",unitPlusMore);
                                    text(g,L"已确认技能 ("+std::to_wstring(unit->skills.size())+L"/3)",480,374,142,13,mint,true);
                                    if(unit->skills.size()<3){
                                        button({626,368,90,26},L"＋ 选技能",unitPickSkill);
                                        if(art.innateSkill.contains(showId) && !unit->hasSkill(art.innateSkill.at(showId)))
                                            button({722,368,92,26},L"＋ 固有技能",unitAddInnate);
                                    }
                                    if(unit->skills.empty()){
                                        text(g,L"尚未确认技能（仅持有物种不会自动标为已掌握）。",480,410,334,13,soft);
                                    }else for(size_t k=0;k<unit->skills.size() && k<3;++k){
                                        int sy=404+int(k)*38;
                                        const auto& sk=unit->skills[k];
                                        text(g,sk.name,480,sy+5,146,13,white,true);
                                        button({632,sy,26,28},L"−",unitSkillSpLess,false,Species(k));
                                        text(g,sk.sp<0?L"SP 未填":L"SP "+std::to_wstring(sk.sp),662,sy+5,60,12,sk.sp<0?soft:gold,true);
                                        button({724,sy,26,28},L"＋",unitSkillSpMore,false,Species(k));
                                        button({756,sy,58,28},L"移除",unitSkillRemove,false,Species(k));
                                    }
                                }
                            }
                        }
                    }else if(infoMode==monsterSkills){
                        art.drawMonsterSkills(g,book,showId);
                        if(auto it=art.innateSkill.find(showId);it!=art.innateSkill.end()){
                            bool wanted=pins.hasSkill(it->second);
                            button({480,508,158,34},L"哪些怪物有这项技能？",innateOwners,false,showId);
                            button({650,508,163,34},wanted?L"移出愿望单":L"加入愿望单",innateWish,wanted,showId);
                        }
                    }else if(infoMode==habitats){
                        auto areas=e.locations;
                        if(!e.notice.empty())areas.insert(areas.begin(),e.notice);
                        int pages=std::max(1,(int(areas.size())+3)/4);
                        infoPage%=pages;
                        text(g,L"获取线索    "+std::to_wstring(areas.size()),480,268,175,14,mint,true);
                        if(pages>1)button({708,262,104,30},std::to_wstring(infoPage+1)+L" / "+std::to_wstring(pages)+L"   ›",moreInfo);
                        if(areas.empty()){
                            text(g,L"尚未收录原野地点",480,310,292,16,white,true);
                            text(g,e.recipes.empty()?L"请核对剧情与活动条件":L"可查看左侧配方",480,349,288,14,soft);
                        }
                        for(int i=0;i<4 && infoPage*4+i<int(areas.size());++i){
                            auto& line=areas[infoPage*4+i];int y=312+59*i;
                            auto pos=line.find(L"  ");
                            text(g,line.substr(0,pos),480,y,327,pos!=std::wstring::npos && pos>18?12:14,white,true);
                            if(pos!=std::wstring::npos)text(g,line.substr(pos+2),480,y+23,324,13,gold);
                        }
                    }else if(infoMode==uses){
                        int pages=std::max(1,(int(e.children.size())+4)/5);
                        infoPage%=pages;
                        text(g,L"指定亲本用途    "+std::to_wstring(e.children.size()),480,268,175,14,mint,true);
                        if(pages>1)button({708,262,104,30},std::to_wstring(infoPage+1)+L" / "+std::to_wstring(pages)+L"   ›",moreInfo);
                        if(e.children.empty())text(g,L"没有指定这只怪物的配方，也可以试试同系配种",480,315,317,14,soft);
                        for(int i=0;i<5 && infoPage*5+i<int(e.children.size());++i){
                            auto child=e.children[infoPage*5+i];int y=303+i*49;

                            text(g,book.name(child),480,y,180,15,white,true);
                            text(g,book.partner(showId,child),480,y+21,170,13,soft);
                            button({657,y+3,74,33},L"合成树",trailOpen,false,child);
                            button({739,y+3,78,33},L"查配方",jump,false,child);
                        }
                    }
                    drawMonsterTabs();
                }
            }
        }
        if(!inAdvisor() && ids.size()>perPage){
                if(page>0)button({24,525,92,30},L"上一页",prev);
                text(g,std::to_wstring(page+1)+L" / "+std::to_wstring((ids.size()+perPage-1)/perPage),207,530,95,14,soft);
                if((page+1)*perPage<int(ids.size()))button({345,525,92,30},L"下一页",next);
        }
        SolidBrush line{Color(0xff304157)};g.FillRectangle(&line,24,571,808,1);
        if(trainingOpen || routeRecipeOpen)text(g,L"Esc   返回配方预览",704,584,131,13,soft);
        else if(profileOpen || preferenceOpen || !replacement.empty())
            text(g,profileOpen?L"Esc   收起档案":preferenceOpen?L"Esc   返回配方预览":L"Esc   取消替换",704,584,131,13,soft);
        else if(sortOpen)
            text(g,L"Esc   收起排序",704,584,131,13,soft);
        else if(filterOpen)
            text(g,L"Esc   收起筛选",704,584,131,13,soft);
        else if((tab==skills || (tab==goals && goalsMode==1)) && previewSkill>=0)
            text(g,skillLocked?L"已锁定   ·   再点当前行解锁":L"点击技能名锁定详情",632,584,211,13,skillLocked?gold:soft);
        else if((tab==dex || (tab==nearby && !inAdvisor()) || (tab==goals && goalsMode==0)) && !selected && !ids.empty() &&
                book.entries.contains(ids[page*perPage]))
            text(g,locked?L"已锁定   ·   再点当前行解锁":L"点击头像或名称锁定资料",632,584,211,13,locked?gold:soft);
        if(adjusting())text(g,L"仅限单机",759,584,77,13,soft);
        if(tab==settings && !gameAdjustments && !profileOpen){
            if(art.canFetch){
                std::wstring cacheLabel=art.bulkRunning()
                    ?L"缓存中 "+std::to_wstring(art.cachedCount)+L"/"+std::to_wstring(art.totalCount)
                    :(art.totalCount && art.cachedCount>=art.totalCount)
                        ?L"本地头像 "+std::to_wstring(art.cachedCount)+L"/"+std::to_wstring(art.totalCount)
                        :L"预缓存头像 "+std::to_wstring(art.cachedCount)+L"/"+std::to_wstring(art.totalCount);
                button({474,578,170,30},cacheLabel,bulkCache,art.bulkRunning());
                button({652,578,180,30},art.online?L"Wiki 头像 · 联网":L"Wiki 头像 · 仅本地",wikiToggle,art.online);
            }
            else text(g,L"头像  ·  仅本地",706,584,126,13,soft,true);
        }
        const bool canGoBack=!history.empty() && !selected && !bindMonster && !bindUnit && !choosingOption();
        if(canGoBack){
            const auto& from=history.back();
            const auto* label=from.bindUnit?L"返回个体":from.bindMonster?L"返回配招":from.tab==skills?L"返回技能":
                from.tab==goals?L"返回愿望单":from.tab==routes?L"返回路线":
                from.advisorOpen?L"返回配队":from.tab==nearby?(offline || from.ranchView!=showField?L"返回牧场":L"返回附近"):L"返回图鉴";
            const bool nestedTree=tab==routes && treeView && routeSkillIdx>=0 && !skillDrillStack.empty();
            button({24,578,152,30},std::wstring(L"← ")+label+(nestedTree?L"":L"   Esc"),back);
        }
        const bool showWish=canUndoWish();
        std::wstring profileErr=book.autoSaveHash?
            L"自动存档保留记录读取失败，请检查 save-"+RanchProfile::hexHash(book.autoSaveHash)+L".txt。":
            book.activeSlot?
            L"档案读取失败，规划未扣除保留量。请检查 profile-"+std::to_wstring(book.activeSlot)+L".txt。":
            L"保留记录读取失败，规划未扣除保留量。请检查 reserves.txt。";
        std::wstring ranchFooter=book.hasProfile()?
            book.activeLabel()+L"  ·  "+(book.liveRanch?L"个体技能已自动同步，保留的数量与个体不作亲代":L"存档已隔离，保留的数量与个体不作亲代"):
            L"按物种保留，各存档共用   ·   连接游戏自动识别或选本地档案";
        const wchar_t* footer=book.waitingForSave && inRanch()?L"等待识别当前存档，已暂停个体同步和快照保存。":
            reserveLoadError?profileErr.c_str():
            reserveSaveError?L"档案或保留记录仅本次生效，请检查目录权限。":
            inAdvisor() && trainer.unreadable?L"代练档案读取失败，已暂停写入，请检查代练文件。":
            inAdvisor() && trainer.error?L"代练设置写入失败，请检查目录权限。":
            inAdvisor() && trainer.full?L"代练队列已满（64 只），请先移除已有目标。":
            wishSaveError?L"愿望单未完整保存，请检查目录权限。":
            saveError?L"写入失败，请检查助手目录权限。":
            showWish?lastWish->message.c_str():
            !replacement.empty()?L"方向键选择要换下的技能   ·   Enter 确认":
            inAdvisor()?(exploring?L"滚轮翻动右侧子地图  ·  左栏可按大区一键勾选":riseView?L"滚轮翻页 · 只列指定双亲或指定亲代加系别的升阶路线":L"滚轮切换队员或候选  ·  预览合成树不会改动已有配招"):
            inRanch()?ranchFooter.c_str():
            tab==routes?L"配种前请确认亲代满 Lv.10，并核对体型与继承技能":
            selected?(ids.empty()?L"Esc 返回上一级":L"Esc 返回上一级   ·   采用后优先按此配方规划"):
            bindUnit?L"确认后仅保存在当前本地档案   ·   Esc 返回个体页":
            bindMonster?L"选用后自动保存   ·   Esc 返回配招前的页面":
            adjusting()?L"↑ ↓ 选择   ·   ← → 调节滑块   ·   Enter 确认":
            offline?L"Tab 切栏   ·   方向键选择   ·   Enter 确认   ·   F10 关闭":
            L"Tab 切栏   ·   方向键选择   ·   Enter 确认   ·   F10 返回游戏";
        if(showWish)button({500,578,120,30},L"撤销  Ctrl+Z",undoWish);
        const int footerX=canGoBack?190:25;
        text(g,footer,footerX,584,(showWish?492:tab==settings?468:625)-footerX,13,
             saveError || wishSaveError || reserveLoadError || reserveSaveError?gold:showWish?mint:soft);
        button({350,15,148,32},book.activeLabel()+(profileOpen?L"  ▴":L"  ▾"),profileMenu,profileOpen || book.hasProfile());
        if(hoverSkill && infoMode!=monsterSkills && !art.skillHitName.empty())
            art.drawSkillTooltip(g,art.skillHitName);
        else if(!hoverTrait.empty() && tab!=medals && tab!=settings && !(tab==dex && filterOpen) && !(tab==routes && treeView) && infoMode==attributes)
            art.drawTraitTooltip(g,hoverTrait);
        Pen grip{Color(0xff526885),1.3f};
        for(int k=0;k<3;++k)g.DrawLine(&grip,width-6-k*4,height-3,width-3,height-6-k*4);
    }
    // Same page numbers as --book. A live request needs a fresh snapshot from the player loop.
    static constexpr UINT openPageMessage=WM_APP+41;
    static constexpr int openRanchPage=9,openPartyPage=10,openTreePage=11,openTreeRanch=12,openTreeTeam=13;
    static constexpr int openLineup=14,openPlans=15;
    static bool treePage(int target){return target>=openTreePage && target<=openPlans;}
    int requestedTab=0;
    void startOffline(int target,std::shared_ptr<const Snapshot> snapshot){
        const bool direct=treePage(target);
        tab=direct?dex:(target==openRanchPage || target==openPartyPage)?nearby:target;
        show(GetDesktopWindow(),std::move(snapshot),direct);game=nullptr;
        if(target==openPartyPage || target==openRanchPage || direct)openPage(target);
        if(searchable())SetFocus(search);
    }
    void openPage(int target){
        if(target==openLineup || target==openPlans){act(target==openLineup?lineupHome:lineupPlans);return;}
        if(treePage(target)){act(target==openTreeTeam?trailTeam:target==openTreeRanch?trailRanch:trailHome);return;}
        forgetTools();desk.hide(hwnd,true);desk.picker.active=false;trailView=treeIsRoot=false;
        desk.lineup.visible=desk.lineup.returnHere=false;
        bindMonster=0;bindUnit=0;profileOpen=false;locked=false;previewId=0;hover=-1;
        if(target==openRanchPage)act(showRanch);
        else if(target==openPartyPage){
            if(!inAdvisor())act(showAdvisor);
            partyView=true;stageView=false;trainingView=false;exploring=false;roleView=false;showHunt=false;squad.row=-1;
        }else act(target);
        SetForegroundWindow(hwnd);
        SetFocus(searchable()?search:hwnd);
    }
    static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
        auto* c=reinterpret_cast<Controls*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(!c)return DefWindowProcW(h,msg,wp,lp);
        switch(msg){
        case openPageMessage:
            if((wp>=nearby && wp<=settings) || wp==openRanchPage || wp==openPartyPage || treePage(int(wp))){
                if(c->offline)c->openPage(int(wp));
                else c->requestedTab=int(wp);
            }
            return 0;
        case WM_TIMER:
            if(wp==17 && c->opened()){
                c->refreshTeamFile(GetTickCount64());
                c->art.tick(c->desk.opened()?c->desk.window:h);
            }
            return 0;
        case WM_CTLCOLOREDIT:{
            auto dc=reinterpret_cast<HDC>(wp);
            SetTextColor(dc,RGB(230,239,245));SetBkColor(dc,RGB(29,39,56));
            SetDCBrushColor(dc,RGB(29,39,56));return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
        }
        case WM_COMMAND:
            if(reinterpret_cast<HWND>(lp)==c->search){
                if(HIWORD(wp)==EN_CHANGE && !c->restoringQuery){
                    wchar_t value[80]{};
                    c->replacement.clear();
                    GetWindowTextW(c->search,value,80);c->searchTerm()=value;if(c->tab==skills)c->previewSkill=-1;c->previewId=0;c->locked=false;c->page=0;c->cursor=-1;
                    c->populate();InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
                }else if(HIWORD(wp)==EN_SETFOCUS || HIWORD(wp)==EN_KILLFOCUS){
                    InvalidateRect(h,nullptr,FALSE);
                }
            }
            return 0;
        case WM_KEYDOWN:
            if(c->draggingSlider){
                if(wp==VK_ESCAPE)c->finishAdjustment(false);
                return 0;
            }
            if((lp & (1LL<<30)) && (wp==VK_RETURN || wp==VK_TAB))return 0;
            switch(wp){
            case VK_ESCAPE:
                if(c->trailView)c->act(trailReturn);
                else if(!c->replacement.empty())c->act(cancelReplace);
                else if(c->quickOpen)c->act(quickMode);
                else if(c->profileOpen)c->act(profileMenu);
                else if(c->inAdvisor() && c->riseView)c->act(partyToggle);
                else if(c->inAdvisor() && c->partyView && c->showHunt)c->act(huntList);
                else if(c->tab==settings && c->editLabels)c->act(editTags);
                else if(c->preferenceOpen)c->act(prefer);
                else if(c->trainingOpen)c->act(showTraining);
                else if(c->routeRecipeOpen)c->act(routeTabTree);
                else if(c->sortOpen)c->act(sortMenu);
                else if(c->filterOpen)c->act(filter);
                else if(c->tab==routes && c->treeView && c->routeSkillIdx>=0 && !c->skillDrillStack.empty())c->act(drillSkillBack);
                else if(!c->history.empty() || c->progressOrigin)c->act(back);
                else c->dismiss();
                break;
            case VK_PRIOR:c->act(c->trainingOpen?trainingPrev:prev);break;
            case VK_NEXT:c->act(c->trainingOpen?trainingNext:next);break;
            case 'T':if(c->keyHeld(VK_CONTROL))c->act(trailHome);break;
            case 'B':if(c->keyHeld(VK_CONTROL))c->act(lineupHome);break;
            case 'Z':if(c->keyHeld(VK_CONTROL) && c->canUndoWish())c->act(undoWish);break;
            case 0x46:if(c->keyHeld(VK_CONTROL) && c->searchable())SetFocus(c->search);break;
            case VK_TAB:c->navigate(c->keyHeld(VK_SHIFT)?VK_PRIOR:VK_NEXT);break;
            case VK_UP:c->navigate(VK_UP);break;
            case VK_DOWN:c->navigate(VK_DOWN);break;
            case VK_LEFT:c->navigate(VK_LEFT);break;
            case VK_RIGHT:c->navigate(VK_RIGHT);break;
            case VK_RETURN:c->navigate(VK_RETURN);break;
            }
            return 0;
        case WM_CLOSE:
            if(c->progressOrigin)c->act(trailHome);
            else c->dismiss();
            return 0;
        case WM_SYSKEYDOWN:if(c->offline && wp==VK_F10){c->dismiss();return 0;}break;
        case WM_MOUSEWHEEL:c->act(GET_WHEEL_DELTA_WPARAM(wp)>0?prev:next);return 0;
        case WM_NCHITTEST:{
            POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            ScreenToClient(h,&pt);
            RECT rc{};GetClientRect(h,&rc);
            int edge=std::max(16,int(18*c->zoom));
            if(pt.x>=rc.right-edge && pt.y>=rc.bottom-edge)return HTBOTTOMRIGHT;
            return HTCLIENT;
        }
        case WM_SIZING:{
            auto* r=reinterpret_cast<RECT*>(lp);
            MONITORINFO mi{};mi.cbSize=sizeof(mi);
            GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi);
            float maxZ=std::min({2.4f,float(mi.rcWork.bottom-mi.rcWork.top-20)/height,float(mi.rcWork.right-mi.rcWork.left-20)/width});
            float z=std::max(float(r->right-r->left)/width,float(r->bottom-r->top)/height);
            z=std::clamp(z,0.65f,std::max(0.65f,maxZ));
            r->right=r->left+int(width*z);
            r->bottom=r->top+int(height*z);
            c->zoom=z;
            c->positionSearch();
            InvalidateRect(h,nullptr,FALSE);
            return TRUE;
        }
        case WM_EXITSIZEMOVE:{
            c->opts.panelZoom=c->zoom;
            c->saveError=!c->opts.save(c->directory/L"display.ini");
            return 0;
        }
        case WM_LBUTTONUP:
            if(c->draggingSlider){
                c->previewAdjustment(int(GET_X_LPARAM(lp)/c->zoom));
                c->finishAdjustment(true);
            }
            return 0;
        case WM_CAPTURECHANGED:case WM_CANCELMODE:
            c->finishAdjustment(false);
            break;
        case WM_MOUSELEAVE:
            c->trackingMouse=false;
            if(c->hover!=-1 || !c->hoverTrait.empty() || c->hoverSkill || c->art.hoverStep!=-1){c->art.hoverStep=-1;c->hover=-1;c->hoverTrait.clear();c->hoverSkill=false;InvalidateRect(h,nullptr,FALSE);}
            return 0;
        case WM_MOUSEMOVE:case WM_LBUTTONDOWN:{
            if(msg==WM_LBUTTONDOWN){SetFocus(h);c->cursor=-1;}
            if(msg==WM_MOUSEMOVE && !c->trackingMouse){
                TRACKMOUSEEVENT tme{sizeof(tme),TME_LEAVE,h,0};
                if(TrackMouseEvent(&tme))c->trackingMouse=true;
            }
            int x=int(GET_X_LPARAM(lp)/c->zoom),y=int(GET_Y_LPARAM(lp)/c->zoom);
            int step=c->art.stepAt(x,y);
            if(step!=c->art.hoverStep){
                c->art.hoverStep=step;InvalidateRect(h,nullptr,FALSE);
            }
            if(c->draggingSlider){
                c->previewAdjustment(x);
                return 0;
            }
            if(!c->trailView){
            if(c->tab==skills && x>=24 && x<440 && y>=187 && y<517){
                int index=c->page*perPage+(y-187)/66;
                if(index<int(c->skillIds.size()))c->previewTalent(c->skillIds[index],msg==WM_LBUTTONDOWN);
                if(msg==WM_LBUTTONDOWN)return 0;
            }
            if(c->tab==goals && c->goalsMode==1 && x>=24 && x<290 && y>=187 && y<517){
                int index=c->page*perPage+(y-187)/66;
                if(index<int(c->pins.skills.size())){
                    auto it=std::find(c->art.talentOrder.begin(),c->art.talentOrder.end(),c->pins.skills[index]);
                    if(it!=c->art.talentOrder.end()){
                        int tidx=int(it-c->art.talentOrder.begin());
                        c->previewTalent(tidx,msg==WM_LBUTTONDOWN);
                    }
                }
                if(msg==WM_LBUTTONDOWN)return 0;
            }
            if(msg==WM_LBUTTONDOWN && c->tab==routes && x>=24 && x<350 && y>=187 && y<517){
                int index=c->page*perPage+(y-187)/66;
                if(index<int(c->routeRowMap.size())){
                    size_t ridx=c->routeRowMap[index];
                    if(c->book.skillGoalLines.contains(ridx)){
                        auto wanted=c->pins.allWantedSkills();
                        auto it=std::find(wanted.begin(),wanted.end(),c->book.skillGoalLines.at(ridx));
                        if(it!=wanted.end()){c->act(selectRouteSkill,Species(it-wanted.begin()));return 0;}
                    }else if(c->book.links.contains(ridx) && (c->book.lines[ridx].starts_with(L"目标") || c->book.lines[ridx].starts_with(L"优先"))){
                        c->act(selectRouteTarget,c->book.links.at(ridx));return 0;
                    }
                }
            }
            if(msg==WM_LBUTTONDOWN && c->tab==dex && !c->selected && x>=24 && x<271 && y>=187 && y<517){
                c->filterOpen=c->sortOpen=false;
                c->selectRow(c->page*perPage+(y-187)/66);
                InvalidateRect(h,nullptr,FALSE);return 0;
            }
            if(msg==WM_MOUSEMOVE && !c->locked && (c->tab==dex || (c->tab==nearby && !c->inAdvisor()) || c->tab==goals) && !c->selected && x>=24 && x<440 && y>=187 && y<517){
                int index=c->page*perPage+(y-187)/66;
                if(index<int(c->ids.size()) && c->previewId!=c->ids[index]){
                    c->cursor=-1;c->previewId=c->ids[index];InvalidateRect(h,nullptr,FALSE);
                }
            }
            }
            int hit=-1;
            for(int i=0;i<int(c->hits.size());++i){
                auto b=c->hits[i].rect;
                if(x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h){hit=i;break;}
            }
            if(msg==WM_LBUTTONDOWN && y<63 && hit<0){
                ReleaseCapture();SendMessageW(h,WM_NCLBUTTONDOWN,HTCAPTION,0);return 0;
            }
            if(msg==WM_LBUTTONDOWN && hit>=0){
                const int action=c->hits[hit].action;
                if(c->adjusting() && (action==curveSlider || action==ringSlider)){
                    SetCapture(h);
                    c->cursor=hit;c->hover=-1;
                    c->draggingSlider=action;c->dragValue=-1;
                    c->previewAdjustment(x);
                }else c->act(action,c->hits[hit].id);
                return 0;
            }
            std::wstring overTrait;
            for(auto& [tb,tn]:c->art.traitHits){
                if(x>=tb.x && x<tb.x+tb.w && y>=tb.y && y<tb.y+tb.h){overTrait=tn;break;}
            }
            auto sb=c->art.skillHit;
            bool overSkill=!c->art.skillHitName.empty() && sb.w>0 && x>=sb.x && x<sb.x+sb.w && y>=sb.y && y<sb.y+sb.h;
            if(msg==WM_LBUTTONDOWN && overSkill){c->act(monsterSkills);return 0;}
            if(msg==WM_LBUTTONDOWN && !overTrait.empty()){
                c->searchDex(overTrait);
                c->populate();InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
                return 0;
            }
            if(hit!=c->hover || overTrait!=c->hoverTrait || overSkill!=c->hoverSkill){
                c->hover=hit;c->hoverTrait=overTrait;c->hoverSkill=overSkill;InvalidateRect(h,nullptr,FALSE);
            }
            return 0;
        }
        case WM_PAINT:{
            PAINTSTRUCT ps{};HDC dc=BeginPaint(h,&ps);
            Bitmap image(int(width*c->zoom),int(height*c->zoom));
            {Graphics g(&image);g.ScaleTransform(c->zoom,c->zoom);c->paint(g);}
            {Graphics screen(dc);screen.DrawImage(&image,0,0);}
            EndPaint(h,&ps);return 0;
        }}
        return DefWindowProcW(h,msg,wp,lp);
    }
    static LRESULT CALLBACK edit(HWND h,UINT msg,WPARAM w,LPARAM l){
        auto parent=GetParent(h);
        auto* c=reinterpret_cast<Controls*>(GetWindowLongPtrW(parent,GWLP_USERDATA));
        if(msg==WM_KEYDOWN && (w=='T' || w=='B') && c->keyHeld(VK_CONTROL))return SendMessageW(parent,msg,w,l);
        if(msg==WM_CHAR && (w==20 || w==2))return 0;
        if(msg==WM_KEYDOWN && (w==VK_RETURN || w==VK_ESCAPE || w==VK_TAB || w==VK_DOWN)){
            SetFocus(parent);
            if(w==VK_TAB || (w==VK_ESCAPE && (c->choosingOption() || !c->history.empty() || c->progressOrigin)))return SendMessageW(parent,msg,w,l);
            if(w!=VK_ESCAPE){
                for(int i=c->firstContent;i<int(c->hits.size());++i){
                    int action=c->hits[i].action;
                    if(action==focusTalent || action==focusMonster || action==trackSpot){c->focusResult(i);return 0;}
                }
                c->cursor=c->firstContent;InvalidateRect(parent,nullptr,FALSE);
            }
            return 0;
        }
        if(msg==WM_CHAR && (w==VK_RETURN || w==VK_TAB || w==VK_ESCAPE))return 0;
        return CallWindowProcW(c->editProc,h,msg,w,l);
    }
    void init(std::filesystem::path root,bool live=false){
        liveCurve=live;
        directory=root;pins.load(root/L"targets.txt");pins.loadSkills(root/L"skills.txt");opts.load(root/L"display.ini");publishFlat();publishRing();
        book.load(teamFolder().parent_path()/L"data");art.load(teamFolder().parent_path()/L"data");readMedals();
        reserveLoadError=!book.loadProfile(root,workshopRoot);
        for(auto& [id,e]:book.entries)names[id]=e.label;
        for(auto& [id,name]:pins.labels)if(id<Book::offset && pins.counts.contains(id) && book.byName.contains(name)){
            auto mapped=book.byName.at(name);
            pins.counts[mapped]=std::max(pins.counts[mapped],pins.counts.at(id));
            pins.counts.erase(id);pins.labels[mapped]=name;
        }
        std::ifstream config(root/L"route.ini");
        config>>book.preference>>book.priority;
        Species key;size_t index;
        while(config>>key>>index)if(book.entries.contains(key) && index<book.entries.at(key).recipes.size())
            book.chosen[key]=index;
        book.preference=std::clamp(book.preference,0,3);
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=workshopRoot.empty()?L"DQM4Control":L"DQM4WorkshopControl";
        wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);RegisterClassW(&wc);
        hwnd=CreateWindowExW(offline?WS_EX_APPWINDOW:WS_EX_TOOLWINDOW,wc.lpszClassName,L"DQM4 原野助手",WS_POPUP|WS_CLIPCHILDREN,0,0,width,height,nullptr,nullptr,wc.hInstance,nullptr);
        SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        search=CreateWindowExW(0,L"EDIT",nullptr,WS_CHILD|ES_AUTOHSCROLL,26,140,212,30,hwnd,nullptr,wc.hInstance,nullptr);
        SendMessageW(search,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
        SendMessageW(search,EM_SETLIMITTEXT,76,0);
        SendMessageW(search,0x1501,TRUE,reinterpret_cast<LPARAM>(L"名字、技能、特性、地点"));
        editProc=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(search,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(edit)));
    }
};
}
