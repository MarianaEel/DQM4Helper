#pragma once
#include "surface.hpp"
#include "pins.hpp"
#include <windowsx.h>
#include <array>
#include "bestiary.hpp"
namespace hud {
using namespace dqm4::v1;
struct Options {
    int mode=0, size=1, opacity=2, side=1, curvePct=100;
    bool list=true, enabled=true;
    float panelZoom=0.f; // 0 = auto (DPI), >0 = user-dragged scale (0.65..2.4)
    void load(const std::filesystem::path& file){
        Options candidate;
        std::ifstream in(file);
        if(in>>candidate.mode>>candidate.size>>candidate.opacity>>candidate.side>>candidate.list
           && unsigned(candidate.mode)<3 && unsigned(candidate.size)<3 && unsigned(candidate.opacity)<3
           && unsigned(candidate.side)<2){
            bool value;
            if(in>>value)candidate.enabled=value;
            int curve=100;
            if(in>>curve && curve>=0 && curve<=100)candidate.curvePct=curve;
            float pz=0.f;
            if(in>>pz && pz>=0.65f && pz<=2.4f)candidate.panelZoom=pz;
            *this=candidate;
        }
    }
    bool save(const std::filesystem::path& file) const {
        std::ofstream out(file);
        out<<mode<<" "<<size<<" "<<opacity<<" "<<side<<" "<<list<<" "<<enabled<<" "<<curvePct<<" "<<panelZoom<<"\n";
        out.close();return bool(out);
    }
};

struct Controls {
    static constexpr int width=856,height=616,perPage=5;
    enum {close=1,nearby,dex,skills,goals,routes,medals,settings,prev,next,mode=11,size=20,alpha=30,side=40,list=50,display,flatWorldToggle,
          reset=60,filter,detail,prefer,prioritize,chooseRecipe,inspectRecipe,trackSpot,alert,inc=70,dec,remove,wikiToggle,bulkCache,attributes,habitats,uses,moreInfo,jump,findPlace,onlyPots,cycleContainers,togglePlants,focusMedals,
          setStatus=100,setRank=110,setFamily=130,setSort=150,clearFilter=160,toggleTree=161,selectRouteTarget=162,searchSkillOwners=164,
          toggleSkillGoal=165,startBindSkill=166,finishBindSkill=167,goalsSubTab=168,removeSkillGoal=169,viewSkillRoute=170,selectRouteSkill=171,
          drillSkill=172,drillSkillBack=173,toggleRouteFocus=174,routePillPrev=175,routePillNext=176,
          monsterSkills=177,innateOwners=178,innateWish=179,setSkillSource=180,setSkillState=185,setSpotSource=188,setEffect=200,setScope=220};
    static_assert(setSkillSource+5<=setSkillState && setSkillState+3<=setSpotSource);
    static_assert(next<mode && mode+2<size && alert<inc);
    struct Hit {Box rect;int action;Species id;};
    std::vector<Hit> hits;
    std::filesystem::path directory;
    field::Pins pins;
    Options opts;
    HANDLE flatMap=nullptr;
    volatile uint32_t* flatView=nullptr;
    bool draggingCurve=false;
    static constexpr int curveX0=138,curveX1=372,curveY=485;
    ~Controls(){if(flatView)UnmapViewOfFile(const_cast<uint32_t*>(flatView));if(flatMap)CloseHandle(flatMap);}
    void publishFlat(){
        if(!flatView){
            flatMap=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(uint32_t),L"Local\\DQM4.Companion.flat.1");
            if(flatMap)flatView=static_cast<volatile uint32_t*>(MapViewOfFile(flatMap,FILE_MAP_WRITE,0,0,sizeof(uint32_t)));
        }
        if(flatView)*flatView=uint32_t(std::clamp(opts.curvePct,0,100));
    }
    void setCurveFromX(int x){
        int pct=std::clamp(int(std::lround(100.0*(x-curveX0)/(curveX1-curveX0))),0,100);
        if(pct!=opts.curvePct){
            opts.curvePct=pct;
            publishFlat();
            if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
        }
    }
    HWND hwnd=nullptr,game=nullptr;
    int tab=nearby,page=0,hover=-1;
    std::wstring stockStamp;
    bool saveError=false,offline=false;
    int returnPage=0,returnTab=dex,bindReturnPage=0,bindReturnTab=goals;
    int cursor=-1;
    Book book;
    Profiles art;
    Species previewId=0,tracked=0,infoId=0;
    int infoMode=attributes,infoPage=0;
    bool locked=false;
    void selectRow(int index){
        if(index<0 || index>=int(ids.size()))return;
        locked=!(locked && previewId==ids[index]);previewId=ids[index];cursor=-1;hover=-1;
    }
    std::vector<std::pair<Species,int>> trail;
    static std::wstring skillSearchText(std::wstring value){
        for(auto& ch:value){
            if(ch>=L'！' && ch<=L'～')ch=wchar_t(ch-0xfee0);
            if(ch>=L'a' && ch<=L'z')ch=wchar_t(ch-L'a'+L'A');
        }
        return value;
    }
    bool fits(Species id,const Entry& e)const{
        if(art.skillCtx.talents.contains(query)){
            const auto& owners=art.skillCtx.talents.at(query).owners;
            if(!owners.empty())return std::find(owners.begin(),owners.end(),id)!=owners.end();
        }
        const auto common=wide(e.label)+L" "+Book::family(e.family)+L" "+wide(e.rank)+L" "+e.notice;
        std::wistringstream words(query);
        std::vector<std::wstring> placeTerms;
        for(std::wstring term;words>>term;){
            if(term.starts_with(L"#") || term.starts_with(L"No.") || term.find_first_not_of(L"0123456789")==std::wstring::npos){
                if(term==L"#"+std::to_wstring(id-Book::offset) || term==e.number || term==L"No."+e.number ||
                   (term.size()<3 && term==std::to_wstring(id-Book::offset)))continue;
                return false;
            }
            if(common.find(term)!=std::wstring::npos || art.matches(id,term))continue;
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
        if(scan.version && !scan.actors)return L"原野已连接  ·  暂未发现容器或树根";
        if(scan.version && !scan.layout)return L"检测到物件  ·  状态暂不可读";
        std::wstring s=L"视野内  ★ "+std::to_wstring(stars)+L" 徽章";
        if(roots || flowers)s+=L"  ·  "+std::to_wstring(roots)+L" 树根  ·  "+std::to_wstring(flowers)+L" 花";
        else s+=L"  ·  "+std::to_wstring(questions)+L" 待调查";
        return s;
    }
    std::wstring scanTip() const {
        if(offline)return L"进入游戏后，自动高亮未浇水树根、花与徽章容器。";
        if(!containerFeed)return L"请回到原野，并确认已加载新版插件。";
        if(scan.version && !scan.actors)return L"靠近罐子、宝箱或生命树根与花后自动标记。";
        if(scan.version && !scan.layout)return L"已暂停标记，可继续使用左侧地点线索。";
        if(containerMode==0 && !showPlants)return L"容器与树根标记均已关闭。点击下方按钮开启。";
        if(scan.version && !scan.fixed && !scan.random)return L"奖励表未就绪，未核实的容器只显示问号。";
        if(containerMode==1 && questions)return L"待调查已隐藏。树根与花浇水后会自动消失。";
        return L"金星=小徽章，青绿=树根，樱粉=树花（浇水后隐藏）。";
    }
    int containerMode=1;
    int spotView=0, wishlistFilter=0, loadoutFilter=0;
    int& skillState(){return bindMonster?loadoutFilter:wishlistFilter;}
    static constexpr const wchar_t* effects[]={L"全部",L"回血",L"回MP",L"复活",L"解异常",L"强化",L"防护",L"攻击",L"弱化",L"控制",L"即死",L"被动"};
    static constexpr const wchar_t* scopes[]={L"全部",L"全体",L"单体",L"自身",L"随机"};
    static_assert(setSpotSource+3<=setEffect && setEffect+std::size(effects)<=setScope);
    int skillEffect=0,skillScope=0;
    struct SkillMatch {
        unsigned mask=0;
        int first=-1,count=0,sp=0;
        bool delayed=false;
    };
    std::vector<SkillMatch> skillMatches;
    // Keep ordinary skill/recipe keywords separate from conditions on a single learned move.
    struct SkillSearch {
        std::vector<std::wstring> targets,tags,words;
        std::wstring move;
        bool byMove()const{return !move.empty() || !targets.empty() || !tags.empty();}
        SkillSearch(const std::wstring& query,const Profiles& art){
            if(art.abilities.contains(query)){move=query;return;}
            static const std::map<std::wstring,std::wstring> aliases={
                {L"群奶",L"全体回血"},{L"群疗",L"全体回血"},{L"群攻",L"全体攻击"},{L"单奶",L"单体回血"},
                {L"回HP",L"回血"},{L"恢复生命",L"回血"},{L"加血",L"回血"},{L"治疗",L"回血"},{L"奶",L"回血"},{L"补血",L"回血"},
                {L"恢复HP",L"回血"},{L"回复HP",L"回血"},{L"HP恢复",L"回血"},{L"HP回复",L"回血"},
                {L"回蓝",L"回MP"},{L"恢复MP",L"回MP"},{L"回复MP",L"回MP"},{L"MP恢复",L"回MP"},
                {L"解除中毒",L"解毒"},{L"伤害",L"攻击"},{L"解除异常",L"解异常"},{L"净化",L"解异常"},{L"睡眠",L"沉睡"}
            };
            std::wistringstream input(query);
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
        if(!constrained && moveWords.empty())return true;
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
            // Steps are in SP order. Prefer a move that takes effect this turn.
            bool delayed=a.tags.contains(L"下回合");
            if(match.first<0 || (match.delayed && !delayed)){
                match.first=i;match.sp=step.sp;match.delayed=delayed;
            }
        }
        return match.count>0;
    }
    std::wstring skillMatchLine(int index)const{
        const auto& match=skillMatches[index];
        const auto& step=art.talentInfo.at(art.talentOrder[index]).steps[match.first];
        const auto& a=art.abilities.at(step.effect);
        auto line=std::to_wstring(step.sp)+L" SP  "+step.effect;
        if(!a.cost.empty())line+=L"  ·  "+a.cost;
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
    int view=0,rankFilter=0,familyFilter=0,sortMode=0,skillFilter=0,previewSkill=0,goalsMode=0,routeSkillIdx=-1,routePillOffset=0;
    bool filterOpen=false,treeView=true,hoverSkill=false,routeFocusOnly=false;
    std::wstring hoverTrait;
    std::vector<std::wstring> skillDrillStack;
    std::vector<size_t> routeRowMap;
    int activeDexFilters() const { return (view!=0)+(rankFilter!=0)+(familyFilter!=0)+(sortMode!=0); }
    Species selected=0,routeTarget=0,bindMonster=0;
    std::wstring query,spotQuery,skillQuery;
    std::vector<int> skillIds;
    int searchTab=0;
    bool skillLocked=false;
    void previewTalent(int index,bool click){
        if(click){
            skillLocked=filterOpen || !skillLocked || previewSkill!=index;
            previewSkill=index;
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
    std::shared_ptr<const Snapshot> frozen;
    std::vector<Species> ids;
    std::map<Species,std::string> names;
    float zoom=1;
    bool opened() const { return hwnd && IsWindowVisible(hwnd) && !IsIconic(hwnd); }
    void populate(){
        art.hoverStep=-1;
        int previousSkill=previewSkill;
        ids.clear();sourceCounts.fill(0);stateCounts.fill(0);
        Snapshot empty{};
        const auto& snap=frozen?*frozen:empty;
        book.refresh(snap,pins,&art.skillCtx);
        if(search){
            const bool searchable=(tab==dex || tab==medals || tab==skills) && !selected;
            if(searchable && searchTab!=tab){
                restoringQuery=true;searchTab=tab;
                const auto& curQ=tab==medals?spotQuery:tab==skills?skillQuery:query;
                SetWindowTextW(search,curQ.c_str());
                const wchar_t* cue=tab==medals?L"搜索地点、容器   Ctrl+F":tab==skills?L"搜技能或效果，如全体回血":L"名字、技能、特性、地点";
                SendMessageW(search,0x1501,TRUE,reinterpret_cast<LPARAM>(cue));
                restoringQuery=false;
            }
            ShowWindow(search,searchable?SW_SHOWNOACTIVATE:SW_HIDE);
            if(!searchable)SetFocus(hwnd);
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
                    if(!query.empty() && !fits(id,e))continue;
                    ids.push_back(id);
                }
                if(sortMode>0 && sortMode<=6){
                    int statIdx=sortMode-1;
                    std::stable_sort(ids.begin(),ids.end(),[&](Species a,Species b){
                        int va=art.profiles.contains(a)?art.profiles.at(a).cap[statIdx]:0;
                        int vb=art.profiles.contains(b)?art.profiles.at(b).cap[statIdx]:0;
                        return va!=vb?va>vb:a<b;
                    });
                }
            }
        }else if(tab==skills){
            skillIds.clear();
            auto normalized=skillSearchText(skillQuery);
            const SkillSearch terms(normalized,art);
            skillMatches.assign(art.talentOrder.size(),SkillMatch{});
            for(int i=0;i<int(art.talentOrder.size());++i){
                const auto& tn=art.talentOrder[i];
                const auto& ti=art.talentInfo.at(tn);
                const auto& node=art.skillCtx.talents.at(tn);
                if(!matchSkill(ti,terms,skillMatches[i]))continue;
                const int source=node.kind==SkillNode::random?2:node.kind==SkillNode::reward?4:
                    !node.inputs.empty()?3:!ti.owners.empty()?1:0;
                const int state=(bindMonster?pins.hasMonsterSkill(bindMonster,tn):pins.hasSkill(tn))?1:2;
                bool matchState=!skillState() || skillState()==state;
                bool matchSource=!skillFilter || skillFilter==source;
                if(matchState){++sourceCounts[0];if(source)++sourceCounts[source];}
                if(matchSource){++stateCounts[0];++stateCounts[state];}
                if(!matchSource || !matchState)continue;
                skillIds.push_back(i);
            }
            if(skillEffect || skillScope || terms.byMove()){
                std::stable_sort(skillIds.begin(),skillIds.end(),[&](int i,int j){
                    const auto& a=skillMatches[i];
                    const auto& b=skillMatches[j];
                    return a.delayed!=b.delayed?!a.delayed:a.sp<b.sp;
                });
            }
            if(!normalized.empty()){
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
            if(routeFocusOnly){
                auto skTargets=pins.allWantedSkills();
                if(routeSkillIdx>=0 && routeSkillIdx<int(skTargets.size())){
                    activeGroup=L"S:"+skTargets[routeSkillIdx];
                }else{
                    Species rt=routeTarget;
                    if(!rt || !pins.counts.contains(rt))rt=(book.priority && pins.counts.contains(book.priority))?book.priority:(pins.counts.empty()?0:pins.counts.begin()->first);
                    if(rt)activeGroup=L"M:"+std::to_wstring(rt);
                }
            }
            for(size_t i=0;i<book.lines.size();++i){
                if(!activeGroup.empty() && i<book.lineGroup.size() && book.lineGroup[i]!=activeGroup)continue;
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
        if(tab==nearby && frozen){
            if(offline)for(auto& [id,row]:frozen->inventory)if(row.owned.value_or(0)>0 && book.entries.contains(id)){
                ids.push_back(id);names[id]=book.entries.at(id).label;
            }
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
    void applyWindowZoom(HWND owner,bool reposition){
        HWND ref=owner && IsWindow(owner)?owner:(hwnd?hwnd:GetDesktopWindow());
        RECT r{};GetWindowRect(ref,&r);
        MONITORINFO mi{};mi.cbSize=sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(ref,MONITOR_DEFAULTTONEAREST),&mi);
        auto work=mi.rcWork;
        float dpi=float(GetDpiForWindow(ref))/96.f;
        float desired=opts.panelZoom>=0.65f?opts.panelZoom:dpi;
        zoom=std::min({desired,float(work.bottom-work.top-30)/height,
                       float(work.right-work.left-30)/width});
        zoom=std::max(.65f,zoom);
        int w=int(width*zoom),h=int(height*zoom);
        if(search)MoveWindow(search,int(61*zoom),int(149*zoom),int(197*zoom),int(21*zoom),TRUE);
        if(!hwnd)return;
        if(reposition){
            int x=std::clamp(int(r.right)-w-35,int(work.left),std::max(int(work.left),int(work.right)-w));
            int y=std::clamp(int(r.top+r.bottom-h)/2,int(work.top),std::max(int(work.top),int(work.bottom)-h));
            if(offline){x=work.left+(work.right-work.left-w)/2;y=work.top+(work.bottom-work.top-h)/2;}
            SetWindowPos(hwnd,offline?HWND_TOP:HWND_TOPMOST,x,y,w,h,SWP_SHOWWINDOW);
        }else{
            RECT cur{};GetWindowRect(hwnd,&cur);
            int cx=(cur.left+cur.right)/2,cy=(cur.top+cur.bottom)/2;
            int x=std::clamp(cx-w/2,int(work.left),std::max(int(work.left),int(work.right)-w));
            int y=std::clamp(cy-h/2,int(work.top),std::max(int(work.top),int(work.bottom)-h));
            SetWindowPos(hwnd,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
        }
    }
    void show(HWND owner,std::shared_ptr<const Snapshot> snapshot){
        cursor=-1;
        selected=0;trail.clear();infoPage=0;previewId=0;locked=false;
        game=owner;frozen=std::move(snapshot);hover=-1;page=0;
        if(!offline && !frozen && tab==nearby)tab=dex;
        populate();
        applyWindowZoom(owner,true);
        SetForegroundWindow(hwnd);SetTimer(hwnd,17,350,nullptr);
        InvalidateRect(hwnd,nullptr,FALSE);
        UpdateWindow(hwnd);
    }
    void dismiss(bool restore=true){
        KillTimer(hwnd,17);ShowWindow(hwnd,SW_HIDE);frozen.reset();
        if(restore && game && IsWindow(game))SetForegroundWindow(game);
    }
    void act(int action,Species id=0){
        art.hoverStep=-1;
        if((action>=attributes && action<=moreInfo) || action==monsterSkills){
            if(action==moreInfo)++infoPage;
            else {infoMode=action;infoPage=0;}
            hover=-1;hoverSkill=false;hoverTrait.clear();
            if(hwnd){InvalidateRect(hwnd,nullptr,FALSE);UpdateWindow(hwnd);}
            return;
        }
        if(action==findPlace){infoMode=habitats;infoPage=0;action=inspectRecipe;}
        if(action==jump && book.entries.contains(id)){
            if(selected)trail.push_back({selected,page});
            else {returnTab=tab;returnPage=page;trail.clear();}
            selected=id;tab=dex;page=0;cursor=-1;infoMode=attributes;infoPage=0;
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
        if(action>=nearby && action<=settings){tab=action;page=0;cursor=-1;selected=0;filterOpen=false;hoverTrait.clear();hoverSkill=false;trail.clear();infoPage=0;infoMode=attributes;if(action!=skills)bindMonster=0;}
        if(action!=toggleSkillGoal && action!=filter)skillLocked=false;
        if(action==filter){
            if(!filterOpen)skillLocked=false;
            filterOpen=!filterOpen;hoverTrait.clear();hoverSkill=false;cursor=-1;
            if(hwnd)SetFocus(hwnd);
        }
        if(action==toggleTree){treeView=!treeView;hoverTrait.clear();hoverSkill=false;cursor=-1;}
        if(action==selectRouteTarget && id && book.entries.contains(id)){treeView=true;routeTarget=id;routeSkillIdx=-1;skillDrillStack.clear();page=0;cursor=-1;}
        if(action==selectRouteSkill){treeView=true;routeSkillIdx=int(id);skillDrillStack.clear();page=0;cursor=-1;}
        if(action==drillSkill && id<art.talentOrder.size()){skillDrillStack.push_back(art.talentOrder[id]);cursor=-1;}
        if(action==drillSkillBack && !skillDrillStack.empty()){skillDrillStack.pop_back();cursor=-1;}
        if(action==toggleRouteFocus){routeFocusOnly=!routeFocusOnly;page=0;cursor=-1;}
        if(action==routePillPrev && routePillOffset>0){--routePillOffset;cursor=-1;}
        if(action==routePillNext){++routePillOffset;cursor=-1;}
        if(action==goalsSubTab){goalsMode=int(id);page=0;cursor=-1;previewId=0;}
        if(action==startBindSkill && id && book.entries.contains(id) && (tab==dex || tab==goals)){
            bindReturnTab=tab;bindReturnPage=page;loadoutFilter=0;
            bindMonster=id;tab=skills;page=0;cursor=-1;selected=0;filterOpen=false;hoverTrait.clear();hoverSkill=false;
        }
        if(action==finishBindSkill && bindMonster){
            tab=bindReturnTab;page=bindReturnPage;cursor=-1;filterOpen=false;
            selected=tab==dex?bindMonster:0;
            previewId=bindMonster;bindMonster=0;
        }
        if(action==toggleSkillGoal && previewSkill>=0 && previewSkill<int(art.talentOrder.size())){
            const auto& sname=art.talentOrder[previewSkill];
            if(bindMonster)pins.toggleMonsterSkill(bindMonster,sname);
            else pins.toggleSkill(sname);
            book.dirty=true;
            saveError=!pins.saveSkills(directory/L"skills.txt");
        }
        if(action==removeSkillGoal && id<pins.skills.size()){
            pins.skills.erase(pins.skills.begin()+id);
            book.dirty=true;
            saveError=!pins.saveSkills(directory/L"skills.txt");
            if(routeSkillIdx>=int(pins.allWantedSkills().size()))routeSkillIdx=-1;
        }
        if(action==viewSkillRoute && id<pins.skills.size()){
            auto wanted=pins.allWantedSkills();
            auto it=std::find(wanted.begin(),wanted.end(),pins.skills[id]);
            routeSkillIdx=it!=wanted.end()?int(it-wanted.begin()):0;
            skillDrillStack.clear();treeView=true;tab=routes;page=0;cursor=-1;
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
        if(action==innateWish && art.innateSkill.contains(id)){
            pins.toggleSkill(art.innateSkill.at(id));
            book.dirty=true;
            saveError=!pins.saveSkills(directory/L"skills.txt");
        }
        if((action==searchSkillOwners && previewSkill>=0 && previewSkill<int(art.talentOrder.size())) ||
           (action==innateOwners && art.innateSkill.contains(id))){
            std::wstring term=action==innateOwners?art.innateSkill.at(id):art.talentOrder[previewSkill];
            tab=dex;selected=0;filterOpen=false;page=0;cursor=-1;locked=false;previewId=0;
            trail.clear();bindMonster=0;
            view=rankFilter=familyFilter=sortMode=0;
            query=term;hoverTrait.clear();hoverSkill=false;
            if(search){restoringQuery=true;searchTab=dex;SetWindowTextW(search,term.c_str());restoringQuery=false;}
        }
        if(action>=setStatus && action<setStatus+5){view=action-setStatus;page=0;}
        if(action>=setRank && action<setRank+10){int r=action-setRank;rankFilter=(rankFilter==r && r!=0)?0:r;page=0;}
        if(action>=setFamily && action<setFamily+9){int f=action-setFamily;familyFilter=(familyFilter==f && f!=0)?0:f;page=0;}
        if(action>=setSort && action<setSort+7){sortMode=action-setSort;page=0;}
        if(action==clearFilter){
            if(tab==skills){skillFilter=skillState()=skillEffect=skillScope=0;previewSkill=-1;}
            else if(tab==medals){spotView=0;potsOnly=false;}
            else if(tab==dex)view=rankFilter=familyFilter=sortMode=0;
            page=0;
        }
        if(action==onlyPots){potsOnly=!potsOnly;page=0;}
        if(tab==medals && action>=setSpotSource && action<setSpotSource+3){spotView=action-setSpotSource;page=0;}
        if(action==trackSpot)filterOpen=false;
        if(action==trackSpot || action==alert || action==cycleContainers || action==togglePlants || action==focusMedals){
            if(action==focusMedals){medalFocus=!medalFocus;if(medalFocus)notifyMedals=true;}
            else if(action==togglePlants)showPlants=!showPlants;
            else if(action==cycleContainers)containerMode=(containerMode+1)%3;
            else if(action==alert){notifyMedals=!notifyMedals;if(!notifyMedals)medalFocus=false;}
            else if(id && id<=std::size(spots))tracked=tracked==id?0:id;
            std::ofstream out(directory/L"medals.ini");out<<tracked<<" "<<notifyMedals<<" "<<containerMode<<" "<<showPlants;out.close();saveError=!out;
        }
        if(action==detail || action==inspectRecipe){
            filterOpen=false;
            if(id){
                returnTab=tab;returnPage=page;tab=dex;selected=id;page=0;trail.clear();
                if(book.entries.at(id).recipes.empty())infoMode=habitats;
            }else if(!trail.empty()){
                selected=trail.back().first;page=trail.back().second;trail.pop_back();infoMode=uses;
            }else{tab=returnTab;page=returnPage;selected=0;}
            cursor=-1;
        }
        if(action==chooseRecipe && selected && id<book.entries.at(selected).recipes.size()){
            if(book.chosen.contains(selected) && book.chosen.at(selected)==id)book.chosen.erase(selected);
            else book.chosen[selected]=id;
            preferences();
        }
        if(action==prefer){book.preference=(book.preference+1)%4;preferences();}
        if(action==prioritize){book.priority=book.priority==id?0:id;preferences();}
        if(action==prev)--page;
        if(action==next)++page;
        if(action>=inc && action<=remove && id){
            if(action==remove){pins.counts.erase(id);pins.monsterSkills.erase(id);}
            else if(action==dec)pins.edit(id,-1);
            else if(!pins.counts.contains(id)){
                pins.counts[id]=std::clamp((frozen?frozen->lookup(id).owned.value_or(0):0)+1,1,999);
                if(names.contains(id))pins.labels[id]=names[id];
            }else pins.edit(id,1);
            book.dirty=true;
            if(!pins.counts.contains(book.priority) && book.priority){book.priority=0;preferences();}
            saveError=!pins.save(directory/L"targets.txt") || !pins.saveSkills(directory/L"skills.txt");
        } else if(action>=mode && action<=reset){
            bool resized=false;
            if(action==reset){opts={};resized=true;}
            else if(action==flatWorldToggle)opts.curvePct=opts.curvePct==0?100:0;
            else if(action==display)opts.enabled=!opts.enabled;
            else if(action==list)opts.list=!opts.list;
            else if(action>=side)opts.side=action-side;
            else if(action>=alpha)opts.opacity=action-alpha;
            else if(action>=size)opts.size=action-size;
            else opts.mode=action-mode;
            publishFlat();
            if(resized && opened())applyWindowZoom(game,false);
            saveError=!opts.save(directory/L"display.ini");
        }
        if(action==prev || action==next || action==filter || (action>=nearby && action<=settings)){previewId=0;locked=false;}
        if(action==inc || action==dec || action==remove)previewId=id;
        populate();hover=-1;
        if(hwnd){InvalidateRect(hwnd,nullptr,FALSE);UpdateWindow(hwnd);}
    }
    void navigate(WORD key){

        if(key==VK_PRIOR || key==VK_NEXT){
            act(nearby+(tab-nearby+(key==VK_NEXT?1:6))%7);
            return;
        }
        constexpr int first=8;
        const int end=int(hits.size());
        if(end<=first)return;
        hover=-1;locked=false;
        bool initial=cursor<first || cursor>=end;
        if(initial)cursor=first;
        auto row=[&](int index){return hits[index].rect.y;};
        if(!initial){
            if(key==VK_RETURN){
                const auto hit=hits[cursor];
                act(hit.action,hit.id);
                return;
            }
            if(key==VK_LEFT || key==VK_RIGHT){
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
        if(cursor>=first && cursor<end && hits[cursor].id && book.entries.contains(hits[cursor].id))
            previewId=hits[cursor].id;
        if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
    }
    void paint(Graphics& g){
        configure(g);g.Clear(Color(journalInk));hits.clear();art.wanted.clear();
        art.skillHit={};art.skillHitName.clear();art.traitHits.clear();
        art.stepHits.clear();
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        SolidBrush divider{Color(edgeBlue)},accent{Color(gold)};
        if(art.banner)g.DrawImage(art.banner.get(),229,0,288,63);
        rule(g,0,63,width);
        crestIcon(g,41,31,19);
        text(g,L"原野手记",68,14,109,22,white,true);
        text(g,L"DQM4   /   COMPANION",171,22,153,11,soft,true);
        if((tab==dex && !selected) || tab==medals || tab==skills){
            bool searchFocused=search && GetFocus()==search;
            pill(g,{24,139,246,38},panelBlue,searchFocused?gold:edgeBlue);
            Pen glass{Color(searchFocused?gold:soft),1.5f};g.DrawEllipse(&glass,37,150,12,12);g.DrawLine(&glass,47,161,52,166);
        }
        auto button=[&](Box b,const std::wstring& title,int action,bool on=false,Species id=0){
            const bool focus=int(hits.size())==cursor;
            const bool over=focus || int(hits.size())==hover;
            hits.push_back({b,action,id});
            const bool mainTab=action>=nearby && action<=settings;
            const bool infoTab=(action>=attributes && action<=uses) || action==monsterSkills;
            const bool quiet=action==detail || action==inspectRecipe || action==jump || action==findPlace || action==prev || action==next;
            const bool wish=(action==inc || (action==remove && tab==dex && !selected)) && ((tab==dex && !selected) || (tab==nearby && !pins.counts.contains(id)));
            const bool pinned=wish && pins.counts.contains(id);
            DWORD ink=on?gold:over?white:soft;
            if(mainTab){
                if(on || over)pill(g,{b.x+1,b.y+2,b.w-3,b.h-5},on?gold:0xff24334a,on?0xffffe4b6:0xff4a6485);
                if(on)ink=journalInk;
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
            Font f(L"Microsoft YaHei",mainTab?15.f:14.f,on || mainTab || infoTab?FontStyleBold:FontStyleRegular,UnitPixel);
            SolidBrush brush{Color(ink)};
            StringFormat fmt;fmt.SetAlignment(StringAlignmentCenter);fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);fmt.SetTrimming(StringTrimmingEllipsisCharacter);
            g.DrawString(title.c_str(),-1,&f,RectF(REAL(b.x),REAL(b.y),REAL(b.w),REAL(b.h)),&fmt,&brush);
        };
        int known=0;
        if(frozen)for(auto& [id,row]:frozen->inventory)if(id>=Book::offset && row.owned)++known;
                SolidBrush statusDot{Color(offline || !known?soft:mint)};
        g.FillEllipse(&statusDot,518,28,7,7);
        text(g,offline?(stockStamp.empty()?L"离线    /    暂无牧场记录":stockStamp):L"库存快照    "+std::to_wstring(known)+L"  /  "+std::to_wstring(book.entries.size()),535,20,201,13,soft);

        button({707,13,128,36},offline?L"关闭    ×":L"F10   返回游戏",close);
        button({24,84,52,42},offline?L"牧场":L"附近",nearby,tab==nearby);
        button({78,84,54,42},L"图鉴",dex,tab==dex);
        button({134,84,54,42},L"技能",skills,tab==skills);
        button({190,84,72,42},L"愿望 "+std::to_wstring(pins.totalGoals()),goals,tab==goals);
        button({264,84,54,42},L"路线",routes,tab==routes);
        button({320,84,66,42},L"小徽章",medals,tab==medals);
        button({388,84,52,42},L"设置",settings,tab==settings);
        auto filterButton=[&](int used,const wchar_t* selection=L""){
            std::wstring label=used==1 && *selection?selection:L"筛选";
            if(used>1 || (used==1 && !*selection))label+=L"("+std::to_wstring(used)+L")";
            label+=L" · "+std::to_wstring(ids.size())+L"  ▾";
            button({282,139,156,38},filterOpen?L"完成筛选  ✓":label,filter,filterOpen || used>0);
        };
        auto filterFooter=[&](){
            button({480,504,116,34},L"清空筛选",clearFilter);
            button({685,504,126,34},L"完成筛选",filter,true);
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
                text(g,bindMonster?L"为"+book.name(bindMonster)+L"配招":L"愿望单",480,410,334,14,soft,true);
                const wchar_t* labels[]={L"全部",bindMonster?L"已选":L"已加入",bindMonster?L"未选":L"未加入"};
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
        int active=cursor>=8?cursor:hover;
        if(tab!=settings)for(int i=0;i<4 && page*perPage+i+1<int(ids.size());++i)
            rule(g,28,249+i*66,406,0xff243348);
        if(tab==medals){
            if(!search)text(g,spotQuery.empty()?L"搜索地点、容器   Ctrl+F":spotQuery,60,146,207,14,soft);
            if(ids.empty())text(g,L"未找到线索，请更换地点或筛选条件",25,261,405,16,soft);
            filterButton((spotView!=0)+int(potsOnly),potsOnly?L"只看罐子":spotSources[spotView]);

            for(int i=0;i<perPage && page*perPage+i<int(ids.size());++i){
                auto id=ids[page*perPage+i];int y=196+66*i;
                auto& spot=spots[id-1];
                text(g,spot.type,26,y+1,48,13,spot.fixed?gold:lilac,true);
                text(g,spot.area,78,y,251,16,white,true);
                text(g,spot.hint,78,y+24,263,13,soft);
                button({350,y+4,88,34},tracked==id?L"取消追踪":L"追踪",trackSpot,tracked==id,id);
            }
            if(filterOpen)sourcePanel();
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
                const wchar_t* modes[]={L"容器 · 关",L"容器 · 仅徽章",L"容器 · 全部"};
                button({482,389,180,37},std::wstring(modes[containerMode])+L"  ›",cycleContainers);
                button({670,389,137,37},showPlants?L"树根与花  开":L"树根与花  关",togglePlants,showPlants);
                text(g,L"怪物掉落机会",480,437,326,14,gold,true);
                text(g,L"宝箱怪、食人箱、恶魔罐、罐子怪",480,460,328,13,soft);
                button({482,492,152,40},notifyMedals?L"掉落提醒   开":L"掉落提醒   关",alert,notifyMedals);
                if(!offline)button({644,492,163,40},medalFocus?L"显示全部目标":L"只看徽章",focusMedals,medalFocus);
            }
        }else if(tab==skills){
            if(!search)text(g,skillQuery.empty()?L"搜技能或效果，如全体回血":skillQuery,60,146,207,14,soft);
            const wchar_t* stateLabel=skillState()==1?(bindMonster?L"已选":L"已加入"):(bindMonster?L"未选":L"未加入");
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
                if(rowFocus==tidx)pill(g,{23,y-8,420,60},0xff223248,skillLocked?gold:0xff56708c);
                bool hasEvo=!ti.evo.empty();
                bool starred=bindMonster?pins.hasMonsterSkill(bindMonster,tn):pins.hasSkill(tn);
                text(g,(starred?L"★ ":L"")+tn,32,y,290,16,starred?gold:white,true);
                if(skillMatches[tidx].count)text(g,skillMatchLine(tidx),32,y+25,317,13,gold);
                else text(g,hasEvo?ti.evo:(ti.summary.empty()?L"暂无说明":ti.summary),32,y+25,310,13,hasEvo?gold:soft);
                const auto& node=art.skillCtx.talents.at(tn);
                if(!ti.owners.empty() && node.kind!=SkillNode::random){
                    text(g,std::to_wstring(ti.owners.size())+L" 种怪物",354,y+12,82,13,mint,true);
                }else{
                    pill(g,{356,y+8,74,26},0xff2c2920,gold);
                    text(g,node.sourceLabel(),363,y+13,64,12,gold,true);
                }
            }
        }else if(tab==dex || tab==routes){
            static const wchar_t* filters[]={L"全部",L"未收集",L"持有",L"缺料",L"未知"};
            static const wchar_t* prefs[]={L"均衡",L"少配种",L"少招募",L"优先驯服"};
            if(tab==routes){
                bool hasAnyGoal=!pins.counts.empty() || !pins.allWantedSkills().empty();
                button({24,138,118,34},std::wstring(L"偏好·")+prefs[book.preference]+L" ›",prefer,false);
                if(hasAnyGoal){
                    button({148,138,84,34},routeFocusOnly?L"仅当前 ✓":L"全部路线",toggleRouteFocus,routeFocusOnly);
                    button({362,138,76,34},treeView?L"看资料":L"合成树",toggleTree,treeView);
                    text(g,book.nextAction.empty()?L"参考牧场记录":book.nextAction,238,146,120,12,book.nextAction.empty()?soft:gold,true);
                }else{
                    text(g,L"按库存估算，等级和血统请在游戏确认",150,145,288,13,soft);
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
                if(!search)text(g,L"名字、技能、特性、地点",60,146,207,14,soft);
                filterButton(activeDexFilters());
            }
            Species rowFocus=0;
            if(tab==dex && !selected && page*perPage<int(ids.size())){
                int end=std::min(int(ids.size()),page*perPage+perPage);
                for(int j=page*perPage;j<end;++j)if(ids[j]==previewId){rowFocus=previewId;break;}
                if(!rowFocus)rowFocus=ids[page*perPage];
            }
            if(ids.empty()){
                auto hint=tab==routes?L"先在图鉴中把想要的怪物加入愿望单":selected?L"没有已收录的配方，请看右侧获取地点":L"没有符合条件的怪物";
                text(g,hint,42,267,395,16,soft);
            }
            for(int i=0;i<perPage && page*perPage+i<int(ids.size());++i){
                int index=page*perPage+i,y=196+66*i;
                auto id=ids[index];
                if(tab==routes){
                    size_t ridx=routeRowMap[index];
                    auto& line=book.lines[ridx];
                    bool link=book.links.contains(ridx);
                    bool isSkillGoal=book.skillGoalLines.contains(ridx);
                    bool isGoal=line.starts_with(L"目标") || line.starts_with(L"优先") || isSkillGoal;
                    if(isGoal)pill(g,{23,y-6,420,56},isSkillGoal?0xff183238:0xff1b2b40,isSkillGoal?0xff3c7a78:0xff3b5878);
                    auto color=isGoal || line.starts_with(L"亲代已齐") || line.starts_with(L"牧场已有")?mint:
                        line.starts_with(L"去驯服") || line.starts_with(L"还") || line.starts_with(L"请查看牧场") || line.starts_with(L"推荐亲代")?gold:white;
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
                        size_t split=hasBtn?21:27;
                        text(g,line.substr(0,split),26,y+3,hasBtn?321:412,14,color,true);
                        if(book.tips.contains(ridx))text(g,book.tips.at(ridx),26,y+25,hasBtn?321:412,13,book.tips.at(ridx).find(L"可继承")!=std::wstring::npos || book.tips.at(ridx).find(L"配招")!=std::wstring::npos?mint:soft);
                        else if(line.size()>split)text(g,line.substr(split),26,y+24,hasBtn?321:412,14,color);
                    }
                    if(isSkillGoal){
                        auto wanted=pins.allWantedSkills();
                        auto it=std::find(wanted.begin(),wanted.end(),book.skillGoalLines.at(ridx));
                        int si=it!=wanted.end()?int(it-wanted.begin()):0;
                        button({354,y+4,84,34},L"看技能树",selectRouteSkill,routeSkillIdx==si && treeView,Species(si));
                    }else if(link){
                        bool hasTip=book.tips.contains(ridx);
                        button({354,y+4,84,34},hasTip?L"看来源":L"查配方",hasTip?findPlace:inspectRecipe,false,book.links.at(ridx));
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
                        text(g,status,26,y+23,319,13,status.starts_with(L"亲代已齐")?mint:gold);
                    }
                    button({354,y+(label.size()>21?21:4),84,label.size()>21?28:34},fixed?L"取消固定":L"固定",chooseRecipe,fixed,Species(index));
                }else{
                    auto& e=book.entries.at(id);
                    auto st=frozen?frozen->lookup(id):Stock{};
                    auto state=st.owned?L"持有 "+std::to_wstring(*st.owned):L"库存未知";
                    if(st.record==Record::unseen || st.record==Record::seen)state=L"未收集";
                    if(rowFocus==id){
                        pill(g,{23,y-8,420,60},0xff223248,locked?gold:0xff56708c);
                        Pen ring{Color(gold),1.4f};g.DrawEllipse(&ring,31,y-4,52,52);
                    }
                    art.icon(g,id,34,y-1,46);
                    if(locked && previewId==id)spark(g,78,y+38,8,gold);
                    text(g,wide(e.label),91,y-6,183,15,white,true);
                    auto innate=art.innateSkill.find(id);
                    spark(g,97,y+23,4,mint);
                    text(g,innate==art.innateSkill.end()?L"技能未知":innate->second,107,y+14,163,13,mint,true);
                    text(g,wide(e.rank)+L"   "+Book::family(e.family)+L"   ·   "+state,91,y+33,181,12,soft);
                    button({274,y+4,74,34},e.recipes.empty()?L"来源":L"配方 "+std::to_wstring(e.recipes.size()),detail,false,id);
                    bool pinned=pins.counts.contains(id);
                    button({354,y+4,84,34},pinned?L"移出愿望单":L"加入愿望单",pinned?remove:inc,pinned,id);
                }
            }
        }else if(tab==settings){
            auto segment=[&](int y,const wchar_t* title,int base,int active,std::vector<std::wstring> labels){
                text(g,title,25,y+7,102,14,white,true);
                int step=311/int(labels.size());
                for(int i=0;i<int(labels.size());++i)button({133+i*step,y,step-7,36},labels[i],base+i,i==active);
            };
            segment(151,L"怪物标签",mode,opts.mode,{L"智能高亮",L"只看需要",L"全部详情"});
            segment(207,L"标签大小",size,opts.size,{L"小",L"标准",L"大"});
            segment(263,L"不透明度",alpha,opts.opacity,{L"65%",L"85%",L"100%"});
            segment(319,L"清单位置",side,opts.side,{L"左侧",L"右侧"});
            text(g,L"屏幕愿望清单",25,382,190,14,white,true);
            button({335,375,103,36},opts.list?L"已开启":L"已关闭",list,opts.list);
            text(g,L"原野悬浮提示",25,428,190,14,white,true);
            button({335,421,103,36},opts.enabled?L"已开启":L"已关闭",display,opts.enabled);
            text(g,L"地面曲率",25,475,102,14,white,true);
            {
                int trackW=curveX1-curveX0;
                int fillW=trackW*std::clamp(opts.curvePct,0,100)/100;
                pill(g,{curveX0,curveY-3,trackW,6},panelBlue,edgeBlue);
                if(fillW>0){SolidBrush fb{Color(gold)};g.FillRectangle(&fb,curveX0+1,curveY-2,std::max(2,fillW-1),4);}
                int kx=curveX0+fillW;
                SolidBrush kb{Color(draggingCurve?white:gold)};
                Pen kp{Color(journalInk),2.f};
                g.FillEllipse(&kb,kx-8,curveY-8,16,16);
                g.DrawEllipse(&kp,kx-8,curveY-8,16,16);
                std::wstring pctText=opts.curvePct==100?L"默认":std::to_wstring(opts.curvePct)+L"%";
                text(g,pctText,384,475,58,14,opts.curvePct<100?gold:soft,true);
            }
            button({26,516,114,34},L"恢复默认",reset);
            text(g,L"可拖动窗口右下角缩放面板",154,522,290,14,soft);
        }else{
            if(tab==goals){
                button({24,138,128,34},L"怪物目标 "+std::to_wstring(pins.counts.size()),goalsSubTab,goalsMode==0,0);
                button({160,138,128,34},L"技能目标 "+std::to_wstring(pins.skills.size()),goalsSubTab,goalsMode==1,1);
                text(g,goalsMode==0?L"点「配招」挑选技能":L"点击「查路线」展开技能树",298,146,144,12,soft);
            }else{
                text(g,offline?L"上次同步时持有的物种   ·   仅显示已确认数量":L"打开时的原野快照   ·   添加即多收集 1 只",25,147,420,14,soft);
            }
            if(ids.empty()){
                text(g,tab==nearby?(offline?L"暂无持有记录":L"附近没有可显示的怪物"):(goalsMode==1?L"还没选好想学的技能":L"还没选好想要的怪物"),60,259,370,19,white,true);
                text(g,tab==nearby?(offline?L"连接助手并进入原野后会自动同步。":L"返回原野靠近怪物后，再打开面板。"):(goalsMode==1?L"在「技能」页选择技能，点「加入愿望单」。":L"在「图鉴」中选择怪物，点「加入愿望单」。"),60,303,380,15,soft);
            }
            if(tab==goals && goalsMode==1){
                for(int i=0;i<perPage && page*perPage+i<int(pins.skills.size());++i){
                    int sidx=page*perPage+i,y=196+66*i;
                    const auto& tn=pins.skills[sidx];
                    bool hasInfo=art.talentInfo.contains(tn);
                    bool focused=previewSkill>=0 && previewSkill<int(art.talentOrder.size()) && art.talentOrder[previewSkill]==tn;
                    if(focused)pill(g,{23,y-8,420,60},0xff223248,skillLocked?gold:0xff56708c);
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
                        if(listFocus==id)pill(g,{23,y-8,420,60},0xff223248,0xff56708c);
                        art.icon(g,id,32,y,43);
                    }
                    int left=portrait?82:26;
                    if(tab==goals){
                        int bcnt=pins.monsterSkills.contains(id)?int(pins.monsterSkills.at(id).size()):0;
                        int room=180-left;
                        text(g,name,left,y-1,room,name.size()*15>size_t(room)?13:15,white,true);
                        button({184,y-3,46,26},book.priority==id?L"优先✓":L"优先",prioritize,book.priority==id,id);
                        button({234,y-3,58,26},bcnt?L"配招"+std::to_wstring(bcnt):L"配招",startBindSkill,bcnt>0,id);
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
                        text(g,desc,left,y+27,436-left,12,bcnt?mint:gold);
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
        if(tab!=medals){
            Species showId=selected;
            if(!showId && !locked && active>=8 && active<int(hits.size()) && book.entries.contains(hits[active].id))showId=hits[active].id;
            if(!showId && previewId && std::find(ids.begin(),ids.end(),previewId)!=ids.end())showId=previewId;
            if(!showId && int(ids.size())>page*perPage)showId=ids[page*perPage];
            if(!showId && tab==routes && !book.links.empty()){
                auto link=book.links.lower_bound(size_t(page*perPage));
                showId=(link==book.links.end()?book.links.begin():link)->second;
            }
            if(tab==skills && filterOpen)sourcePanel();
            else if(tab==skills || (tab==goals && goalsMode==1)){
                Profiles::backdrop(g,0xff265359);
                if(bindMonster && book.entries.contains(bindMonster)){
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
                    int yoff=bindMonster?50:0;
                    const auto& node=art.skillCtx.talents.at(tn);
                    bool chance=node.kind==SkillNode::random;
                    text(g,node.sourceLabel()+(ti.owners.empty()?L"":L"   ·   "+std::to_wstring(ti.owners.size())+L" 种怪物"),480,98+yoff,225,13,ti.owners.empty()?gold:mint,true);
                    if(tab==skills){
                        bool pinned=bindMonster?pins.hasMonsterSkill(bindMonster,tn):pins.hasSkill(tn);
                        bool full=bindMonster && !pinned && pins.monsterSkills.contains(bindMonster) && pins.monsterSkills.at(bindMonster).size()>=3;
                        if(full)text(g,L"已选满 3 项",721,100+yoff,96,13,gold,true);
                        else{
                            std::wstring btnText=bindMonster?(pinned?L"取消选用":L"选用技能"):(pinned?L"移出愿望单":L"加入愿望单");
                            button({712,94+yoff,104,32},btnText,toggleSkillGoal,pinned);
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
                        text(g,node.inputs.empty()?L"获取提示":L"配种提示",480,426,225,13,mint,true);
                        text(g,node.kind==SkillNode::reward?L"请在游戏里确认是否已经获得这项奖励。":
                            node.inputs.empty()?L"暂未核实获取途径。":L"加入愿望单后，可在「路线」中查看合成步骤。",480,456,334,13,soft);
                    }else{
                        text(g,chance?L"有机会获得该技能的怪物":L"持有该技能的怪物",480,426,225,13,mint,true);
                        Snapshot empty{};const auto& snap=frozen?*frozen:empty;
                        auto sorted=book.sortedSkillOwners(ti.owners,snap);
                        int nshow=std::min(int(sorted.size()),4);
                        for(int i=0;i<nshow;++i){
                            Species oid=sorted[i];
                            bool own=!chance && snap.lookup(oid).owned.value_or(0)>0;
                            button({480+(i%2)*170,454+(i/2)*38,162,32},(own?L"● ":L"")+book.name(oid),jump,false,oid);
                        }
                        if(ti.owners.size()>4)button({712,422,104,26},L"全部 "+std::to_wstring(ti.owners.size())+L" 种 ›",searchSkillOwners);
                    }
                }else{
                    text(g,tab==goals?L"还没有技能目标":L"没有匹配的技能",480,188,325,19,white,true);
                    if(tab==goals)text(g,L"在「技能」页选择技能，再加入愿望单。",480,228,328,14,soft);
                    else{
                        text(g,L"换个关键词，或调整左侧的筛选条件。",480,228,328,14,soft);
                        if(skillFilter || skillState() || skillEffect || skillScope)button({480,276,116,34},L"清空筛选",clearFilter);
                    }
                }
            }else if(tab==dex && !selected && filterOpen){
                Profiles::backdrop(g);
                text(g,L"图鉴筛选与排序",480,104,220,20,white,true);
                text(g,L"符合条件  "+std::to_wstring(ids.size())+L" / "+std::to_wstring(book.entries.size())+L" 种  ·  点击左侧怪物查看详情",480,138,340,13,gold);
                static const wchar_t* filters[]={L"全部",L"未收集",L"持有",L"缺料",L"未知"};
                static const wchar_t* rankLabels[]={L"全部",L"G",L"F",L"E",L"D",L"C",L"B",L"A",L"S",L"X"};
                static const wchar_t* famLabels[]={L"全部",L"史莱姆",L"龙",L"自然",L"魔兽",L"物质",L"恶魔",L"不死",L"？？？"};
                static const wchar_t* sortLabels[]={L"图鉴号",L"HP",L"MP",L"攻击",L"防御",L"速度",L"智慧"};
                text(g,L"收集状态",480,180,90,13,soft,true);
                for(int k=0;k<5;++k)button({480+k*67,202,63,28},filters[k],setStatus+k,view==k);
                text(g,L"阶级",480,242,90,13,soft,true);
                for(int k=0;k<10;++k)button({480+(k%5)*67,264+(k/5)*33,63,28},rankLabels[k],setRank+k,rankFilter==k);
                text(g,L"系别",480,338,90,13,soft,true);
                for(int k=0;k<9;++k)button({480+(k%5)*67,360+(k/5)*33,63,28},famLabels[k],setFamily+k,familyFilter==k);
                text(g,L"排序",480,434,90,13,soft,true);
                for(int k=0;k<7;++k){
                    int x=k==0?480:547+(k-1)*44,w=k==0?63:41;
                    button({x,456,w,28},sortLabels[k],setSort+k,sortMode==k);
                }
                filterFooter();
            }else if(tab==routes && treeView && (!pins.counts.empty() || !pins.allWantedSkills().empty())){
                Profiles::backdrop(g,0xff274863);
                std::vector<Species> targets;
                for(auto& [pid,_]:pins.counts)if(book.entries.contains(pid))targets.push_back(pid);
                auto skillTargets=pins.allWantedSkills();
                if(targets.empty() && !skillTargets.empty() && routeSkillIdx<0)routeSkillIdx=0;
                if(routeSkillIdx>=int(skillTargets.size()))routeSkillIdx=skillTargets.empty()?-1:0;
                Species rootId=0;
                if(routeSkillIdx<0){
                    if(routeTarget && std::find(targets.begin(),targets.end(),routeTarget)!=targets.end())rootId=routeTarget;
                    else if(book.priority && std::find(targets.begin(),targets.end(),book.priority)!=targets.end())rootId=book.priority;
                    else if(!targets.empty())rootId=targets.front();
                }
                bool showSkillTree=routeSkillIdx>=0 && routeSkillIdx<int(skillTargets.size());
                text(g,showSkillTree?L"技能合成树":L"配种树预览",480,96,150,20,white,true);
                if(showSkillTree && !skillDrillStack.empty())
                    button({726,93,90,28},L"← 上级",drillSkillBack);
                struct PillItem { bool isSkill; Species id; int sidx; std::wstring label; };
                std::vector<PillItem> pills;
                for(auto pid:targets)pills.push_back({false,pid,-1,book.name(pid)});
                for(int k=0;k<int(skillTargets.size());++k)pills.push_back({true,0,k,skillTargets[k]});
                if(pills.size()>1){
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
                    text(g,L"点击任意节点查看配方与获取地点",480,128,320,13,soft);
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
                    auto drawSkillNode=[&](Box nb,const std::wstring& sname,bool isRoot){
                        Species owner=0;bool owned=false,hasSub=false,chance=false;
                        if(art.skillCtx.talents.contains(sname)){
                            const auto& nd=art.skillCtx.talents.at(sname);
                            hasSub=!nd.inputs.empty();
                            owner=book.bestSkillOwner(nd.owners,snap);
                            chance=nd.kind==SkillNode::random;
                            owned=!chance && owner && snap.lookup(owner).owned.value_or(0)>0;
                        }
                        DWORD col=owned?mint:hasSub?skyBlue:gold;
                        bool over=int(hits.size())==hover;
                        if(!isRoot && hasSub){
                            int ti=findTalentIdx(sname);
                            if(ti>=0)hits.push_back({nb,drillSkill,Species(ti)});
                        }else if(owner){
                            hits.push_back({nb,jump,owner});
                        }
                        pill(g,nb,over?0xff2e425c:0xff162133,over?white:col);
                        SolidBrush dot{Color(col)};g.FillEllipse(&dot,nb.x+8,nb.y+nb.h/2-3,6,6);
                        text(g,sname,nb.x+18,nb.y+(nb.h-14)/2-1,nb.w-22,nb.w<95?11:13,white,isRoot);
                        if(!hasSub && !owner && !isRoot && art.skillCtx.talents.contains(sname)){
                            text(g,art.skillCtx.talents.at(sname).sourceLabel(),nb.x+4,nb.y+nb.h+3,nb.w-4,11,gold);
                        }else if(!hasSub && owner && !isRoot){
                            text(g,book.name(owner)+(chance?L"（随机）":L""),nb.x+4,nb.y+nb.h+3,nb.w-4,11,owned?mint:gold);
                        }else if(!isRoot && hasSub){
                            text(g,L"点此展开 ›",nb.x+4,nb.y+nb.h+3,nb.w-4,10,skyBlue);
                        }
                    };
                    Box rbox{546,166,200,36};
                    drawSkillNode(rbox,rootSkill,true);
                    if(art.skillCtx.talents.contains(rootSkill)){
                        const auto& n0=art.skillCtx.talents.at(rootSkill);
                        if(!n0.requirement.empty())text(g,n0.requirement,480,210,334,12,gold);
                        if(n0.inputs.empty() && !n0.owners.empty()){
                            auto owner=book.bestSkillOwner(n0.owners,snap);
                            text(g,(n0.kind==SkillNode::random?L"可能持有这项技能的怪物  ":L"推荐亲代  ")+book.name(owner),480,248,334,13,soft);
                        }
                        const auto& inputs=book.chosenInputs(n0);
                        int cnt=std::min(int(inputs.size()),2);
                        for(int i=0;i<cnt;++i){
                            Box nb{cnt==1?556:(474+i*182),254,164,34};
                            connect(646,202,nb.x+nb.w/2,nb.y);
                            drawSkillNode(nb,inputs[i],false);
                            if(art.skillCtx.talents.contains(inputs[i])){
                                const auto& n1=art.skillCtx.talents.at(inputs[i]);
                                const auto& sub=book.chosenInputs(n1);
                                int c2=std::min(int(sub.size()),2);
                                for(int j=0;j<c2;++j){
                                    Box sb{c2==1?(nb.x+12):(nb.x+j*84),346,c2==1?140:80,32};
                                    connect(nb.x+nb.w/2,nb.y+nb.h,sb.x+sb.w/2,sb.y);
                                    drawSkillNode(sb,sub[j],false);
                                }
                            }
                        }
                        if(n0.optionalPair())
                            text(g,n0.kind==SkillNode::requiredPair?L"必须有全体恢复，另一项可选ＨＰ恢复或异常解除":L"任选两项点满即可。上方优先推荐牧场已有的组合。",480,432,334,12,soft);
                    }
                    SolidBrush dm{Color(mint)},dg{Color(gold)},ds{Color(skyBlue)};
                    g.FillEllipse(&dm,480,523,7,7);text(g,L"牧场已有",492,518,86,12,soft);
                    g.FillEllipse(&dg,586,523,7,7);text(g,L"待获取",598,518,74,12,soft);
                    g.FillEllipse(&ds,680,523,7,7);text(g,L"需先合成",692,518,64,12,soft);
                }else{
                    auto pickRec=[&](Species id)->const Recipe*{
                        if(!book.entries.contains(id))return nullptr;
                        auto& recs=book.entries.at(id).recipes;
                        if(recs.empty())return nullptr;
                        size_t idx=book.chosen.contains(id)?book.chosen.at(id):0;
                        return &recs[std::min(idx,recs.size()-1)];
                    };
                    auto nodeColor=[&](Species id)->DWORD{
                        if(!id)return skyBlue;
                        auto st=frozen?frozen->lookup(id):Stock{};
                        if(st.owned.value_or(0)>0)return mint;
                        if(st.record==Record::unseen || st.record==Record::seen)return lilac;
                        return gold;
                    };
                    auto drawNode=[&](Box nb,const std::wstring& label,Species id,const std::wstring& note={}){
                        DWORD col=nodeColor(id);
                        bool over=int(hits.size())==hover;
                        if(id)hits.push_back({nb,jump,id});
                        pill(g,nb,over?0xff2e425c:0xff162133,over?white:col);
                        SolidBrush dot{Color(col)};g.FillEllipse(&dot,nb.x+8,nb.y+nb.h/2-3,6,6);
                        text(g,label,nb.x+18,nb.y+(nb.h-14)/2-1,nb.w-22,nb.w<95?11:13,white,id==rootId);
                        std::wstring syn=note;
                        if(syn.empty() && id && book.synergyNotes.contains(id))syn=L"★ "+book.synergyNotes.at(id);
                        if(!syn.empty())text(g,syn,nb.x+2,nb.y+nb.h+2,nb.w+8,11,mint);
                    };
                    if(rootId){
                        Box rbox{556,166,180,36};
                        drawNode(rbox,book.name(rootId),rootId);
                        if(const Recipe* r0=pickRec(rootId)){
                            struct Child { Species id; std::wstring label,note; };
                            auto makeFam=[&](const std::string& f)->Child{
                                if(book.familySkillPick.contains(f)){
                                    auto [rid,rsk]=book.familySkillPick.at(f);
                                    return {rid,Book::family(f)+L"·"+book.name(rid),L"推:"+rsk};
                                }
                                return {0,Book::family(f),L""};
                            };
                            std::vector<Child> l1;
                            if(!r0->parents.empty()){
                                for(auto p:r0->parents)l1.push_back({p,book.name(p),L""});
                            }else{
                                if(!r0->a.empty())l1.push_back(makeFam(r0->a));
                                if(!r0->b.empty())l1.push_back(makeFam(r0->b));
                                else if(!r0->rank.empty())l1.push_back({0,wide(r0->rank)+L" 级任意",L""});
                            }
                            if(l1.size()==4){
                                for(int i=0;i<4;++i){
                                    Box nb{470+i*90,254,84,34};
                                    connect(646,202,nb.x+nb.w/2,nb.y);
                                    drawNode(nb,l1[i].label,l1[i].id,l1[i].note);
                                }
                                text(g,L"四祖特殊配种：四只祖辈两两组合后再合出目标",480,322,340,13,gold);
                            }else if(!l1.empty()){
                                int cnt=int(l1.size());
                                for(int i=0;i<cnt && i<2;++i){
                                    Box nb{cnt==1?556:(474+i*182),254,164,34};
                                    connect(646,202,nb.x+nb.w/2,nb.y);
                                    drawNode(nb,l1[i].label,l1[i].id,l1[i].note);
                                    bool needChild=l1[i].id && l1[i].note.empty() && (!frozen || frozen->lookup(l1[i].id).owned.value_or(0)<=0);
                                    if(needChild){
                                        if(const Recipe* r1=pickRec(l1[i].id)){
                                            std::vector<Child> l2;
                                            if(!r1->parents.empty()){
                                                for(auto p:r1->parents)if(l2.size()<2)l2.push_back({p,book.name(p),L""});
                                            }else{
                                                if(!r1->a.empty())l2.push_back(makeFam(r1->a));
                                                if(!r1->b.empty())l2.push_back(makeFam(r1->b));
                                            }
                                            for(int j=0;j<int(l2.size());++j){
                                                Box sb{nb.x+j*84,346,80,32};
                                                connect(nb.x+nb.w/2,nb.y+nb.h,sb.x+sb.w/2,sb.y);
                                                drawNode(sb,l2[j].label,l2[j].id,l2[j].note);
                                            }
                                        }
                                    }
                                }
                            }
                        }else{
                            text(g,L"无配种配方，请直接捕捉或查看获取地点",480,235,330,14,soft);
                        }
                    }
                    SolidBrush dm{Color(mint)},dg{Color(gold)},ds{Color(skyBlue)};
                    g.FillEllipse(&dm,480,523,7,7);text(g,L"已持有",492,518,52,12,soft);
                    g.FillEllipse(&dg,552,523,7,7);text(g,L"待获取",564,518,52,12,soft);
                    g.FillEllipse(&ds,624,523,7,7);text(g,L"同系可选",636,518,70,12,soft);
                }
            }else if(tab==settings){
                Profiles::backdrop(g);
                text(g,L"原野预览",480,111,260,19,white,true);
                text(g,opts.enabled?L"模拟数据   /   按当前设置预览":L"原野提示已关闭",480,155,305,14,soft);
                if(opts.enabled){
                    Bitmap buffer(240,280);
                    {
                        Graphics preview(&buffer);preview.Clear(Color(0));
                        field::Card missing{{10004,"多拉奇",.5f,.5f,12},true,1,1,0};
                        field::Card medal{{10020,"宝箱怪",.5f,.5f,25},false,0,0,1};
                        medal.medal=true;
                        field::Card other{{10003,"史莱姆",.5f,.5f,7},false,0,0,3};
                        std::vector<Label> example{{missing,{10,4,220,62},120,82},{medal,{10,99,220,62},120,177}};
                        if(opts.mode!=1)example.push_back({other,{10,194,opts.mode==2?220:158,opts.mode==2?62:36},100,opts.mode==2?272:245});
                        for(auto& item:example)item.card.detailed=opts.mode==2;
                        paintCards(preview,example);
                    }
                    ColorMatrix matrix{};for(int i=0;i<5;++i)matrix.m[i][i]=1;
                    matrix.m[3][3]=opts.opacity==0?.65f:opts.opacity==1?.85f:1.f;
                    ImageAttributes alphaSettings;alphaSettings.SetColorMatrix(&matrix);
                    float scale=.8f+.2f*opts.size;
                    int w=int(240*scale),h=int(280*scale);
                    g.DrawImage(&buffer,Rect(646-w/2,381-h/2,w,h),0,0,240,280,UnitPixel,&alphaSettings);
                }else text(g,L"开启原野提示后查看标签效果",485,334,295,16,soft);
            }else if(!showId && tab!=dex){
                Profiles::backdrop(g);
                for(int i=0;i<3;++i)if(book.entries.contains(Book::offset+1+i))
                    art.icon(g,Book::offset+1+i,483+i*91,159,82);
                text(g,L"怪物图鉴",484,289,260,20,white,true);
                text(g,std::to_wstring(book.entries.size())+L" 个物种    /    按名称或特性搜索",484,333,272,14,mint);
                text(g,L"把想要的怪物加入愿望单，就能查看配种路线",484,378,274,14,soft);
            }else{
                if(infoId!=showId){infoId=showId;infoPage=0;}
                art.draw(g,book,showId,infoMode==attributes,hoverTrait,hoverSkill);
                if(book.entries.contains(showId)){
                    auto& e=book.entries.at(showId);
                    if(infoMode==monsterSkills){
                        art.drawMonsterSkills(g,book,showId);
                        if(auto it=art.innateSkill.find(showId);it!=art.innateSkill.end()){
                            bool wanted=pins.hasSkill(it->second);
                            button({480,508,158,34},L"哪些怪物有这项技能？",innateOwners,false,showId);
                            button({650,508,163,34},wanted?L"取消追踪":L"追踪这项技能",innateWish,wanted,showId);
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
                            button({719,y+3,90,33},L"查配方",jump,false,child);
                        }
                    }
                    button({460,210,64,43},L"能力",attributes,infoMode==attributes);
                    button({524,210,96,43},L"技能详情",monsterSkills,infoMode==monsterSkills);
                    button({620,210,106,43},L"获取地点",habitats,infoMode==habitats);
                    button({726,210,107,43},L"配种用途",uses,infoMode==uses);
                }
            }
        }
        if(ids.size()>perPage){
                if(page>0)button({24,525,92,30},L"上一页",prev);
                text(g,std::to_wstring(page+1)+L" / "+std::to_wstring((ids.size()+perPage-1)/perPage),207,530,95,14,soft);
                if((page+1)*perPage<int(ids.size()))button({345,525,92,30},L"下一页",next);
        }
        SolidBrush line{Color(0xff304157)};g.FillRectangle(&line,24,571,808,1);
        if(filterOpen)
            text(g,L"Esc   收起筛选",704,584,131,13,soft);
        else if((tab==skills || (tab==goals && goalsMode==1)) && previewSkill>=0)
            text(g,skillLocked?L"已锁定   ·   再点当前行解锁":L"点击技能名锁定详情",632,584,211,13,skillLocked?gold:soft);
        else if(tab==dex && !selected)
            text(g,locked?L"已锁定   ·   再点当前行解锁":L"点击头像或名称锁定资料",632,584,211,13,locked?gold:soft);
        if(tab==settings){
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
        text(g,saveError?L"设置写入失败，请检查助手目录权限。":(tab==routes?L"配种前请确认亲代的等级、加值和血统":selected?L"固定后优先按此配方规划   ·   取消固定恢复自动选择":L"Tab 切栏   ·   方向键选择   ·   Enter 确认   ·   F10 返回"),25,584,670,13,saveError?gold:soft);
        if(hoverSkill && infoMode!=monsterSkills && !art.skillHitName.empty())
            art.drawSkillTooltip(g,art.skillHitName);
        else if(!hoverTrait.empty() && tab!=medals && tab!=settings && !(tab==dex && filterOpen) && !(tab==routes && treeView) && infoMode==attributes)
            art.drawTraitTooltip(g,hoverTrait);
        Pen grip{Color(0xff526885),1.3f};
        for(int k=0;k<3;++k)g.DrawLine(&grip,width-6-k*4,height-3,width-3,height-6-k*4);
    }
    // Same page numbers as --book. A live request needs a fresh snapshot from the player loop.
    static constexpr UINT openPageMessage=WM_APP+41;
    int requestedTab=0;
    void openPage(int target){
        bindMonster=0;locked=false;previewId=0;hover=-1;
        act(target);
        SetForegroundWindow(hwnd);
        SetFocus((target==dex || target==skills || target==medals)?search:hwnd);
    }
    static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
        auto* c=reinterpret_cast<Controls*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(!c)return DefWindowProcW(h,msg,wp,lp);
        switch(msg){
        case openPageMessage:
            if(wp>=nearby && wp<=settings){
                if(c->offline)c->openPage(int(wp));
                else c->requestedTab=int(wp);
            }
            return 0;
        case WM_TIMER:if(wp==17 && c->opened())c->art.tick(h);return 0;
        case WM_CTLCOLOREDIT:{
            auto dc=reinterpret_cast<HDC>(wp);
            SetTextColor(dc,RGB(230,239,245));SetBkColor(dc,RGB(29,39,56));
            SetDCBrushColor(dc,RGB(29,39,56));return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
        }
        case WM_COMMAND:
            if(reinterpret_cast<HWND>(lp)==c->search){
                if(HIWORD(wp)==EN_CHANGE && !c->restoringQuery){
                    wchar_t value[80]{};
                    GetWindowTextW(c->search,value,80);(c->tab==medals?c->spotQuery:c->tab==skills?c->skillQuery:c->query)=value;if(c->tab==skills)c->previewSkill=-1;c->previewId=0;c->locked=false;c->page=0;c->cursor=-1;
                    c->populate();InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);
                }else if(HIWORD(wp)==EN_SETFOCUS || HIWORD(wp)==EN_KILLFOCUS){
                    InvalidateRect(h,nullptr,FALSE);
                }
            }
            return 0;
        case WM_KEYDOWN:
            if((lp & (1LL<<30)) && (wp==VK_RETURN || wp==VK_TAB))return 0;
            switch(wp){
            case VK_ESCAPE:if(c->filterOpen)c->act(filter);else if(c->selected)c->act(detail);else c->dismiss();break;
            case VK_PRIOR:c->act(prev);break;
            case VK_NEXT:c->act(next);break;
            case 0x46:if((GetKeyState(VK_CONTROL)&0x8000) && (c->tab==dex || c->tab==medals || c->tab==skills) && !c->selected)SetFocus(c->search);break;
            case VK_TAB:c->navigate(GetKeyState(VK_SHIFT)<0?VK_PRIOR:VK_NEXT);break;
            case VK_UP:c->navigate(VK_UP);break;
            case VK_DOWN:c->navigate(VK_DOWN);break;
            case VK_LEFT:c->navigate(VK_LEFT);break;
            case VK_RIGHT:c->navigate(VK_RIGHT);break;
            case VK_RETURN:c->navigate(VK_RETURN);break;
            }
            return 0;
        case WM_CLOSE:c->dismiss();return 0;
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
            if(c->search)MoveWindow(c->search,int(61*z),int(149*z),int(197*z),int(21*z),TRUE);
            InvalidateRect(h,nullptr,FALSE);
            return TRUE;
        }
        case WM_EXITSIZEMOVE:{
            c->opts.panelZoom=c->zoom;
            c->saveError=!c->opts.save(c->directory/L"display.ini");
            return 0;
        }
        case WM_LBUTTONUP:
            if(c->draggingCurve){
                c->draggingCurve=false;
                ReleaseCapture();
                c->saveError=!c->opts.save(c->directory/L"display.ini");
                InvalidateRect(h,nullptr,FALSE);
            }
            return 0;
        case WM_MOUSELEAVE:
            c->trackingMouse=false;
            if(c->hover!=-1 || !c->hoverTrait.empty() || c->hoverSkill || c->art.hoverStep!=-1){c->art.hoverStep=-1;c->hover=-1;c->hoverTrait.clear();c->hoverSkill=false;InvalidateRect(h,nullptr,FALSE);}
            return 0;
        case WM_MOUSEMOVE:case WM_LBUTTONDOWN:{
            if(msg==WM_MOUSEMOVE && !c->trackingMouse){
                TRACKMOUSEEVENT tme{sizeof(tme),TME_LEAVE,h,0};
                if(TrackMouseEvent(&tme))c->trackingMouse=true;
            }
            int x=int(GET_X_LPARAM(lp)/c->zoom),y=int(GET_Y_LPARAM(lp)/c->zoom);
            int step=c->art.stepAt(x,y);
            if(step!=c->art.hoverStep){
                c->art.hoverStep=step;InvalidateRect(h,nullptr,FALSE);
            }
            if(c->draggingCurve){
                c->setCurveFromX(x);
                return 0;
            }
            if(msg==WM_LBUTTONDOWN && c->tab==settings && x>=curveX0-10 && x<=curveX1+10 && y>=curveY-14 && y<=curveY+14){
                c->draggingCurve=true;
                SetCapture(h);
                c->setCurveFromX(x);
                return 0;
            }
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
                if(c->filterOpen)c->filterOpen=false;
                c->selectRow(c->page*perPage+(y-187)/66);
                InvalidateRect(h,nullptr,FALSE);return 0;
            }
            if(msg==WM_MOUSEMOVE && !c->locked && (c->tab==dex || c->tab==nearby || c->tab==goals) && !c->selected && x>=24 && x<440 && y>=187 && y<517){
                int index=c->page*perPage+(y-187)/66;
                if(index<int(c->ids.size()) && c->previewId!=c->ids[index]){
                    c->cursor=-1;c->previewId=c->ids[index];InvalidateRect(h,nullptr,FALSE);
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
            if(msg==WM_LBUTTONDOWN && hit>=0){c->cursor=-1;c->act(c->hits[hit].action,c->hits[hit].id);return 0;}
            std::wstring overTrait;
            for(auto& [tb,tn]:c->art.traitHits){
                if(x>=tb.x && x<tb.x+tb.w && y>=tb.y && y<tb.y+tb.h){overTrait=tn;break;}
            }
            auto sb=c->art.skillHit;
            bool overSkill=!c->art.skillHitName.empty() && sb.w>0 && x>=sb.x && x<sb.x+sb.w && y>=sb.y && y<sb.y+sb.h;
            if(msg==WM_LBUTTONDOWN && overSkill){c->act(monsterSkills);return 0;}
            if(msg==WM_LBUTTONDOWN && !overTrait.empty()){
                std::wstring term=overTrait;
                c->tab=dex;c->selected=0;c->filterOpen=false;c->page=0;c->cursor=-1;c->locked=false;c->previewId=0;
                c->query=term;c->hoverTrait.clear();c->hoverSkill=false;
                if(c->search){c->restoringQuery=true;c->searchTab=dex;SetWindowTextW(c->search,term.c_str());c->restoringQuery=false;}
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
        if(msg==WM_KEYDOWN && (w==VK_RETURN || w==VK_ESCAPE || w==VK_TAB || w==VK_DOWN)){
            SetFocus(parent);
            if(w==VK_TAB || (w==VK_ESCAPE && c->filterOpen))return SendMessageW(parent,msg,w,l);
            if(w!=VK_ESCAPE){c->cursor=8;InvalidateRect(parent,nullptr,FALSE);}
            return 0;
        }
        if(msg==WM_CHAR && (w==VK_RETURN || w==VK_TAB || w==VK_ESCAPE))return 0;
        return CallWindowProcW(c->editProc,h,msg,w,l);
    }
    void init(std::filesystem::path root){
        directory=root;pins.load(root/L"targets.txt");pins.loadSkills(root/L"skills.txt");opts.load(root/L"display.ini");publishFlat();
        book.load(root.parent_path()/L"data");art.load(root.parent_path()/L"data");readMedals();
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
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"DQM4Control";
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
