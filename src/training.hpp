#pragma once
#include "party.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>

namespace hud {

struct CarryCandidate {
    uint32_t uid=0;
    Species species=0;
    int size=1,score=0,speedCap=0,level=0,depth=0;
    bool locked=false;
    std::wstring summary,moveSummary;
    std::vector<std::wstring> traits;
};

struct TraineeGoal {
    enum Kind { goalLevel=0, goalSp=1, goalPlus=2, goalForever=3 };
    uint32_t uid=0;
    Species species=0;
    int kind=goalLevel;
    int targetValue=10;
    std::wstring skillTree;
    bool manual=false;
    bool preferFront=false;
    std::wstring sourceNote;
    std::wstring evolveTarget;
    // A breeding share can span several trees on one UID. Spare points may
    // close only one gap and level requirements still apply independently.
    std::map<std::wstring,int> extra;
    int minimumLevel=0;
    bool grouped()const{return kind==goalSp && (minimumLevel || !extra.empty());}
    void clearGroup(){extra.clear();minimumLevel=0;}
    int spGap(const Individual& u)const{
        int sp=u.skillSp(skillTree);
        if(sp<0)return 999;
        int gap=std::max(0,targetValue-sp);
        for(auto& [tree,goal]:extra){
            sp=u.skillSp(tree);
            if(sp<0)return 999;
            gap+=std::max(0,goal-sp);
        }
        return std::max(0,gap-std::max(0,u.unspentSp));
    }

    static constexpr const wchar_t* kindNames[]={L"等级",L"SP进化",L"加值",L"常驻"};

    bool graduated(const Individual& u)const{
        if(kind==goalForever)return false;
        if(kind==goalLevel)return u.level>=targetValue;
        if(kind==goalPlus)return u.plus>=targetValue;
        if(kind==goalSp)return (!minimumLevel || u.level>=minimumLevel) && !spGap(u);
        return false;
    }
    int remaining(const Individual& u)const{
        if(kind==goalForever)return 9999;
        if(kind==goalLevel)return std::max(0,targetValue-std::max(0,u.level));
        if(kind==goalPlus)return std::max(0,targetValue-std::max(0,u.plus));
        if(kind==goalSp)return std::max(spGap(u),minimumLevel-std::max(0,u.level));
        return 0;
    }
    std::wstring progressText(const Individual& u)const{
        if(kind==goalForever)return L"常驻 · Lv."+std::to_wstring(std::max(0,u.level));
        if(kind==goalLevel){
            if(u.level>=targetValue)return L"✓ 已达 Lv."+std::to_wstring(targetValue);
            return L"Lv."+std::to_wstring(std::max(0,u.level))+L"→"+std::to_wstring(targetValue);
        }
        if(kind==goalPlus){
            if(u.plus>=targetValue)return L"✓ 已达 +"+std::to_wstring(targetValue);
            return L"+"+std::to_wstring(std::max(0,u.plus))+L"→+"+std::to_wstring(targetValue);
        }
        if(kind==goalSp){
            if(grouped()){
                const auto gap=spGap(u);
                if(gap==999)return L"技能待核";
                auto note=gap?L"分摊还差 "+std::to_wstring(gap)+L" SP":std::wstring(L"分摊点数已够");
                if(minimumLevel && u.level<minimumLevel)note+=L" · 练至 Lv."+std::to_wstring(minimumLevel);
                return note;
            }
            int cur=u.skillSp(skillTree);
            if(cur<0)return L"技能待核";
            int total=cur+std::max(0,u.unspentSp);
            if(cur>=targetValue)return L"✓ "+skillTree+L" 已达 "+std::to_wstring(targetValue)+L" SP";
            if(total>=targetValue)return L"✓ "+skillTree+L" 可点至 "+std::to_wstring(targetValue)+L" SP";
            return skillTree+L" "+std::to_wstring(total)+L"/"+std::to_wstring(targetValue);
        }
        return L"";
    }
    std::wstring shortLabel(const Individual& u)const{
        auto p=progressText(u);
        if(graduated(u))return p+L" · 可换下";
        if(!sourceNote.empty())return p+L" · "+sourceNote;
        return p;
    }
};

struct TrainingSlot {
    bool isCarry=false;
    int line=0; // 0=front(100%), 1=bench(50%), 2=paddock(25%)
    CarryCandidate carry;
    TraineeGoal trainee;
    const Individual* unit=nullptr;
    bool ready=false;
    int size()const{
        if(isCarry)return std::clamp(carry.size,1,2);
        return unit && unit->size==2?2:1;
    }
    uint32_t uid()const{return isCarry?carry.uid:trainee.uid;}
    Species species()const{return isCarry?carry.species:trainee.species;}
};

struct TrainingPlanner {
    static constexpr const wchar_t* modes[]={L"金属代练",L"推图带练"};
    static constexpr const wchar_t* tiers[]={L"金属",L"流浪",L"金属王"};
    static constexpr const wchar_t* tierHints[]={
        L"前期金属史莱姆：优先金属杀手/猎人、金属斩或疾风突击。",
        L"中期流浪金属：优先多动、会心/魔神斩、爆裂拳或破坏之瞳。",
        L"终盘金属王：建议核对实机敏捷约1100+、佩戴经验饰品并关自动存档。"
    };

    int mode=0;          // 0=metal, 1=story
    int tier=1;          // 0=metal slime, 1=liquid metal, 2=metal king
    int carrySlots=1;    // 1..2 in metal mode, 2..3 in story mode
    bool autoWishlist=true;
    bool monitoring=true;
    bool alertDismissed=false;
    static constexpr size_t capacity=64;
    bool error=false,unreadable=false,full=false;
    bool canQueue(uint32_t uid){
        full=manualTrainees.size()>=capacity && std::none_of(manualTrainees.begin(),manualTrainees.end(),
             [&](const auto& goal){return goal.uid==uid;});
        return !full && !unreadable;
    }

    // Right pane state: 0=selected slot, 1=add picker, 2=paddock monitor
    int rightMode=0;
    int selectedSlot=0;  // index into activeSlots (front + bench)
    int pickerFilter=0;  // 0=wishlist, 1=under Lv.10, 2=all
    int pickerPage=0;
    int paddockPage=0;

    std::vector<uint32_t> lockedCarries;
    std::vector<TraineeGoal> manualTrainees;
    std::set<uint32_t> dismissedAuto;

    // Computed outputs
    std::vector<CarryCandidate> carryPool;
    std::vector<TrainingSlot> activeSlots; // front (line==0) followed by bench (line==1)
    std::vector<TrainingSlot> paddockSlots;
    int frontCount=0;
    int slotsUsed[2]{};
    int readyActive=0,readyPaddock=0;

    std::filesystem::path file;
    uint64_t save=0,revision=0;
    int slot=0;
    bool initialized=false;

    int totalReady()const{return readyActive+readyPaddock;}
    int rotatable()const{return readyActive;}
    int maxCarrySlots()const{return mode==0?2:3;}
    int minCarrySlots()const{return mode==0?1:2;}

    static std::pair<std::wstring,int> directEvolution(const Profiles& art,const std::wstring& tree){
        for(const auto& [name,node]:art.skillCtx.talents){
            if(node.kind==SkillNode::evolve && node.inputs.size()==1 && node.inputs.front()==tree && node.requiredSp>0)
                return {name,node.requiredSp};
            if((node.kind==SkillNode::combine || node.kind==SkillNode::pair || node.kind==SkillNode::requiredPair) &&
               std::find(node.inputs.begin(),node.inputs.end(),tree)!=node.inputs.end()){
                if(auto it=art.talentInfo.find(tree);it!=art.talentInfo.end() && !it->second.steps.empty())
                    return {name,it->second.steps.back().sp};
            }
        }
        return {{},0};
    }

    static int treeMaxSp(const Profiles& art,const std::wstring& tree){
        if(auto it=art.talentInfo.find(tree);it!=art.talentInfo.end() && !it->second.steps.empty())
            return it->second.steps.back().sp;
        return 100;
    }

    CarryCandidate rateMetalCarry(const Individual& u,const Profiles& art)const{
        CarryCandidate c;
        c.uid=u.uid;c.species=u.species;c.size=u.size==2?2:1;c.level=std::max(0,u.level);
        c.locked=std::find(lockedCarries.begin(),lockedCarries.end(),u.uid)!=lockedCarries.end();
        int score=0;
        std::vector<std::wstring> reasons;
        if(auto it=art.profiles.find(u.species);it!=art.profiles.end()){
            const auto& st=it->second;
            c.speedCap=st.cap[4];
            score+=c.speedCap/(tier==2?22:tier==1?32:45);
            for(int j=0;j<(c.size==2?6:3);++j){
                const auto& t=st.traits[j];
                if(t.empty() || !Profiles::unlocked(j,c.level))continue;
                int bonus=0;
                if(t==L"金属杀手")bonus=48;
                else if(t==L"金属猎人")bonus=42;
                else if(t==L"会心率提升超")bonus=32;
                else if(t==L"会心率提升大")bonus=22;
                else if(t==L"2~3次行动")bonus=30;
                else if(t==L"2次行动")bonus=26;
                else if(t==L"1~3次行动")bonus=22;
                else if(t==L"1~2次行动")bonus=14;
                else if(t==L"全力冲刺")bonus=20;
                else if(t==L"突发比奥拉")bonus=18;
                else if(t==L"全体攻击")bonus=18;
                else if(t==L"抗闪避")bonus=12;
                else if(t==L"偶尔比奥拉")bonus=8;
                else if(tier==2 && (t==L"爆炸破防大" || t==L"全防护破防"))bonus=14;
                if(bonus){
                    score+=bonus;
                    c.traits.push_back(t);
                    if(reasons.size()<2)reasons.push_back(t);
                }
            }
        }
        int bestMoveScore=0;
        std::wstring bestMove;
        for(const auto& sk:u.skills){
            if(sk.sp<0)continue;
            if(tier==2 && sk.name==L"敏捷提升４")score+=20;
            else if(tier==2 && sk.name==L"敏捷提升３")score+=14;
            auto ti=art.talentInfo.find(sk.name);
            if(ti==art.talentInfo.end())continue;
            int avail=sk.sp+std::max(0,u.unspentSp);
            for(const auto& step:ti->second.steps){
                if(step.sp>avail)continue;
                bool learned=step.sp<=sk.sp;
                int ms=0;
                const auto& m=step.effect;
                if(tier==0){
                    if(m==L"金属斩")ms=30;
                    else if(m==L"魔神斩")ms=24;
                    else if(m==L"疾风突击")ms=20;
                    else if(m==L"爆裂拳" || m==L"必中拳" || m==L"隼斩")ms=20;
                    else if(m==L"乱斩")ms=16;
                }else if(tier==1){
                    if(m==L"魔神乱打")ms=38;
                    else if(m==L"魔神斩")ms=34;
                    else if(m==L"破坏之瞳")ms=30;
                    else if(m==L"爆裂拳" || m==L"隼斩" || m==L"必中拳")ms=24;
                    else if(m==L"乱斩" || m==L"金属斩")ms=20;
                }else{
                    if(m==L"破坏之瞳")ms=46;
                    else if(m==L"魔神乱打")ms=42;
                    else if(m==L"魔神斩")ms=30;
                    else if(m==L"爆裂拳" || m==L"必中拳")ms=24;
                    else if(m==L"乱斩")ms=20;
                    else if(m==L"金属斩")ms=12;
                }
                if(!learned)ms=ms*3/4;
                if(ms>bestMoveScore){
                    bestMoveScore=ms;
                    bestMove=m+(learned?L"":L"(可点)");
                }
            }
        }
        score+=bestMoveScore;
        score+=std::min(20,c.level/3);
        if(u.party==1)score+=6;
        c.score=score;
        c.moveSummary=bestMove.empty()?L"普攻/待配招":bestMove;
        for(size_t i=0;i<reasons.size();++i){
            if(i)c.summary+=L" · ";
            c.summary+=reasons[i];
        }
        if(!bestMove.empty()){
            if(!c.summary.empty())c.summary+=L" · ";
            c.summary+=bestMove;
        }
        if(c.summary.empty())c.summary=L"敏捷上限 "+std::to_wstring(c.speedCap);
        return c;
    }

    CarryCandidate rateStoryCarry(const Individual& u,const BuildAdvisor& advisor,const Profiles& art)const{
        CarryCandidate c;
        c.uid=u.uid;c.species=u.species;c.size=u.size==2?2:1;c.level=std::max(0,u.level);
        c.locked=std::find(lockedCarries.begin(),lockedCarries.end(),u.uid)!=lockedCarries.end();
        if(auto it=art.profiles.find(u.species);it!=art.profiles.end())c.speedCap=it->second.cap[4];
        int best=std::min(20,c.level/2)+(u.party==1?12:0);
        for(const auto& b:advisor.partyPool){
            if(b.depth() || b.catches() || b.stock.empty() || b.stock.front().uid!=u.uid)continue;
            if(b.strength>best){
                best=b.strength+(u.party==1?12:0);
                c.moveSummary=b.moves.empty()?L"":b.moves.front().move;
                c.summary=std::wstring(RanchBuild::roles[b.role()])+(c.moveSummary.empty()?L"":L" · "+c.moveSummary);
            }
        }
        c.score=best;
        if(c.summary.empty())c.summary=L"推图主力 · Lv."+std::to_wstring(c.level);
        if(c.moveSummary.empty())c.moveSummary=L"常规输出";
        return c;
    }

    void loadFile(const Book& book,const std::filesystem::path& dir){
        file.clear();lockedCarries.clear();manualTrainees.clear();dismissedAuto.clear();
        error=unreadable=full=false;
        mode=0;tier=1;carrySlots=1;autoWishlist=monitoring=true;
        if(dir.empty())return;
        file=dir/(L"training-"+(save?RanchProfile::hexHash(save):L"slot"+std::to_wstring(slot))+L".txt");
        std::ifstream in(file);
        if(!in){
            std::error_code ec;
            unreadable=error=std::filesystem::exists(file,ec) || bool(ec);
            return;
        }
        unreadable=true;
        std::string header;
        int m=0,t=1,cs=1,aw=1,mon=1,ln=0,mn=0;
        if(!(in>>header>>m>>t>>cs>>aw>>mon>>ln) || header!="DQM4-training-1" ||
           unsigned(m)>1 || unsigned(t)>2 || cs<1 || cs>3 || unsigned(aw)>1 || unsigned(mon)>1 ||
           unsigned(ln)>4){error=true;return;}
        std::vector<uint32_t> locks;
        for(int i=0;i<ln;++i){
            uint32_t uid=0;
            if(!(in>>uid)){error=true;return;}
            if(uid)locks.push_back(uid);
        }
        if(!(in>>mn) || unsigned(mn)>ranch::maxUnits){error=true;return;}
        std::vector<TraineeGoal> list;
        for(int i=0;i<mn;++i){
            TraineeGoal g;
            int pf=0;
            std::string sk,note;
            if(!(in>>g.uid>>g.species>>g.kind>>g.targetValue>>pf>>std::quoted(sk)>>std::quoted(note)) ||
               unsigned(g.kind)>3 || g.targetValue<0 || g.targetValue>200){error=true;return;}
            g.manual=true;g.preferFront=pf!=0;
            g.skillTree=field::Pins::fromUtf8(sk);
            g.sourceNote=field::Pins::fromUtf8(note);
            if(g.uid)list.push_back(std::move(g));
        }
        // Optional tail keeps old single-goal lists and their row format valid.
        std::string tag;
        if(in>>tag){
            unsigned count;
            if(tag!="SPLITS1" || !(in>>count) || count>list.size()){error=true;return;}
            std::set<uint32_t> seen;
            for(unsigned i=0;i<count;++i){
                uint32_t uid;int level;unsigned n;
                if(!(in>>uid>>level>>n) || unsigned(level)>100 || n>2 || !seen.insert(uid).second){error=true;return;}
                auto row=std::find_if(list.begin(),list.end(),[&](const auto& goal){return goal.uid==uid;});
                if(row==list.end() || row->kind!=TraineeGoal::goalSp){error=true;return;}
                row->minimumLevel=level;
                for(unsigned k=0;k<n;++k){
                    std::string name;int value;
                    if(!(in>>std::quoted(name)>>value) || name.empty() || value<=0 || value>200){error=true;return;}
                    auto tree=field::Pins::fromUtf8(name);
                    if(tree.empty() || tree==row->skillTree || !row->extra.emplace(tree,value).second){error=true;return;}
                }
            }
            if(in>>tag){error=true;return;}
        }
        mode=m;tier=t;carrySlots=std::clamp(cs,minCarrySlots(),maxCarrySlots());
        autoWishlist=aw!=0;monitoring=mon!=0;
        lockedCarries=std::move(locks);
        unreadable=false;manualTrainees=std::move(list);
        (void)book;
    }

    void persist(){
        if(unreadable || manualTrainees.size()>ranch::maxUnits){error=true;return;}
        if(file.empty())return;
        if(manualTrainees.size()<capacity)full=false;
        auto tmp=file;tmp+=L".tmp";
        std::ofstream out(tmp);
        out<<"DQM4-training-1 "<<mode<<' '<<tier<<' '<<carrySlots<<' '<<autoWishlist<<' '<<monitoring<<' '<<lockedCarries.size()<<'\n';
        for(auto uid:lockedCarries)out<<uid<<'\n';
        out<<manualTrainees.size()<<'\n';
        for(const auto& g:manualTrainees){
            out<<g.uid<<' '<<g.species<<' '<<g.kind<<' '<<g.targetValue<<' '<<int(g.preferFront)<<' '
               <<std::quoted(field::Pins::toUtf8(g.skillTree))<<' '
               <<std::quoted(field::Pins::toUtf8(g.sourceNote))<<'\n';
        }
        auto count=std::count_if(manualTrainees.begin(),manualTrainees.end(),[](auto& g){return g.grouped();});
        if(count){
            out<<"SPLITS1 "<<count<<'\n';
            for(auto& g:manualTrainees)if(g.grouped()){
                out<<g.uid<<' '<<g.minimumLevel<<' '<<g.extra.size();
                for(auto& [tree,value]:g.extra)out<<' '<<std::quoted(field::Pins::toUtf8(tree))<<' '<<value;
                out<<'\n';
            }
        }
        out.close();
        error=!out || !MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING);
    }

    void toggleLockCarry(uint32_t uid){
        auto it=std::find(lockedCarries.begin(),lockedCarries.end(),uid);
        if(it!=lockedCarries.end())lockedCarries.erase(it);
        else{
            if(int(lockedCarries.size())>=maxCarrySlots())lockedCarries.erase(lockedCarries.begin());
            lockedCarries.push_back(uid);
            // If this unit was in manual trainees, remove it from trainees.
            std::erase_if(manualTrainees,[&](const TraineeGoal& g){return g.uid==uid;});
        }
        persist();
    }

    void addOrUpdateTrainee(const Individual& u,const Profiles& art,const std::wstring& note=L"手动培养"){
        if(!canQueue(u.uid))return;
        std::erase(lockedCarries,u.uid);
        dismissedAuto.erase(u.uid);
        for(auto& g:manualTrainees)if(g.uid==u.uid){
            g.species=u.species;
            persist();
            return;
        }
        TraineeGoal g;
        g.uid=u.uid;g.species=u.species;g.manual=true;g.sourceNote=note;
        if(u.level<10){g.kind=TraineeGoal::goalLevel;g.targetValue=10;}
        else{
            // Check if any skill has direct evolution not yet maxed
            bool foundEv=false;
            for(const auto& sk:u.skills){
                auto [evName,evSp]=directEvolution(art,sk.name);
                if(!evName.empty() && sk.sp>=0 && sk.sp<evSp){
                    g.kind=TraineeGoal::goalSp;g.skillTree=sk.name;g.targetValue=evSp;
                    g.evolveTarget=evName;g.sourceNote=L"进化 "+evName;foundEv=true;break;
                }
            }
            if(!foundEv){
                g.kind=TraineeGoal::goalLevel;
                g.targetValue=std::min(100,((std::max(10,u.level)/10)+1)*10);
            }
        }
        manualTrainees.push_back(std::move(g));
        persist();
    }

    void addSpTrainee(const Individual& u,const std::wstring& skillTree,int targetSp,const std::wstring& note){
        if(!canQueue(u.uid))return;
        std::erase(lockedCarries,u.uid);
        dismissedAuto.erase(u.uid);
        for(auto& g:manualTrainees)if(g.uid==u.uid){
            g.clearGroup();g.species=u.species;g.kind=TraineeGoal::goalSp;g.skillTree=skillTree;
            g.targetValue=std::clamp(targetSp,10,200);g.sourceNote=note;g.preferFront=true;
            persist();return;
        }
        TraineeGoal g;
        g.uid=u.uid;g.species=u.species;g.manual=true;g.preferFront=true;
        g.kind=TraineeGoal::goalSp;g.skillTree=skillTree;
        g.targetValue=std::clamp(targetSp,10,200);g.sourceNote=note;
        manualTrainees.push_back(std::move(g));
        persist();
    }

    TraineeGoal* ensureManual(const TrainingSlot& slotItem){
        if(slotItem.isCarry || !slotItem.uid() || !canQueue(slotItem.uid()))return nullptr;
        for(auto& g:manualTrainees)if(g.uid==slotItem.uid())return &g;
        TraineeGoal copy=slotItem.trainee;
        copy.manual=true;
        manualTrainees.push_back(copy);
        return &manualTrainees.back();
    }

    void removeTrainee(uint32_t uid){
        bool wasManual=std::erase_if(manualTrainees,[&](const TraineeGoal& g){return g.uid==uid;})>0;
        if(!wasManual)dismissedAuto.insert(uid);
        persist();
    }

    int rotateGraduated(){
        int removed=0;
        for(const auto& s:activeSlots){
            if(!s.isCarry && s.ready){
                if(s.trainee.manual)std::erase_if(manualTrainees,[&](const TraineeGoal& g){return g.uid==s.uid();});
                else dismissedAuto.insert(s.uid());
                ++removed;
            }
        }
        if(removed){alertDismissed=false;persist();}
        return removed;
    }

    void selectProfile(const Book& book,const std::filesystem::path& dir){
        if(save==book.autoSaveHash && slot==book.activeSlot)return;
        *this={};
        if(!book.hasProfile() || book.waitingForSave)return;
        save=book.autoSaveHash;slot=book.activeSlot;
        loadFile(book,dir);
    }

    void sync(const BuildAdvisor& advisor,const Book& book,const Profiles& art,
              const field::Pins& pins,const std::filesystem::path& dir){
        selectProfile(book,dir);
        if(!book.hasProfile() || book.waitingForSave || unreadable){
            initialized=false;activeSlots.clear();paddockSlots.clear();carryPool.clear();
            frontCount=0;slotsUsed[0]=slotsUsed[1]=0;readyActive=readyPaddock=0;
            return;
        }
        initialized=true;
        carrySlots=std::clamp(carrySlots,minCarrySlots(),maxCarrySlots());

        // Prune vanished locked carries and manual trainees whose UID/species no longer match.
        std::erase_if(lockedCarries,[&](uint32_t uid){return !book.findUnit(uid);});
        std::erase_if(manualTrainees,[&](const TraineeGoal& g){
            auto* u=book.findUnit(g.uid);
            return !u || u->species!=g.species;
        });

        // 1. Score all synced units as carry candidates.
        carryPool.clear();
        for(const auto& u:book.units){
            if(!u.synced || !u.uid)continue;
            carryPool.push_back(mode==0?rateMetalCarry(u,art):rateStoryCarry(u,advisor,art));
        }
        std::stable_sort(carryPool.begin(),carryPool.end(),[](const CarryCandidate& a,const CarryCandidate& b){
            if(a.locked!=b.locked)return a.locked;
            if(a.score!=b.score)return a.score>b.score;
            if(a.level!=b.level)return a.level>b.level;
            return a.uid<b.uid;
        });

        // A parent allocation identifies a specific unit. A species count alone
        // cannot tell us which sibling to train or which one to leave alone.
        std::map<uint32_t,Species> parentPurpose;
        if(autoWishlist)for(const auto& [key,ids]:book.parentIds){
            for(auto uid:ids)if(auto v=book.findUnit(uid);v && v->synced && v->species==key.second &&
                !v->protectedParent() && !dismissedAuto.contains(uid))parentPurpose.emplace(uid,key.first);
        }
        // 2. Pick carries up to carrySlots weight (in front row, max 4).
        activeSlots.clear();paddockSlots.clear();
        slotsUsed[0]=slotsUsed[1]=0;frontCount=0;readyActive=readyPaddock=0;
        std::set<uint32_t> usedUids;

        auto tryAddCarry=[&](const CarryCandidate& c){
            if(usedUids.contains(c.uid))return false;
            int sz=std::clamp(c.size,1,2);
            if(slotsUsed[0]+sz>carrySlots)return false;
            auto* u=book.findUnit(c.uid);
            if(!u)return false;
            TrainingSlot ts;
            ts.isCarry=true;ts.line=0;ts.carry=c;ts.unit=u;
            activeSlots.push_back(std::move(ts));
            slotsUsed[0]+=sz;++frontCount;usedUids.insert(c.uid);
            return true;
        };
        for(auto uid:lockedCarries){
            for(const auto& c:carryPool)if(c.uid==uid){tryAddCarry(c);break;}
        }
        for(const auto& c:carryPool){
            if(slotsUsed[0]>=carrySlots)break;
            if(parentPurpose.contains(c.uid))continue;
            // A manually queued trainee needs a visible progress slot.
            if(std::any_of(manualTrainees.begin(),manualTrainees.end(),
                [&](const TraineeGoal& trainee){return trainee.uid==c.uid;}))continue;
            tryAddCarry(c);
        }

        // 3. Gather trainee candidates: manual first, then auto-wishlist parents/targets.
        std::vector<TraineeGoal> queue;
        std::set<uint32_t> queuedUids;
        for(auto g:manualTrainees){
            if(usedUids.contains(g.uid))continue;
            if(queuedUids.insert(g.uid).second)queue.push_back(std::move(g));
        }

        if(autoWishlist){
            // Also check skillRoutes confirmed UIDs
            std::map<uint32_t,std::pair<std::wstring,std::wstring>> skillUnitGoal; // uid -> (skill, goalName)
            std::map<uint32_t,std::map<std::wstring,int>> shares;
            for(const auto& [skName,route]:book.skillRoutes){
                for(auto& [output,both]:route.joint)for(int side=0;side<2;++side){
                    auto& goals=shares[both.uid[side]];
                    if(both.known && both.gap()>0)goals[both.input]=both.target[side];
                }
                for(const auto& [srcSkill,supply]:route.sources){
                    for(const auto& pick:supply.picks){
                        if(pick.uid && !skillUnitGoal.contains(pick.uid))
                            skillUnitGoal[pick.uid]={srcSkill,skName};
                    }
                }
            }
            for(const auto& u:book.units){
                if(!u.synced || !u.uid || usedUids.contains(u.uid) || queuedUids.contains(u.uid))continue;
                if(dismissedAuto.contains(u.uid))continue;
                // Check if unit is a skill carrier in a wishlist route
                if(auto it=skillUnitGoal.find(u.uid);it!=skillUnitGoal.end() && !u.protectedParent()){
                    const auto& [srcSkill,goalSkill]=it->second;
                    auto [evName,evSp]=directEvolution(art,srcSkill);
                    if(auto found=shares.find(u.uid);found!=shares.end()){
                        auto& goals=found->second;
                        if(!goals.empty()){
                            TraineeGoal g;
                            g.uid=u.uid;g.species=u.species;g.kind=TraineeGoal::goalSp;
                            g.skillTree=goals.begin()->first;g.targetValue=goals.begin()->second;
                            goals.erase(goals.begin());g.extra=std::move(goals);
                            g.minimumLevel=10;g.sourceNote=L"双亲分摊";
                            if(queuedUids.insert(u.uid).second)queue.push_back(std::move(g));
                            continue;
                        }
                    }else if(!evName.empty() && evName==goalSkill){
                        TraineeGoal g;
                        g.uid=u.uid;g.species=u.species;g.kind=TraineeGoal::goalSp;
                        g.skillTree=srcSkill;g.targetValue=evSp;
                        g.sourceNote=L"进化 "+evName;g.evolveTarget=evName;
                        if(queuedUids.insert(u.uid).second)queue.push_back(std::move(g));
                        continue;
                    }
                    if(u.level<10){
                        TraineeGoal g;
                        g.uid=u.uid;g.species=u.species;g.kind=TraineeGoal::goalLevel;g.targetValue=10;
                        g.sourceNote=L"传 "+srcSkill;
                        if(queuedUids.insert(u.uid).second)queue.push_back(std::move(g));
                        continue;
                    }
                }
                // Check if unit is a breeding parent needed by wishlist
                if(parentPurpose.contains(u.uid)){
                    TraineeGoal g;
                    g.uid=u.uid;g.species=u.species;g.kind=TraineeGoal::goalLevel;g.targetValue=10;
                    g.sourceNote=L"合 "+book.name(parentPurpose.at(u.uid));
                    if(queuedUids.insert(u.uid).second)queue.push_back(std::move(g));
                    continue;
                }
                // Check if unit itself is a wishlist target and below Lv.10
                if(pins.counts.contains(u.species) && u.level<10){
                    TraineeGoal g;
                    g.uid=u.uid;g.species=u.species;g.kind=TraineeGoal::goalLevel;g.targetValue=10;
                    g.sourceNote=L"愿望目标";
                    if(queuedUids.insert(u.uid).second)queue.push_back(std::move(g));
                }
            }
        }

        // Sort trainees: preferFront first, then manual, then closest to graduation (non-graduated urgent first, graduated visible), then UID.
        std::stable_sort(queue.begin(),queue.end(),[&](const TraineeGoal& a,const TraineeGoal& b){
            auto* ua=book.findUnit(a.uid);auto* ub=book.findUnit(b.uid);
            if(!ua || !ub)return bool(ua)>bool(ub);
            if(a.preferFront!=b.preferFront)return a.preferFront;
            bool ga=a.graduated(*ua),gb=b.graduated(*ub);
            if(ga!=gb)return !ga; // active trainees first, or graduated? Wait: keep active on front, graduated easily visible
            if(a.manual!=b.manual)return a.manual;
            int ra=a.remaining(*ua),rb=b.remaining(*ub);
            if(ra!=rb)return ra<rb;
            return a.uid<b.uid;
        });

        // 4. Fill remaining front slots (100% EXP), then bench slots (50% EXP), then paddock (25% EXP).
        std::vector<TrainingSlot> benchList;
        for(const auto& g:queue){
            auto* u=book.findUnit(g.uid);
            if(!u)continue;
            int sz=u->size==2?2:1;
            bool done=g.graduated(*u);
            TrainingSlot ts;
            ts.isCarry=false;ts.trainee=g;ts.unit=u;ts.ready=done;
            if(slotsUsed[0]+sz<=4){
                ts.line=0;
                activeSlots.push_back(std::move(ts));
                slotsUsed[0]+=sz;++frontCount;
                if(done)++readyActive;
            }else if(slotsUsed[1]+sz<=4){
                ts.line=1;
                benchList.push_back(std::move(ts));
                slotsUsed[1]+=sz;
                if(done)++readyActive;
            }else{
                ts.line=2;
                paddockSlots.push_back(std::move(ts));
                if(done)++readyPaddock;
            }
        }
        // Append bench slots after front slots
        for(auto& ts:benchList)activeSlots.push_back(std::move(ts));
        // Put graduated paddock items first so they are immediately visible in paddock monitor
        std::stable_sort(paddockSlots.begin(),paddockSlots.end(),[](const TrainingSlot& a,const TrainingSlot& b){
            return a.ready>b.ready;
        });

        if(selectedSlot<0 || selectedSlot>=int(activeSlots.size()))
            selectedSlot=activeSlots.empty()?-1:0;
        if(totalReady()==0)alertDismissed=false;
    }

    std::vector<const Individual*> pickerUnits(const Book& book,const field::Pins& pins)const{
        std::set<uint32_t> activeUids;
        for(const auto& s:activeSlots)activeUids.insert(s.uid());
        for(const auto& s:paddockSlots)activeUids.insert(s.uid());
        std::set<Species> wishParents;
        for(const auto& [goalSp,parents]:book.parentAllocations)
            for(const auto& [pSp,cnt]:parents)if(cnt>0)wishParents.insert(pSp);
        std::vector<const Individual*> out;
        for(const auto& u:book.units){
            if(!u.synced || !u.uid || activeUids.contains(u.uid))continue;
            if(pickerFilter==0 && !pins.counts.contains(u.species) && !wishParents.contains(u.species))continue;
            if(pickerFilter==1 && u.level>=10)continue;
            out.push_back(&u);
        }
        std::stable_sort(out.begin(),out.end(),[](const Individual* a,const Individual* b){
            if(a->level!=b->level)return a->level<b->level;
            return a->uid<b->uid;
        });
        return out;
    }
};

} // namespace hud
