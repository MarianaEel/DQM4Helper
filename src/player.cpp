#include "sprites.hpp"
#include "trail_hud.hpp"
#include "shared_ranch.hpp"
#include "pins.hpp"
#include "../include/dqm4/local.hpp"
#include "../include/dqm4/ranch_wire.hpp"
#include <iostream>
#include <fcntl.h>
#include <io.h>
#include <string_view>
#include <fstream>
#include <future>

namespace {
using namespace dqm4::v1;
// The field catalogue can be sparse. Count each confirmed ranch UID once,
// never add a second copy of a monster already included in the field total.
void supplementStock(Snapshot& s,const std::vector<hud::Individual>& units){
    std::map<Species,int> counts;
    std::set<uint32_t> seen;
    for(const auto& u:units)if(u.synced && u.uid && seen.insert(u.uid).second)++counts[u.species];
    for(auto [id,count]:counts){
        auto& row=s.inventory[id];
        row.record=Record::recruited;
        row.owned=std::max(count,row.owned.value_or(0));
    }
}
// Persist one complete observation, never merge stock across saves or sessions.
bool saveStock(const std::filesystem::path& target,const std::map<Species,hud::Entry>& entries,const Snapshot& s,const std::vector<hud::Individual>& syncedUnits={}){
    if(!s.inField || s.origin!=Origin::steam)return false;
    std::ostringstream rows;
    int count=0;
    for(auto& [id,row]:s.inventory)if(entries.contains(id) && (row.owned || row.record!=Record::unknown)){
        rows<<id<<' '<<int(row.record)<<' '<<row.owned.value_or(-1)<<'\n';++count;
    }
    if(!count)return false;
    std::ostringstream unitRows;
    std::vector<std::pair<uint32_t,unsigned>> positions;
    int unitCount=0;
    for(const auto& u:syncedUnits){
        if(!u.synced || !entries.contains(u.species))continue;
        unitRows<<"UNIT "<<u.uid<<' '<<u.species<<' '<<u.party<<' '<<u.size<<' '
                <<u.level<<' '<<u.plus<<' '<<u.unspentSp<<' '
                <<std::quoted(field::Pins::toUtf8(u.nickname))<<' '<<u.skills.size();
        for(const auto& sk:u.skills)unitRows<<' '<<std::quoted(field::Pins::toUtf8(sk.name))<<' '<<sk.sp;
        unitRows<<'\n';
        if(u.slotMask)positions.emplace_back(u.uid,u.slotMask);
        ++unitCount;
    }
    SYSTEMTIME t{};GetLocalTime(&t);
    auto tmp=target;tmp+=L".tmp";
    std::ofstream out(tmp);
    out<<"DQM4-26482399 "<<t.wYear<<' '<<t.wMonth<<' '<<t.wDay<<' '<<t.wHour<<' '<<t.wMinute<<' '<<count<<'\n'<<rows.str();
    if(unitCount)out<<"UNITS "<<unitCount<<'\n'<<unitRows.str();
    if(!positions.empty()){
        out<<"SLOTS "<<positions.size()<<'\n';
        for(auto [uid,mask]:positions)out<<uid<<' '<<mask<<'\n';
    }
    out.close();
    return out && MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING);
}
bool saveStock(const std::filesystem::path& dir,const hud::Book& book,const Snapshot& s){
    return saveStock(book.currentSnapshotPath(dir),book.entries,s,book.liveRanch?book.units:std::vector<hud::Individual>{});
}
std::shared_ptr<Snapshot> readStock(const std::filesystem::path& dir,hud::Controls& ui,bool requireUnits){
    ui.stockStamp.clear();
    std::ifstream in(ui.book.currentSnapshotPath(dir));
    std::string tag;int y,m,d,h,min,n;
    if(!(in>>tag>>y>>m>>d>>h>>min>>n) || tag!="DQM4-26482399" || n<1 || n>int(ui.book.entries.size())
       || y<2020 || y>9999 || m<1 || m>12 || d<1 || d>31 || h<0 || h>23 || min<0 || min>59)return {};
    auto s=std::make_shared<Snapshot>();
    for(int i=0;i<n;++i){
        Species id;int record,value;
        if(!(in>>id>>record>>value) || !ui.book.entries.contains(id) || s->inventory.contains(id)
            || record<0 || record>3 || value< -1 || value>99999)return {};
        auto& row=s->inventory[id];row.record=Record(record);if(value>=0)row.owned=value;
    }
    std::string extraTag;int unitCount=0;
    if(ui.book.hasProfile() && !ui.book.liveRanch && (in>>extraTag)){
        if(extraTag!="UNITS" || !(in>>unitCount) || unitCount<1 || unitCount>int(ranch::maxUnits))return {};
        std::vector<hud::Individual> cachedUnits;
        std::set<uint32_t> seen;
        bool ok=true;
        for(int i=0;i<unitCount;++i){
            std::string utag,nickUtf8;
            hud::Individual u{};
            size_t skCount=0;
            if(!(in>>utag>>u.uid>>u.species>>u.party>>u.size>>u.level>>u.plus>>u.unspentSp>>std::quoted(nickUtf8)>>skCount)
               || utag!="UNIT" || !u.uid || !seen.insert(u.uid).second || !ui.book.entries.contains(u.species)
               || u.party<1 || u.party>3 || u.size<0 || u.size>2 || u.level<-1 || u.level==0 || u.level>100
               || u.plus<-1 || u.plus>100 || u.unspentSp<-1 || u.unspentSp>9999 || skCount>3){ok=false;break;}
            u.synced=true;
            u.nickname=field::Pins::fromUtf8(nickUtf8);
            for(size_t k=0;k<skCount;++k){
                std::string sname;int sp=-1;
                if(!(in>>std::quoted(sname)>>sp) || sname.empty() || sp<-1 || sp>200){ok=false;break;}
                u.skills.push_back({field::Pins::fromUtf8(sname),sp});
            }
            if(!ok)break;
            cachedUnits.push_back(std::move(u));
        }
        if(!ok)return {};
        if(in>>extraTag){
            unsigned count=0,used[2]{};
            if(extraTag!="SLOTS" || !(in>>count) || count>8)return {};
            for(unsigned i=0;i<count;++i){
                uint32_t uid;unsigned mask;
                if(!(in>>uid>>mask) || !mask || mask>15)return {};
                auto it=std::find_if(cachedUnits.begin(),cachedUnits.end(),[&](auto& u){return u.uid==uid;});
                if(it==cachedUnits.end() || it->party>2 || it->slotMask || (used[it->party-1]&mask))return {};
                used[it->party-1]|=mask;it->slotMask=mask;
            }
            if(in>>extraTag)return {};
        }
        {
            supplementStock(*s,cachedUnits);
            ui.book.mergeSnapshot(std::move(cachedUnits));
            ui.book.dirty=true;
        }
    }else if(requireUnits)return {};
    wchar_t stamp[40];swprintf_s(stamp,L"快照 %02d/%02d %02d:%02d",m,d,h,min);
    ui.stockStamp=stamp;
    return s;
}
std::shared_ptr<Snapshot> loadStock(const std::filesystem::path& dir,hud::Controls& ui){
    return readStock(dir,ui,false);
}
bool workshopDirectory(const std::filesystem::path&,const std::filesystem::path&);
bool reloadWorkshop(hud::Controls&);
// F10 and a launcher exit end the entire offline session. A WM_CLOSE on a
// tool or a dialog can be just one step back, so it cannot stand in for either.
int offlineLoop(hud::Controls& ui,HANDLE bookExit){
    MSG msg{};
    while(ui.opened()){
        if(bookExit){
            auto result=MsgWaitForMultipleObjectsEx(1,&bookExit,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if(result==WAIT_OBJECT_0){ui.dismiss(false);break;}
            if(result==WAIT_FAILED)return 10;
            if(!PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))continue;
            if(msg.message==WM_QUIT)break;
        }else if(GetMessageW(&msg,nullptr,0,0)<=0)break;
        if(msg.message==WM_SYSKEYDOWN && msg.wParam==VK_F10){ui.dismiss();break;}
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    return 0;
}
int controlTest(){
    hud::Controls ui;
    // Synthetic window messages need deterministic modifiers even when
    // the desktop input state changes while the test window is active.
    auto noModifiers=[](int){return false;};
    ui.keyHeld=noModifiers;
    auto root=std::filesystem::temp_directory_path()/(L"DQM4-click-"+std::to_wstring(GetCurrentProcessId()));
    if(!std::filesystem::create_directory(root))return 10;
    ui.init(root);
    if(ui.flatMap || ui.flatView)return 171;
    if(!ui.hwnd || !ui.book.load("data"))return 11;
    ui.art.load("data");
    for(auto& [id,e]:ui.book.entries)ui.names[id]=e.label;
    auto s=std::make_shared<Snapshot>();
    s->visible={{1,"史莱姆",.5f,.5f}};
    s->inventory[1]={Record::recruited,2};
    ui.show(GetDesktopWindow(),s);
    ui.game=nullptr;
    // Keep the native window responsive during the synchronous test. A long run without
    // pumping messages can leave Windows displaying a stale frame after a resize.
    auto pumpTestWindow=[](){
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            // The test drives the window with SendMessage. Ignore incidental desktop input.
            if((msg.message>=WM_MOUSEFIRST && msg.message<=WM_MOUSELAST) ||
               (msg.message>=WM_KEYFIRST && msg.message<=WM_KEYLAST) || msg.message==WM_TIMER)continue;
            DispatchMessageW(&msg);
        }
    };
    auto click=[&](int x,int y){
        SendMessageW(ui.hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(int(x*ui.zoom),int(y*ui.zoom)));
        pumpTestWindow();
    };
    auto press=[&](int action){
        pumpTestWindow();
        for(const auto& hit:ui.hits)if(hit.action==action){
            auto b=hit.rect;
            click(b.x+b.w/2,b.y+b.h/2);
            return true;
        }
        return false;
    };
    if(!press(ui.inc))return 12;
    if(ui.pins.counts[1]!=3)return 12;
    click(398,105);if(!press(ui.dec))return 13;
    if(ui.tab!=ui.goals || ui.pins.counts[1]!=2)return 13;
    if(!press(ui.settings) || !press(ui.mode+2) || !press(ui.list))return 14;
    if(ui.tab!=ui.settings || ui.opts.mode!=2 || ui.opts.list)return 14;
    if(!press(ui.gamePage) || !ui.adjusting())return 193;
    {
        auto slide=[&](UINT event,hud::AdjustmentScale scale,int value){
            int x=int(std::lround(scale.position(value)*ui.zoom)),y=int(std::lround(scale.y*ui.zoom));
            SendMessageW(ui.hwnd,event,event==WM_LBUTTONUP?0:MK_LBUTTON,MAKELPARAM(x,y));
            pumpTestWindow();
        };
        slide(WM_LBUTTONDOWN,hud::ringScale,0);
        if(ui.cooldownValue()!=0 || ui.opts.ringMinutes!=30)return 194;
        slide(WM_MOUSEMOVE,hud::ringScale,12);
        slide(WM_LBUTTONUP,hud::ringScale,12);
        if(ui.opts.ringMinutes!=12 || ui.draggingSlider || GetCapture()==ui.hwnd)return 195;
        slide(WM_LBUTTONDOWN,hud::ringScale,0);
        SendMessageW(ui.hwnd,WM_CANCELMODE,0,0);
        if(ui.cooldownValue()!=12 || ui.draggingSlider)return 196;
        slide(WM_LBUTTONDOWN,hud::curveScale,50);
        slide(WM_LBUTTONUP,hud::curveScale,50);
        hud::Options saved;saved.load(root/L"display.ini");
        if(saved.curvePct!=50 || saved.ringMinutes!=12 || ui.ringLink.view || ui.flatView)return 197;
        if(!press(ui.setRingMinutes) || ui.opts.ringMinutes!=0 || !press(ui.displayPage) || ui.adjusting())return 198;
    }
    if(!press(ui.editTags) || !ui.editLabels)return 93;
    click(331,357); // 生命树之根
    if(ui.currentTag!=hud::Tag::root || !press(ui.tagFormat))return 94;
    if(ui.opts.styles[int(hud::Tag::root)].format!=0 || ui.opts.styles[int(hud::Tag::flower)].format!=-1)return 95;
    if(!press(ui.restoreTag))return 96;
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_ESCAPE,0);
    if(ui.editLabels || !ui.opened() || !press(ui.nearby) || !press(ui.quickMode) || !ui.quickOpen)return 97;
    if(!press(ui.mode) || ui.quickOpen || ui.opts.mode!=0)return 98;
    click(315,105);
    if(ui.tab!=ui.dex || !IsWindowVisible(ui.search))return 16;
    SetWindowTextW(ui.search,L"史莱姆");
    if(ui.query!=L"史莱姆")return 17;
    SetWindowTextW(ui.search,L"杀戮机器");
    if(ui.ids.empty() || ui.ids.front()!=10029)return 19;
    if(!press(ui.inc))return 20;
    if(ui.pins.counts[10029]!=1)return 20;
    if(!press(ui.detail))return 22;
    if(ui.selected!=10029)return 22;
    if(!press(ui.chooseRecipe))return 23;
    if(!ui.book.chosen.contains(10029))return 23;
    if(!press(ui.goals) || !press(ui.routes))return 21;
    if(ui.tab!=ui.routes || ui.book.lines.empty())return 21;
    click(315,105);
    if(ui.tab!=ui.dex || !IsWindowVisible(ui.search))return 199;
    auto cycleTab=[&](int target){
        SendMessageW(ui.hwnd,WM_KEYDOWN,VK_TAB,0);
        return ui.tab==target && IsWindowVisible(ui.search);
    };
    if(!cycleTab(ui.skills))return 18;
    ui.keyHeld=[](int key){return key==VK_SHIFT;};
    if(!cycleTab(ui.dex))return 200;
    ui.keyHeld=noModifiers;
    if(!cycleTab(ui.skills))return 18;
    if(!press(ui.filter) || !ui.filterOpen || !press(ui.setSkillSource+4) || ui.skillIds.size()!=7)return 33;
    click(96,214);
    if(ui.filterOpen || ui.previewSkill!=ui.skillIds.front())return 34;
    if(!press(ui.filter) || !press(ui.clearFilter) || ui.skillIds.size()!=318)return 35;
    if(!press(ui.setEffect+1) || !press(ui.setScope+1) || ui.skillIds.size()!=34)return 41;
    if(!press(ui.clearFilter) || ui.skillIds.size()!=318)return 42;
    SetWindowTextW(ui.search,L"群奶");
    if(ui.skillIds.size()!=34 || !ui.skillMatches.at(ui.previewSkill).wild)return 43;
    if(!press(ui.sortMenu) || !ui.sortOpen || ui.filterOpen || !press(ui.setSort+ui.leastSP))return 51;
    if(ui.art.talentOrder.at(ui.previewSkill)!=L"白龙王" || ui.skillIds.size()!=34)return 52;
    if(!press(ui.sortMenu))return 53;
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_DOWN,0);
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_RETURN,0);
    if(ui.sortOpen || ui.skillSort!=ui.leastMP || !press(ui.sortMenu))return 54;
    SendMessageW(ui.search,WM_KEYDOWN,VK_ESCAPE,0);
    if(ui.sortOpen || !ui.opened() || !press(ui.sortMenu) || !press(ui.setSort+ui.recommended))return 55;
    if(!press(ui.filter))return 56;
    SetWindowTextW(ui.search,L"");
    SendMessageW(ui.search,WM_KEYDOWN,VK_ESCAPE,0);
    if(ui.filterOpen || !ui.opened())return 36;
    auto moveMouse=[&](int x,int y){
        SendMessageW(ui.hwnd,WM_MOUSEMOVE,0,MAKELPARAM(int(x*ui.zoom),int(y*ui.zoom)));
    };
    click(96,214);moveMouse(270,280);
    if(!ui.skillLocked || ui.previewSkill!=ui.skillIds.front())return 37;
    moveMouse(545,207);
    if(ui.art.hoverStep!=1 || ui.art.talentOrder.at(ui.previewSkill)!=L"史莱姆源力")return 38;
    moveMouse(750,241);
    if(ui.art.hoverStep!=7)return 39;
    SendMessageW(ui.hwnd,WM_MOUSELEAVE,0,0);
    if(ui.art.hoverStep!=-1)return 40;
    s->inventory[10129]={Record::recruited,1};
    SetWindowTextW(ui.search,L"我想要全体回血");
    if(ui.skillIds.size()!=34 || ui.art.talentOrder.at(ui.previewSkill)!=L"全体恢复")return 44;
    click(96,214);
    if(!ui.skillLocked || !press(ui.searchSkillOwners) || ui.ids.size()!=4)return 45;
    if(!press(ui.sortMenu) || !press(ui.setSort+ui.dexRanch) || ui.ids.front()!=10129)return 57;
    if(!press(ui.sortMenu) || !press(ui.filter) || ui.sortOpen || !ui.filterOpen)return 58;
    if(!press(ui.clearFilter) || !press(ui.filter) || ui.sortMode!=ui.dexRanch || ui.ids.size()!=4)return 59;
    wchar_t actual[80]{};
    GetWindowTextW(ui.search,actual,80);
    if(std::wstring_view(actual)!=L"全体恢复" || !press(ui.detail))return 46;
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_ESCAPE,0);
    if(ui.tab!=ui.dex || ui.selected || !IsWindowVisible(ui.search))return 47;
    SendMessageW(ui.search,WM_KEYDOWN,VK_ESCAPE,0);
    GetWindowTextW(ui.search,actual,80);
    if(ui.tab!=ui.skills || !ui.skillLocked || ui.skillSort!=ui.recommended || ui.sortMode!=0 ||
       std::wstring_view(actual)!=L"我想要全体回血")return 48;
    if(!press(ui.findPlace) || ui.selected!=10129 || ui.infoMode!=ui.habitats)return 49;
    if(!press(ui.detail) || ui.tab!=ui.skills || !ui.skillLocked || !ui.history.empty())return 50;
    SetWindowTextW(ui.search,L"");
    s->inventory.erase(10129);
    // Exercise keyboard selection and replacement against the same native controls as F10.
    ui.act(ui.dex);SetWindowTextW(ui.search,L"杀戮机器");
    SendMessageW(ui.search,WM_KEYDOWN,VK_DOWN,0);
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_RETURN,0);
    if(!ui.locked || ui.previewId!=10029 || !press(ui.detail) || !press(ui.startBindSkill))return 60;
    SendMessageW(ui.search,WM_KEYDOWN,VK_DOWN,0);
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_DOWN,0);
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_RETURN,0);
    moveMouse(70,211);
    if(!ui.skillLocked || ui.previewSkill!=ui.skillIds.at(1))return 61;
    for(int i=0;i<3;++i){
        click(80,210+66*i);
        if(!press(ui.toggleSkillGoal))return 62;
    }
    auto savedBuild=ui.pins.monsterSkills.at(10029);
    click(80,409);
    if(!press(ui.toggleSkillGoal) || ui.replacement.empty())return 63;
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_ESCAPE,0);
    if(!ui.replacement.empty() || !ui.opened() || ui.pins.monsterSkills.at(10029)!=savedBuild)return 64;
    if(!press(ui.toggleSkillGoal))return 65;
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_DOWN,0);
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_RETURN,0);
    if(ui.pins.monsterSkills.at(10029)==savedBuild || !press(ui.undoWish) || ui.pins.monsterSkills.at(10029)!=savedBuild)return 66;
    if(!press(ui.finishBindSkill) || !press(ui.remove) || !press(ui.undoWish) || ui.pins.monsterSkills.at(10029)!=savedBuild)return 67;
    ui.act(ui.routes);
    if(!press(ui.showTraining) || !ui.trainingOpen || ui.book.training.empty())return 101;
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_ESCAPE,0);
    if(ui.trainingOpen || !ui.opened() || !press(ui.showTraining) || !press(ui.openTrainingRow))return 102;
    if(ui.trainingOpen || !ui.routeFocusOnly || ui.routeRowMap.empty() || !press(ui.toggleRouteFocus))return 103;
    if(!press(ui.prefer) || !ui.preferenceOpen)return 68;
    if(ui.estimates[ui.book.preference].missing!=ui.book.plan.unmet)return 104;
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_ESCAPE,0);
    if(ui.preferenceOpen || !ui.opened() || !press(ui.prefer) || !press(ui.setPreference+2) || ui.book.preference!=2)return 69;
    click(60,105);click(380,155);click(389,203);
    if(ui.tab!=ui.medals || ui.tracked!=1)return 24;
    click(777,32);
    if(ui.opened())return 15;
    Snapshot sample{};sample.inField=true;sample.inventory[10029]={Record::recruited,3};
    if(saveStock(root,ui.book,sample))return 25;
    sample.origin=Origin::steam;
    if(!saveStock(root,ui.book,sample))return 26;
    auto cached=loadStock(root,ui);
    if(!cached || cached->lookup(10029).owned!=3 || cached->lookup(10030).owned)return 27;
    ui.offline=true;ui.tab=ui.nearby;ui.show(GetDesktopWindow(),cached);
    if(ui.ids.size()!=1 || ui.ids.front()!=10029)return 28;
    // Exercise local profile switching, individual confirmation, and save isolation in native window.
    if(!press(ui.profileMenu) || !ui.profileOpen || !press(ui.setProfile+1) || ui.book.activeSlot!=1)return 85;
    {
        hud::Individual sampleUnit;
        sampleUnit.species=10029;sampleUnit.synced=true;sampleUnit.uid=99;sampleUnit.party=3;
        sampleUnit.size=1;sampleUnit.level=8;sampleUnit.unspentSp=10;sampleUnit.skills={{L"史莱姆源力",0}};
        ui.book.units.push_back(sampleUnit);
        ui.openPage(ui.openPartyPage);pumpTestWindow();
        if(!ui.inAdvisor() || !ui.partyView)return 101;
        if(!press(ui.advisorSingle) || !ui.advisor.current() || !press(ui.buildLock) || !ui.advisor.locked)return 101;
        if(!press(ui.buildLock) || !press(ui.partyToggle) || !press(ui.buildRoles) || !ui.roleView)return 102;
        if(!press(ui.huntSetup) || !press(ui.huntRegion) || !ui.exploration.regionSelected(0) ||
           !press(ui.huntRegion) || ui.exploration.regionSelected(0) || !press(ui.huntArea) || !press(ui.huntTime) ||
           !press(ui.huntLimit) || !press(ui.huntLimit) || !press(ui.huntPreview) || !ui.previewG ||
           !press(ui.huntPreview))return 106;
        // Wheel scroll in Game Progress must stay in Party advisor and page sub-zones.
        ui.act(ui.next);
        if(!ui.inAdvisor() || !ui.exploring || ui.exploration.page!=1)return 110;
        ui.act(ui.prev);
        if(!ui.inAdvisor() || ui.exploration.page!=0)return 110;
        for(uint32_t n=1;n<8;++n){
            sampleUnit.uid=99+n;ui.book.units.push_back(sampleUnit);
        }
        if(!press(ui.huntBreed) || !press(ui.partyToggle) || !ui.partyView || !press(ui.partyCost) || ui.squad.budget!=1 || !press(ui.partyScene) ||
           !press(ui.partyRow) || ui.squad.row<0)return 104;
        // Wheel scroll in Party roster must stay in Party advisor and advance selection.
        ui.act(ui.next);
        if(!ui.inAdvisor() || !ui.partyView || ui.squad.row!=1)return 111;
        if(!press(ui.huntParty) || !ui.squad.withCatch || !press(ui.huntList) || !ui.showHunt || !press(ui.huntList) ||
           !press(ui.huntParty) || ui.squad.withCatch || !ui.squad.plan().catches.empty())return 107;
        if(!press(ui.partyAdopt) || !ui.squad.adopted || !ui.squad.checklist || !press(ui.partySteps) || ui.squad.checklist ||
           !press(ui.partyUndo) || ui.squad.adopted || !press(ui.advisorSingle) || ui.partyView)return 105;
        auto beforePreview=ui.pins.monsterSkills;
        if(!press(ui.buildFilter) || !press(ui.buildSelect) || !press(ui.trailBuildPreview) ||
           ui.pins.monsterSkills!=beforePreview || !ui.desk.proposal)return 108;
        using Desk=hud::TrailDesk;
        auto& d=ui.desk;
        auto tap=[&](Desk::Command cmd,int index=0){
            pumpTestWindow();
            for(auto& l:d.links)if(l.cmd==cmd && l.index==index && l.rect.w>0 && l.rect.h>0){
                auto b=l.rect;
                SendMessageW(d.window,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(int((b.x+b.w/2)*d.dpi),int((b.y+b.h/2)*d.dpi)));
                pumpTestWindow();return true;
            }
            return false;
        };
        if(!ui.inAdvisor() || !ui.trailView || !d.opened() || !ui.opened())return 113;
        if(!tap(Desk::myParty) || !d.partyPanel)return 176;
        SendMessageW(d.window,WM_KEYDOWN,VK_ESCAPE,0);
        if(d.partyPanel || !tap(Desk::skillPlan) || d.page.tab!=10 || !tap(Desk::section,0))return 177;
        // A pan that starts inside a card moves only the canvas. The first
        // click after releasing the mouse must use the updated hit boxes.
        pumpTestWindow();
        auto face=d.card(ui.itinerary.focus);
        auto point=[&](int x,int y){return MAKELPARAM(int(x*d.dpi),int(y*d.dpi));};
        const int px=face.x+face.w/2,py=face.y+face.h/3;
        const auto selected=ui.itinerary.focus;
        const auto origin=d.dx;
        if(!d.hit(px,py) || d.hit(px,py)->cmd!=Desk::selectNode)return 172;
        SendMessageW(d.window,WM_LBUTTONDOWN,MK_LBUTTON,point(px,py));
        SendMessageW(d.window,WM_MOUSEMOVE,MK_LBUTTON,point(px+29,py-10));
        UpdateWindow(d.window);
        if(!d.dragging || !d.pan.dc || ui.itinerary.focus!=selected)return 173;
        SendMessageW(d.window,WM_LBUTTONUP,0,point(px+29,py-10));
        if(d.dragging || d.pressed || d.pan.dc || std::abs(d.dx-origin-29.f)>2 ||
           !d.hit(px+29,py-10) || d.hit(px+29,py-10)->cmd!=Desk::selectNode)return 174;
        if(!tap(Desk::fit))return 175;
        if(!tap(Desk::showTasks) || !d.tasksOpen || !tap(Desk::taskFilter,hud::TrailWork::train) ||
           d.taskKind!=hud::TrailWork::train)return 157;
        SendMessageW(d.window,WM_KEYDOWN,VK_ESCAPE,0);pumpTestWindow();
        if(d.tasksOpen || !tap(Desk::aimMenu) || !tap(Desk::changeDepth,hud::Trail::speciesOnly) ||
           !d.pendingEdit || !tap(Desk::discardPreview) || d.pendingEdit || d.page.tab!=7)return 158;
        if(!tap(Desk::changeDepth,hud::Trail::speciesOnly) || !tap(Desk::applyPreview) ||
           ui.itinerary.depth()!=hud::Trail::speciesOnly || !tap(Desk::undo) ||
           ui.itinerary.depth()==hud::Trail::speciesOnly || ui.pins.monsterSkills!=beforePreview)return 159;
        if(!tap(Desk::applySkills,int(ui.advisor.current()->target)) || d.changed(ui) ||
           ui.pins.monsterSkills==beforePreview || !tap(Desk::pin) || !ui.trailFixed)return 156;
        if(!tap(Desk::section,1) || d.page.tab!=1 || !tap(Desk::skill) || d.page.talent.empty())return 118;
        SendMessageW(d.window,WM_KEYDOWN,VK_ESCAPE,0);
        if(!ui.trailView || !ui.trailFixed || ui.itinerary.focus!=0 || !d.page.talent.empty() || d.page.tab!=1)return 119;
        auto initial=d.scale;
        if(!tap(Desk::plus) || d.scale<=initial || !tap(Desk::fit))return 145;
        if(!tap(Desk::redo) || ui.trailFixed || ui.storedTrail.nodes.empty())return 114;
        SendMessageW(d.window,WM_KEYDOWN,VK_ESCAPE,0);
        if(ui.trailView || !press(ui.trailHome) || !tap(Desk::saved) || !ui.trailFixed ||
           !tap(Desk::pin) || !ui.storedTrail.nodes.empty())return 115;
        if(!tap(Desk::editor) || !IsWindowVisible(d.filter))return 151;
        auto original=ui.pins.monsterSkills;
        SetWindowTextW(d.filter,L"mp提升2");pumpTestWindow();
        if(d.term!=L"mp提升2" || !tap(Desk::changeSkill) || d.revisions.empty() || !d.changed(ui))return 152;
        if(!tap(Desk::undo) || d.changed(ui) || !tap(Desk::editor) || !tap(Desk::changeSkill))return 153;
        if(ui.pins.monsterSkills!=original || !tap(Desk::applySkills) || d.changed(ui))return 154;
        field::Pins roundtrip;roundtrip.load(root/L"targets.txt");roundtrip.loadSkills(root/L"skills.txt");
        if(roundtrip.monsterSkills==original || roundtrip.monsterSkills!=ui.pins.monsterSkills)return 155;
        if(!tap(Desk::leave) || d.opened() || !ui.opened())return 116;
        if(!ui.inAdvisor() || ui.partyView)return 117;
        if(!press(ui.advisorDex) || ui.advisorOpen || ui.tab!=ui.dex || !ui.selected)return 109;
        // Returning from Dex must restore the Party advisor tab.
        ui.act(ui.back);
        if(!ui.inAdvisor())return 112;
        ui.act(ui.showRanch);
        ui.book.units.clear();
    }
    if(!press(ui.monsterUnits) || ui.infoMode!=ui.monsterUnits)return 86;
    if(!press(ui.unitAdd) || ui.book.units.size()!=1)return 87;
    if(!press(ui.unitReserve) || ui.book.reserve(10029)!=1 || ui.book.usable(10029,*cached)!=2)return 88;
    if(!press(ui.unitAddInnate) || ui.book.units.front().skills.size()!=1)return 89;
    if(!press(ui.unitSkillSpMore) || !press(ui.unitSkillSpMore) || ui.book.units.front().skills.front().sp!=10)return 90;
    if(!press(ui.profileMenu) || !press(ui.setProfile+2) || ui.book.activeSlot!=2 || !ui.book.units.empty() || ui.book.reserve(10029)!=0)return 91;
    if(!press(ui.profileMenu) || !press(ui.setProfile+0) || ui.book.activeSlot!=0)return 92;
    for(float scale:{.75f,1.f,1.25f,1.5f}){
        ui.opts.panelZoom=scale;ui.applyWindowZoom(GetDesktopWindow(),false);
        ui.openPage(ui.nearby);
        if(!press(ui.showRanch) || !IsWindowVisible(ui.search))return 80;
        SetWindowTextW(ui.search,L"不存在的怪物");
        if(!ui.ids.empty() || !press(ui.clearSearch) || ui.ids.size()!=1)return 81;
        SetWindowTextW(ui.search,L"#29");
        if(!press(ui.reserveMore) || ui.book.usable(10029,*cached)!=2)return 82;
        if(!press(ui.showReserves) || ui.ids.size()!=1 || !press(ui.reserveLess) || !ui.ids.empty())return 83;
        if(!press(ui.showRanch) || ui.ids.size()!=1 || ui.book.reserve(10029))return 84;
        SetWindowTextW(ui.search,L"");
        ui.openPage(ui.skills);SetWindowTextW(ui.search,L"群奶");
        auto failed=[&](int code){
            std::wcout<<L"control test "<<code<<L" scale="<<scale<<L" zoom="<<ui.zoom<<L" tab="<<ui.tab
                <<L" sort="<<ui.sortOpen<<L" hits="<<ui.hits.size()<<L" query="<<ui.skillQuery
                <<L" results="<<ui.skillIds.size()<<std::endl;
            return code;
        };
        if(ui.skillIds.size()!=34)return failed(70);
        if(!press(ui.sortMenu) || !press(ui.setSort+ui.acquisition) || ui.skillIds.size()!=34 || ui.skillCosts.size()!=318)return failed(105);
        if(!press(ui.sortMenu) || !ui.sortOpen)return failed(74);
        if(!press(ui.setSort+ui.leastSP))return failed(75);
        if(ui.skillSort!=ui.leastSP || ui.sortOpen || ui.skillIds.size()!=34)return failed(76);
        click(87,211);moveMouse(85,277);
        if(!ui.skillLocked || ui.previewSkill!=ui.skillIds.front())return failed(71);
        if(!press(ui.toggleSkillGoal) || ui.pins.skills.size()!=1)return failed(72);
        if(!press(ui.undoWish) || !ui.pins.skills.empty())return failed(77);
        SetWindowTextW(ui.search,L"无此技能名称");
        if(!ui.skillIds.empty() || !press(ui.clearSearch) || !ui.skillQuery.empty() || GetWindowTextLengthW(ui.search))return failed(73);
    }
    {
        using D=hud::TrailDesk;
        ui.pins={};ui.book.dirty=true;
        ui.openPage(ui.dex);SetWindowTextW(ui.search,L"微笑蜥蜴");
        ui.populate();pumpTestWindow();
        SendMessageW(ui.hwnd,ui.openPageMessage,ui.openTreePage,0);pumpTestWindow();
        auto& d=ui.desk;
        if(!d.opened() || !d.picker.active || !IsWindowVisible(d.finder) || IsWindowVisible(ui.hwnd))return 111;
        auto deskClick=[&](D::Command cmd,int index=INT_MIN){
            UpdateWindow(d.window);
            for(const auto& link:d.links)if(link.cmd==cmd && (index==INT_MIN || link.index==index)){
                auto b=link.rect;
                SendMessageW(d.window,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(int((b.x+b.w/2)*d.dpi),int((b.y+b.h/2)*d.dpi)));
                pumpTestWindow();return true;
            }
            return false;
        };
        using Picker=hud::TrailPicker;
        if(!deskClick(D::pickGroup,Picker::team) || d.picker.group!=Picker::team || IsWindowVisible(d.finder))return 121;
        auto chooseTeam=[&](int style,int tier){
            return deskClick(D::buildPreset,-2) && deskClick(D::buildPreset,style) &&
                deskClick(D::buildPreset,4+tier) && deskClick(D::buildPreset,8);
        };
        auto showGuide=[&](){
            return (d.picker.teams.presets || deskClick(D::buildPreset,-2)) && deskClick(D::manageTeam);
        };
        if(!chooseTeam(0,3) || !deskClick(D::buildRow,2) || !deskClick(D::buildEditing,1) ||
           !deskClick(D::buildPart,1) || !deskClick(D::buildEdit,1) || !IsWindowVisible(d.finder))return 181;
        SetWindowTextW(d.finder,L"贝霍玛拉");pumpTestWindow();
        if(d.picker.teams.choices.empty() || d.picker.teams.query!=L"贝霍玛拉")return 182;
        SendMessageW(d.finder,WM_KEYDOWN,VK_ESCAPE,0);pumpTestWindow();
        if(IsWindowVisible(d.finder) || !d.picker.active || d.picker.teams.edit>=0 ||
           !deskClick(D::buildSource) || !deskClick(D::forgePick,0) || d.picker.teams.forge.path.size()!=2)return 183;
        SendMessageW(d.window,WM_KEYDOWN,VK_BACK,0);pumpTestWindow();
        if(d.picker.teams.forge.path.size()!=1)return 184;
        SendMessageW(d.window,WM_KEYDOWN,VK_ESCAPE,0);pumpTestWindow();
        if(!d.picker.active || d.picker.teams.forge.active() || !deskClick(D::buildSupply) ||
           !d.picker.teams.shopping || !deskClick(D::supplyItem,12) || d.picker.row!=0 || d.picker.teams.shopping)return 185;
        if(!deskClick(D::buildGrowth,4) || !deskClick(D::buildGrowth,1) || !deskClick(D::buildApply,0) ||
           d.picker.teams.draft.slots[0].species!=10132 || !deskClick(D::buildUndo) || d.picker.teams.draft.slots[0].species!=10317)return 186;
        if(!deskClick(D::teamMode,1) || !chooseTeam(2,3) || !deskClick(D::teamMode,3) || !deskClick(D::progress) ||
           !d.progressPanel || !deskClick(D::cancelProgress) || !d.picker.active || d.picker.teams.arch!=2 ||
           !deskClick(D::teamMode,1) || !showGuide() ||
           ui.trailView || !ui.inAdvisor() || !ui.stageView || ui.stageArchIdx!=2)return 122;
        SendMessageW(ui.hwnd,WM_KEYDOWN,VK_ESCAPE,0);pumpTestWindow();
        if(!d.opened() || !d.picker.active || !d.picker.teams.stage || d.picker.teams.arch!=2)return 123;
        if(!showGuide() || ui.trailView || !ui.progressOrigin)return 157;
        SendMessageW(ui.hwnd,WM_CLOSE,0,0);pumpTestWindow();
        if(!d.opened() || !d.picker.active || !d.picker.teams.stage || d.picker.teams.arch!=2)return 158;
        SendMessageW(ui.hwnd,ui.openPageMessage,ui.openTreeRanch,0);pumpTestWindow();
        if(d.picker.group!=Picker::ranch || !IsWindowVisible(d.finder))return 124;
        SetWindowTextW(d.finder,L"史莱姆");pumpTestWindow();
        if(!deskClick(D::manageRanch) || !ui.inRanch() || !IsWindowVisible(ui.search) || ui.ranchQuery!=L"史莱姆")return 125;
        SendMessageW(ui.search,WM_KEYDOWN,VK_ESCAPE,0);pumpTestWindow();
        if(!d.opened() || !d.picker.active || d.picker.group!=Picker::ranch ||
           d.picker.query!=L"史莱姆" || GetWindowTextLengthW(d.finder)!=3)return 126;
        if(!deskClick(D::pickGroup,Picker::all) || !d.picker.query.empty() || GetWindowTextLengthW(d.finder))return 127;
        SetWindowTextW(d.finder,L"危笑蜥蜴");pumpTestWindow();
        if(d.picker.picked()!=10263)return 112;
        SendMessageW(d.finder,WM_KEYDOWN,VK_RETURN,0);pumpTestWindow();
        if(!d.opened() || d.picker.active || IsWindowVisible(d.finder) || ui.itinerary.nodes.size()<3 ||
           ui.itinerary.nodes[0].id!=10263 || !ui.pins.counts.empty())return 113;
        const auto original=ui.itinerary;
        auto modalOpen=[&](){return d.progressPanel && ui.trailView && d.opened() &&
            !IsWindowVisible(ui.hwnd) && !ui.progressOrigin && ui.opened();};
        if(!deskClick(D::progress) || !modalOpen() || !deskClick(D::progressRegion,0) ||
           !deskClick(D::progressAll) || !d.progressPanel->draft.regionSelected(0))return 151;
        SendMessageW(d.window,WM_CLOSE,0,0);pumpTestWindow();
        if(d.progressPanel || !d.opened() || !ui.itinerary.samePlan(original))return 152;
        if(!deskClick(D::progress) || !modalOpen() || !deskClick(D::setProgressTime,1))return 153;
        SendMessageW(d.window,WM_KEYDOWN,VK_ESCAPE,0);pumpTestWindow();
        if(d.progressPanel || !d.opened() || !ui.itinerary.samePlan(original))return 154;
        if(!deskClick(D::showTasks) || !deskClick(D::progress) || !modalOpen() ||
           !deskClick(D::setProgressTime,2) || !deskClick(D::applyProgress) || d.progressPanel || !d.opened() ||
           !d.tasksOpen || ui.trailSettings().time!=2 || !ui.itinerary.samePlan(original))return 155;
        if(!deskClick(D::showTasks))return 156;
        if(!deskClick(D::returnResults) || !d.picker.active || d.picker.picked()!=10263)return 114;
        if(!deskClick(D::clearFind) || d.picker.results.size()!=580)return 115;
        SetWindowTextW(d.finder,L"#29");pumpTestWindow();
        if(!deskClick(D::pickTarget) || ui.itinerary.nodes[0].id!=10029)return 116;
        if(!deskClick(D::resumeRecent) || ui.itinerary.nodes[0].id!=10263)return 117;
        if(!deskClick(D::leave) || ui.trailView || !IsWindowVisible(ui.hwnd) || ui.tab!=ui.dex ||
           !IsWindowVisible(ui.search) || ui.query!=L"微笑蜥蜴")return 118;
        if(!press(ui.trailHome) || !ui.trailView || d.picker.active)return 119;
        SendMessageW(d.window,WM_CLOSE,0,0);pumpTestWindow();
        if(ui.trailView || ui.opened() || IsWindowVisible(ui.hwnd))return 120;
        ui.startOffline(ui.dex,cached);pumpTestWindow();
        if(!IsWindowVisible(ui.search))return 201;
        ui.keyHeld=[](int key){return key==VK_CONTROL;};
        SendMessageW(ui.search,WM_KEYDOWN,'B',0);pumpTestWindow();
        ui.keyHeld=noModifiers;
        if(!ui.trailView || !d.opened() || !d.lineup.visible || d.lineup.page!=hud::LineupPage::overview)return 202;
        SendMessageW(d.window,WM_CLOSE,0,0);pumpTestWindow();
        if(ui.opened())return 203;
        // A launcher entry has no underlying journal, including after a trip
        // through the ranch/party tools. Esc backs out in order, X exits.
        for(int entry:{ui.openTreePage,ui.openTreeRanch,ui.openTreeTeam}){
            ui.itinerary={};ui.storedTrail={};d.reset();d.picker={};
            ui.startOffline(entry,cached);pumpTestWindow();
            if(!ui.treeIsRoot || !ui.trailView || !d.opened() || IsWindowVisible(ui.hwnd) ||
               std::wstring_view(ui.treeReturnLabel())!=L"关闭合成树")return 159;
            if(entry==ui.openTreePage){
                if(!deskClick(D::pickTarget) || !d.picker.returnable || !ui.treeIsRoot)return 160;
                SendMessageW(d.window,WM_KEYDOWN,VK_ESCAPE,0);pumpTestWindow();
                if(!d.picker.active || !d.opened() || IsWindowVisible(ui.hwnd))return 161;
            }else{
                if(!(entry==ui.openTreeTeam?showGuide():deskClick(D::manageRanch)) ||
                   !ui.progressOrigin || !IsWindowVisible(ui.hwnd))return 162;
                SendMessageW(ui.hwnd,WM_CLOSE,0,0);pumpTestWindow();
                if(!ui.treeIsRoot || !d.opened() || IsWindowVisible(ui.hwnd))return 163;
                if(entry==ui.openTreeTeam && d.picker.teams.presets && !deskClick(D::buildPreset,-1))return 163;
            }
            SendMessageW(d.window,WM_KEYDOWN,VK_ESCAPE,0);pumpTestWindow();
            if(ui.opened() || ui.trailView || IsWindowVisible(ui.hwnd))return 164;
        }
        ui.startOffline(ui.openTreePage,cached);pumpTestWindow();
        SendMessageW(ui.hwnd,ui.openPageMessage,ui.dex,0);pumpTestWindow();
        if(ui.treeIsRoot || ui.tab!=ui.dex || !IsWindowVisible(ui.hwnd) || ui.trailView)return 165;
        if(!press(ui.trailHome) || !d.opened() || ui.treeIsRoot)return 166;
        if(!deskClick(d.picker.active?D::cancelBrowse:D::leave) || !IsWindowVisible(ui.hwnd))return 167;
        // The very same modal that X cancels must not absorb a tray exit.
        ui.act(ui.trailOpen,10263);pumpTestWindow();
        const auto oldTime=ui.trailSettings().time;
        if(!deskClick(D::progress) || !modalOpen() || !deskClick(D::setProgressTime,1))return 168;
        wire::Handle exitRequest(CreateEventW(nullptr,TRUE,TRUE,nullptr));
        if(!exitRequest.h || offlineLoop(ui,exitRequest.h) || ui.opened() || ui.trailView || d.progressPanel ||
           ui.trailSettings().time!=oldTime)return 169;
        ui.startOffline(ui.dex,cached);pumpTestWindow();
        if(!IsWindowVisible(ui.hwnd) || d.opened() || ui.treeIsRoot)return 170;
    }
    for(int target=ui.nearby;target<=ui.settings;++target){
        SendMessageW(ui.hwnd,ui.openPageMessage,target,0);
        if(ui.tab!=target || !ui.opened() || ui.requestedTab)return 30;
    }
    SendMessageW(ui.hwnd,ui.openPageMessage,ui.close,0);
    if(ui.tab!=ui.settings || !ui.opened())return 31;
    ui.offline=false;
    SendMessageW(ui.hwnd,ui.openPageMessage,ui.skills,0);
    if(ui.requestedTab!=ui.skills)return 32;
    ui.dismiss(false);
    std::ofstream(root/L"ranch.txt")<<"DQM4-26482399 2026 12 24 1 1 1";
    if(loadStock(root,ui))return 29;
    {
        namespace sr=hud::shared_ranch;
        auto hub=root/L"hub",a=root/L"old",b=root/L"new";
        if(!sr::prepare(a) || !sr::prepare(b) || !ui.book.saveActiveAuto(a,11,L"A"))return 141;
        auto file=ui.book.snapshotPath(a,0,11);
        hud::Individual u{};u.synced=true;u.uid=23;u.species=10029;u.level=9;u.party=3;u.size=1;
        auto open=[&](const auto& dir){
            ui.book.loadProfile(dir);
            return sr::offline(dir,hub,ui,loadStock);
        };
        auto absent=u;absent.uid=31;absent.species=10046;absent.party=2;absent.slotMask=12;
        u.party=1;u.slotMask=4;
        if(!saveStock(file,ui.book.entries,sample,{u,absent}) || !open(a))return 149;
        auto recovered=open(b);
        if(!recovered || recovered->lookup(10046).owned!=1 || recovered->lookup(10029).owned!=3)return 150;
        if(!ui.book.findUnit(23) || ui.book.findUnit(23)->slotMask!=4 ||
           !ui.book.findUnit(31) || ui.book.findUnit(31)->slotMask!=12)return 178;
        if(!saveStock(file,ui.book.entries,sample,{u}) || !sr::publish(hub,file) || !open(a) || !open(b) ||
           ui.book.autoSaveHash!=11 || ui.book.units.size()!=1 || ui.book.units.front().uid!=23)return 142;
        std::ofstream(file)<<"DQM4-26482399 2020 1 1 0 0 1\n10029 3 1\n";
        auto latest=open(a);
        if(!latest || latest->lookup(10029).owned!=3 || ui.book.units.size()!=1)return 143;
        sr::Session session{hub};
        session.observe(22,L"B",1);
        if(open(a) || ui.book.autoSaveHash!=22 || !ui.book.units.empty())return 144;
        auto second=ui.book.snapshotPath(b,0,22);
        u.uid=24;
        if(!saveStock(second,ui.book.entries,sample,{u}) || !sr::publish(hub,second) ||
           !open(a) || ui.book.units.size()!=1 || ui.book.units.front().uid!=24)return 145;
        std::ofstream(hub/second.filename())<<"DQM4-26482399 2099 1 1 0 0 1\n10029 3 5\nUNITS 1\n";
        if(!open(b) || ui.book.units.size()!=1 || ui.book.units.front().uid!=24)return 146;
        if(!ui.book.saveActiveSlot(a,1))return 147;
        std::filesystem::last_write_time(a/L"profile.ini",sr::stamp(hub/L"profile.ini")+std::chrono::seconds(1));
        if(open(a) || ui.book.activeSlot!=1 || ui.book.autoSaveHash)return 148;
        // A workshop refresh is local to this save. Broken and count-only
        // snapshots cannot replace a previously confirmed roster.
        auto temp=hub/L"team-workshop";
        if(!workshopDirectory(hub,temp) || !ui.book.loadProfile(temp,hub))return 187;
        ui.offline=true;ui.workshopRoot=hub;ui.directory=temp;
        u.party=1;u.size=1;u.uid=41;u.skills={{L"气息",3}};u.unspentSp=10;
        auto snapshotFile=ui.book.currentSnapshotPath(hub);
        if(!saveStock(snapshotFile,ui.book.entries,sample,{u}) || !reloadWorkshop(ui) ||
           !ui.book.findUnit(41) || ui.journey.file.parent_path()!=hub || ui.trailPath.parent_path()!=temp)return 188;
        auto before=ui.frozen;auto stamp=ui.stockStamp;
        std::ofstream(snapshotFile)<<"DQM4-26482399 2099 1 1 0 0 1\n10029 3 1\nUNITS 1\nUNIT";
        if(reloadWorkshop(ui) || ui.frozen!=before || ui.stockStamp!=stamp || !ui.book.findUnit(41))return 189;
        if(!saveStock(snapshotFile,ui.book.entries,sample,{}) || reloadWorkshop(ui) || ui.frozen!=before)return 190;
        u.unspentSp=48;
        if(!saveStock(snapshotFile,ui.book.entries,sample,{u}) || !reloadWorkshop(ui) ||
           ui.book.findUnit(41)->unspentSp!=48 || ui.flatMap || ui.flatView)return 191;
        const auto added=ui.book.addUnit(10046);
        if(!added || !ui.book.saveReserves(temp) || !ui.book.loadProfile(temp,hub) ||
           !reloadWorkshop(ui) || !ui.book.findUnit(added) || ui.book.findUnit(added)->synced ||
           !ui.book.findUnit(41) || ui.book.units.size()!=2)return 192;
        ui.offline=false;ui.workshopRoot.clear();ui.directory=root;
        for(auto& path:{hub,a,b})std::filesystem::remove_all(path);
    }
    std::filesystem::remove(root/L"ranch.txt");
    std::filesystem::remove(root/L"reserves.txt");
    std::filesystem::remove(root/L"profile.ini");
    std::filesystem::remove(root/L"profile-1.txt");
    std::filesystem::remove(root/L"explore-slot1.txt");
    std::filesystem::remove(root/L"trail-slot1.txt");
    std::filesystem::remove(root/L"profile-2.txt");
    DestroyWindow(ui.hwnd);
    std::filesystem::remove(root/L"medals.ini");
    std::filesystem::remove(root/L"route.ini");
    std::filesystem::remove(root/L"display.ini");std::filesystem::remove(root/L"targets.txt");
    std::filesystem::remove(root/L"skills.txt");
    std::filesystem::remove(root);
    return 0;
}
HWND foregroundGame(){
    HWND h=GetForegroundWindow();
    if(!h || IsIconic(h) || !IsWindowVisible(h))return nullptr;
    DWORD pid=0; GetWindowThreadProcessId(h,&pid);
    wire::Handle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid));
    wchar_t path[2048];DWORD len=2048;
    if(!process.h || !QueryFullProcessImageNameW(process.h,0,path,&len))return nullptr;
    auto name=wcsrchr(path,L'\\');
    return name && !_wcsicmp(name+1,L"DragonQuestMonsters4-Win64-Shipping.exe")?h:nullptr;
}
bool workshopDirectory(const std::filesystem::path& source,const std::filesystem::path& target){
    namespace fs=std::filesystem;
    std::error_code ec;
    fs::create_directories(target,ec);
    if(ec)return false;
    auto sel=hud::RanchProfile::loadActiveSelection(source);
    auto key=sel.autoHash?hud::RanchProfile::hexHash(sel.autoHash):L"slot"+std::to_wstring(sel.slot);
    // Seed only private helper preferences. Never copy or publish a live
    // inventory, and never write a profile selection in the game's helper.
    const fs::path files[]={hud::RanchProfile::profilePath(source,sel.slot,sel.autoHash),
        source/(L"team-"+key+L".txt"),source/(L"explore-"+key+L".txt"),source/(L"trail-"+key+L".txt"),
        source/L"targets.txt",source/L"skills.txt",source/L"route.ini"};
    for(auto& file:files){
        if(fs::exists(file,ec) && !ec)fs::copy_file(file,target/file.filename(),fs::copy_options::skip_existing,ec);
        if(ec)return false;
    }
    return true;
}
bool reloadWorkshop(hud::Controls& ui){
    if(ui.workshopRoot.empty() || !ui.offline)return false;
    auto stamp=ui.stockStamp;
    auto fresh=readStock(ui.workshopRoot,ui,std::any_of(ui.book.units.begin(),ui.book.units.end(),[](auto& v){return v.synced;}));
    if(!fresh){ui.stockStamp=stamp;return false;}
    ui.frozen=std::move(fresh);
    ui.book.dirty=true;ui.populate();
    return true;
}
int offlineBook(int page,HANDLE bookExit,bool workshop=false){
    wchar_t exe[2048]{};
    GetModuleFileNameW(nullptr,exe,2048);
    auto dir=std::filesystem::path(exe).parent_path();
#ifdef DQM4_STANDALONE_TEAM
    dir/=L"build";
#endif
    hud::Controls ui;ui.offline=true;
    if(workshop){
        ui.workshopRoot=dir;
        if(!workshopDirectory(dir,dir/L"team-workshop")){
            if(!bookExit)MessageBoxW(nullptr,L"无法准备配队预览目录，请检查目录写入权限。",L"原野手记",MB_OK|MB_ICONERROR);
            return 2;
        }
        ui.refreshWorkshop=[&]{return reloadWorkshop(ui);};
    }
    ui.init(workshop?dir/L"team-workshop":dir);
    if(!ui.hwnd || ui.book.entries.empty()){
        if(!bookExit)MessageBoxW(nullptr,L"请检查助手目录下的 data 文件夹。",L"DQM4 图鉴",MB_OK|MB_ICONERROR);
        return 2;
    }
    if(bookExit && WaitForSingleObject(bookExit,0)==WAIT_OBJECT_0){
        DestroyWindow(ui.hwnd);return 0;
    }
    ui.onProfileChanged=[&](int){
        ui.frozen=loadStock(dir,ui);
        ui.book.dirty=true;
    };
    ui.startOffline(page,workshop?loadStock(dir,ui):hud::shared_ranch::offline(dir,hud::shared_ranch::root(),ui,loadStock));
    int result=ui.opened()?offlineLoop(ui,bookExit):3;
    DestroyWindow(ui.hwnd);return result;
}
int run(bool test,DWORD pid){
    wire::Handle session(pid?OpenProcess(SYNCHRONIZE,FALSE,pid):nullptr);
    if(pid && !session.h)return 9;
    HWND preview=nullptr;
    if(test){
        preview=CreateWindowW(L"STATIC",L"DQM4   /   跨进程回放测试（模拟数据）",WS_OVERLAPPED|WS_CAPTION|SS_BLACKRECT,
            50,50,960,440,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!preview)return 3;
        ShowWindow(preview,SW_SHOWNOACTIVATE);
    }
    LocalReader feed;
    treasure::Reader objects;
    treasure::Frame containers{};
    ranch::Reader liveRanch;
    hud::shared_ranch::Session shared;
    auto ranchFrame=std::make_unique<ranch::Frame>();
    wire::Handle event(CreateEventW(nullptr,FALSE,FALSE,wire::notification));
    wchar_t exePath[2048]{};
    GetModuleFileNameW(nullptr,exePath,2048);
    auto dir=std::filesystem::path(exePath).parent_path();
    hud::Controls ui;
    ui.init(dir,!test);
    if(!ui.hwnd)return 2;
    hud::Sprites layer;
    if(!layer.button())return 2;
    std::ofstream log;
    if(test){
        ui.pins.counts={{1,2},{2,1}};ui.pins.labels={{1,"史莱姆骑士"},{2,"小恶魔"}};
    } else {
        log.open(dir/L"session.log",std::ios::trunc);
        log<<"DQM4 Companion Steam test 16 | build 26482399\n"<<std::flush;
        std::wcout<<L"DQM4  |  按 F10 打开或关闭菜单。\n";
    }
    std::wstring last;
    uint64_t start=GetTickCount64(),statsAt=start,frames=0,lastSequence=0,lastSession=0,gaps=0;
    double cpu=0,peak=0;
    bool foundMedal=false,removedMedal=false;
    bool visible=false,battle=false,updated=false,registered=false,held=false;
    uint64_t totalFrames=0;
    double totalCost=0;
    int result=0;
    uint64_t saveAt=0,waitingSince=0,lastFieldSave=0,curveSession=0;
    std::shared_ptr<const Snapshot> lastFieldSnap;
    hud::Completion completion;
    hud::TagStability stability;
    hud::TrailHud guide;
    std::future<bool> pending;
    for(;;){
        if(session.h && WaitForSingleObject(session.h,0)!=WAIT_TIMEOUT)break;
        bool toggle=false;
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_HOTKEY && msg.wParam==10){toggle=true;continue;}
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        auto work=Clock::now();
        auto r=feed.read();
        if(!test && r.data && r.data->origin==Origin::steam)ui.book.update(r);
        auto s=r.data;
        const auto now=GetTickCount64();
        bool active=s && s->origin==(test?Origin::replay:Origin::steam);
        if(!test && active && s->inField && curveSession!=s->session){
            ui.publishFlat();
            ui.publishRing();
            curveSession=s->session;
        }
        if(!test && ui.opened() && ui.adjusting() && ui.ringStatus!=ui.ringLink.status()){
            InvalidateRect(ui.hwnd,nullptr,FALSE);
        }
        treasure::Diagnostics scan{};
        bool connected=active && objects.read(*s,containers,&scan);
        if(ui.updateScan(connected,containers,scan)){
            if(ui.opened() && ui.tab==ui.medals)InvalidateRect(ui.hwnd,nullptr,FALSE);
        }
        const bool ranchReady=!test && active && liveRanch.read(*s,*ranchFrame);
        auto panelSnapshot=[&]()->std::shared_ptr<const Snapshot>{
            if(!active || !s)return {};
            if(s->inField || !ranchReady)return s;
            auto merged=std::make_shared<Snapshot>(*s);
            if(lastFieldSnap && lastFieldSave==ui.book.autoSaveHash){
                merged->inventory=lastFieldSnap->inventory;
                for(auto& [id,row]:merged->inventory)if(row.owned)row.owned=0;
            }
            for(const auto& u:ui.book.units){
                auto& row=merged->inventory[u.species];
                row.record=Record::recruited;
                row.owned=row.owned.value_or(0)+1;
            }
            return merged;
        };
        if(!test){
            auto priorSave=ui.book.autoSaveHash;
            bool changed=false;
            if(ranchReady){
                waitingSince=0;
                changed=ui.book.syncLive(dir,*ranchFrame,ui.reserveLoadError);
            }else if(r.status==Status::waiting && ui.book.autoSaveHash){
                if(!waitingSince)waitingSince=now;
                if(now-waitingSince>=1500)changed=ui.book.pauseLive();
            }else{
                waitingSince=0;
                changed=ui.book.pauseLive();
            }
            if(priorSave!=ui.book.autoSaveHash){
                ui.advisor={};ui.squad.generation=0;
                saveAt=0;
                lastFieldSnap.reset();lastFieldSave=0;
                ui.book.dirty=true;
                ui.bindUnit=ui.selectedUnit=0;
                ui.history.clear();
                ui.reserveSaveError=false;
                if(ui.book.waitingForSave)ui.reserveLoadError=false;
            }
            if(ranchReady && s->inField && ui.book.autoSaveHash){
                if(ui.book.canSaveLive(*ranchFrame)){
                    auto merged=std::make_shared<Snapshot>(*s);
                    supplementStock(*merged,ui.book.units);
                    r.data=s=merged;
                }
                lastFieldSnap=s;lastFieldSave=ui.book.autoSaveHash;
            }
            if(changed && ui.opened()){
                ui.frozen=ranchReady?panelSnapshot():nullptr;
                ui.populate();InvalidateRect(ui.hwnd,nullptr,FALSE);
            }
        }
        HWND h=test?preview:foregroundGame();
        if(ranchReady && ui.book.canSaveLive(*ranchFrame))
            shared.observe(ui.book.autoSaveHash,ui.book.autoLabel,now);
        if(ranchReady && s->inField && now>=saveAt && ui.book.canSaveLive(*ranchFrame)){
            saveAt=now+5000;
            if(!pending.valid() || pending.wait_for(std::chrono::seconds(0))==std::future_status::ready){
                try{
                    if(pending.valid() && !pending.get() && log.is_open())log<<"No ranch snapshot saved\n";
                    auto targetPath=ui.book.currentSnapshotPath(dir);
                    auto syncedCopy=ui.book.units;
                    pending=std::async(std::launch::async,[targetPath,sharedDir=shared.dir,&entries=ui.book.entries,s,syncedCopy=std::move(syncedCopy)]{
                        if(!saveStock(targetPath,entries,*s,syncedCopy))return false;
                        return hud::shared_ranch::publish(sharedDir,targetPath);
                    });
                }catch(const std::exception&){if(log.is_open())log<<"Ranch snapshot unavailable\n";}
            }
        }
        if(ui.requestedTab){
            int target=ui.requestedTab;ui.requestedTab=0;
            layer.clear();
            if(ui.treePage(target) && ui.opened()){
                ui.frozen=panelSnapshot();ui.populate();
            }else{
                ui.desk.hide(ui.hwnd,false);ui.trailView=false;
                ui.tab=ui.treePage(target)?ui.dex:(target==ui.openRanchPage || target==ui.openPartyPage)?ui.nearby:target;
                ui.show(h?h:GetDesktopWindow(),panelSnapshot());ui.game=h;
            }
            ui.openPage(target);
        }
        if(!test){
            bool focused=GetForegroundWindow()==ui.hwnd || (ui.desk.opened() && GetForegroundWindow()==ui.desk.window);
            if(ui.opened() && !ui.desk.opened() && !focused && !h)ui.dismiss(false);
            if(h || focused){
                if(!registered)registered=RegisterHotKey(nullptr,10,MOD_NOREPEAT,VK_F10)!=FALSE;
            }else if(registered){
                UnregisterHotKey(nullptr,10);registered=false;
            }
            bool down=(GetAsyncKeyState(VK_F10)&0x8000)!=0;
            if(toggle || (!registered && down && !held && (h || focused))){
                if(ui.opened())ui.dismiss();
                else if(h){
                    layer.clear();
                    bool resume=ui.trailView;
                    ui.show(h,panelSnapshot());
                    if(!resume && ui.book.liveRanch && ui.book.hasProfile())ui.act(ui.lineupHome);
                }
            }
            held=down;
        }
        std::wstring status;
        bool painted=false;
        if(ui.opened()){
            // Access settings and fixed routes can change without a new inventory.
            if(!guide.states.empty())guide={};
            status=L"面板已打开";
        }
        else if(!ui.opts.enabled)status=L"已隐藏，按 F10 打开设置";
        else if(!s)status=r.status==Status::stale?L"数据超时":r.status==Status::disconnected?L"等待首帧或连接已断开":L"等待游戏加载提供端";
        else if(!active)status=L"忽略其他来源的数据";
        else if(!s->inField){status=L"非原野场景";battle=true;}
        else if(h){
            RECT rc{};GetClientRect(h,&rc);
            const auto& opt=ui.opts;
            const float scale=std::clamp(float(rc.bottom)/1080.f,0.85f,1.75f);
            const bool peek=!test && opt.keys[opt.key] && (GetAsyncKeyState(opt.keys[opt.key])&0x8000);
            const bool expand=peek || opt.mode==hud::Options::all;
            int w=int(rc.right/scale),height=int(rc.bottom/scale);
            ui.book.refresh(*s,ui.pins,&ui.art.skillCtx);
            ui.syncTrail();
            if(ranchReady){
                ui.refreshTeamFile(now);
                ui.journey.observe(ui.book,ui.art,now);
            }
            const auto& trail=ui.storedTrail;
            bool pinned=ranchReady && !trail.nodes.empty() && !ui.medalFocus && !ui.book.waitingForSave;
            if(pinned && !guide.current(ui.book,ui.desk.pinRevision))
                guide.refresh(ui.book,ui.art,trail,*s,ui.pins,ui.trailAccess(),ui.desk.pinRevision);
            if(!pinned && !guide.states.empty())guide={};
            const auto& missing=guide.missing;
            const auto& skillTags=guide.skillTags;
            auto rows=field::Field(r).cards(ui.book.needs);
            std::map<Species,int> toCatch;
            if(ranchReady && ui.squad.adopted && ui.squad.save==ui.book.autoSaveHash &&
               ui.squad.slot==ui.book.activeSlot && !ui.book.waitingForSave)
                toCatch=ui.squad.adopted->missing(ui.book);
            for(auto& card:rows)if(ui.book.entries.contains(card.actor.species)){
                auto& entry=ui.book.entries.at(card.actor.species);
                card.rank=entry.rank;
                card.medal=ui.notifyMedals && hud::medalCandidate(card.actor.species);
                if(ui.book.skillSources.contains(card.actor.species))
                    card.skillTag=ui.book.skillSources.at(card.actor.species);
                if(ranchReady && !pinned && !ui.medalFocus && card.skillTag.empty() && !ui.book.waitingForSave){
                    auto id=card.actor.species;
                    if(ui.journey.bodies.contains(id))card.skillTag=ui.journey.bodies.at(id);
                    else if(expand && ui.journey.ingredients.contains(id))card.skillTag=ui.journey.ingredients.at(id);
                }
                if(auto need=toCatch.find(card.actor.species);need!=toCatch.end()){
                    card.shortage=std::max<int64_t>(card.shortage.value_or(0),need->second);
                    card.target=std::max(card.target,card.owned.value_or(0)+need->second);
                    card.skillTag=L"阵容补抓 ×"+std::to_wstring(need->second);
                }
                if(pinned && missing.contains(card.actor.species)){
                    auto id=card.actor.species;
                    card.shortage=std::max<int64_t>(card.shortage.value_or(0),missing.at(id));
                    card.target=std::max(card.target,card.owned.value_or(0)+missing.at(id));
                    card.skillTag=skillTags.contains(id)?L"核对 "+skillTags.at(id):L"固定分支";
                }
                auto& family=entry.family;
                auto& needs=ui.book.plan.families;
                const auto& ranks=ui.book.plan.familyRanks;
                if(needs.contains(family) && !card.target && (!ranks.contains(family) ||
                   int(ranks.at(family).size())<needs.at(family) || ranks.at(family).contains(entry.rank))){
                    card.candidate=true;
                }
            }
            if(ui.medalFocus)std::erase_if(rows,[](const auto& c){return !c.medal;});
            if(connected){
                auto before=rows.size();
                field::appendObjects(rows,containers,test?1:ui.containerMode,test?false:(ui.showPlants && !ui.medalFocus));
                if(test && rows.size()>before)foundMedal=true;
                if(test && foundMedal && containers.count && containers.items[0].state==treasure::State::collected && rows.size()==before)removedMedal=true;
            }
            hud::filterField(rows,opt,ui.book.priority,peek,ui.medalFocus);
            if(!test && !expand)stability.filter(rows,s->session,now);
            hud::Panel panel;
            auto panelStyle=opt.style(hud::Tag::checklist,peek);
            if(ui.medalFocus && opt.mode!=hud::Options::quiet && opt.list)panelStyle.format=2;
            panel.zoom=panelStyle.scale();panel.alpha=panelStyle.alpha();
            if(ranchReady)completion.update(ui.book.autoSaveHash,now,*s,ui.pins.counts,ui.pins.labels);
            if(ranchReady)ui.trainer.selectProfile(ui.book,ui.directory);
            if(ranchReady && ui.trainer.monitoring && !ui.trainer.alertDismissed && !ui.book.waitingForSave)
                ui.trainer.sync(ui.advisor,ui.book,ui.art,ui.pins,ui.directory);
            const bool showList=panelStyle.format && w>=int(310*panel.zoom) && height>220;
            if(showList && !pinned){
                const int limit=std::clamp((int((height-42)/panel.zoom)-82)/29,1,6);
                if(ranchReady && ui.trainer.monitoring && !ui.trainer.alertDismissed && ui.trainer.rotatable()>0){
                    panel.rows.push_back({L"✓ 培养达标",std::to_wstring(ui.trainer.rotatable())+L" 只可换下",true});
                }
                for(auto& [id,n]:ui.pins.counts){
                    auto stock=s->lookup(id);
                    auto name=ui.pins.labels.contains(id)?hud::wide(ui.pins.labels.at(id)):L"#"+std::to_wstring(id);
                    auto qty=stock.owned?std::to_wstring(*stock.owned)+L" / "+std::to_wstring(n):L"未知 / "+std::to_wstring(n);
                    if(!stock.owned || *stock.owned<n || expand)
                        panel.rows.push_back({name,qty,stock.owned.value_or(-1)>=n});
                }
                for(auto [id,n]:ui.book.plan.missing)if(!ui.pins.counts.contains(id)){
                    auto qty=s->lookup(id).owned?L"缺 "+std::to_wstring(n):L"待核";
                    panel.rows.insert(panel.rows.begin(),{ui.book.name(id),qty,false});
                }
                for(auto& [family,n]:ui.book.plan.families)
                    panel.rows.insert(panel.rows.begin(),{hud::Book::family(family),L"候选 × "+std::to_wstring(n),false});
                for(const auto& [skill,n]:ui.book.fieldSkillNeeds)
                    panel.rows.push_back({L"技能 · "+skill,L"缺 "+std::to_wstring(n)+L" 份",false});
                std::stable_sort(panel.rows.begin(),panel.rows.end(),[](auto& a,auto& b){return a.ready<b.ready;});
                if(ui.medalFocus){
                    panel.rows.clear();
                    panel.rows.push_back({L"徽章专注",L"F10 设置",false});
                }
                if(ui.tracked){
                    auto& clue=hud::spots[ui.tracked-1];
                    panel.rows.insert(panel.rows.begin(),{clue.area,L"★ "+std::wstring(clue.type),false});
                    panel.clue=clue.hint;
                }else if(ui.medalFocus)panel.clue=ui.containerMode?ui.scanSummary():L"容器标记已关闭";
                else panel.clue=ui.book.fieldHint;
                panel.total=panel.rows.size();
                if(int(panel.total)>limit)panel.rows.resize(limit);
                if(!expand && !ui.medalFocus && now<completion.until && ui.book.autoSaveHash==completion.save)
                    panel.summary=completion.message;
                if(ranchReady && !expand && !ui.medalFocus && panel.summary.empty() && now<ui.journey.until)
                    panel.summary=ui.journey.event;
                if(panel.summary.empty() && panelStyle.format==1 && !panel.rows.empty()){
                    const auto& first=panel.rows.front();
                    panel.summary=(panel.total>1?std::to_wstring(panel.total)+L" 项 · ":L"")+first.name+L"   "+first.quantity;
                }
            }
            if(showList && pinned){
                int limit=std::clamp((int((height-42)/panel.zoom)-hud::Panel::taskBase)/hud::Panel::taskLine,1,6);
                // A pinned route normally stays expanded, even in the smart preset.
                bool compact=panelStyle.format==1 && opt.styles[int(hud::Tag::checklist)].format==1;
                panel=guide.panel(ui.book,ui.art,trail,*s,limit,compact,expand);
                panel.zoom=panelStyle.scale();panel.alpha=panelStyle.alpha();
            }
            std::optional<hud::Box> reserved;
            if(!panel.rows.empty() || !panel.summary.empty()){
                int pw=panel.summary.empty()?274:std::clamp(44+int(panel.summary.size())*15,140,274);
                int ph=panel.height();
                int sw=int(std::ceil(pw*panel.zoom));
                panel.box={opt.side?w-sw-16:16,24,pw,ph};
                reserved=hud::Box{panel.box.x,panel.box.y,sw,int(std::ceil(ph*panel.zoom))};
            }
            auto cards=hud::arrange(std::move(rows),w,height,reserved,expand?36:opt.limits[opt.cap],!expand && opt.merge,!expand);
            painted=layer.draw(h,cards,panel,scale);
            if(painted && !cards.empty()){
                visible=true;
                if(test && s->lookup(1).owned==2)updated=true;
            }
            status=painted?L"原野助手已显示":L"绘制失败";
            if(painted && (lastSession!=s->session || lastSequence!=s->sequence)){
                if(lastSession==s->session && s->sequence>lastSequence)gaps+=s->sequence-lastSequence-1;
                lastSession=s->session;lastSequence=s->sequence;
                ++frames;
                double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-work).count();
                cpu+=elapsed;peak=std::max(peak,elapsed);
                ++totalFrames;totalCost+=elapsed;
            }
        }else status=L"等待游戏窗口切到前台";
        if(!painted){layer.clear();lastSession=0;lastSequence=0;}
        if(last!=status){
            std::wcout<<status<<std::endl;last=status;
            if(log.is_open())log<<now-start<<" ms status="<<int(r.status)<<" field="<<(s && s->inField)
                <<" visible="<<(s?s->visible.size():0)<<" shown="<<painted<<" panel="<<ui.opened()<<" catalog="<<ui.book.aliases.size()<<" focus="<<(GetForegroundWindow()==ui.hwnd)<<" hotkey="<<registered<<std::endl;
        }
        if(now-statsAt>=3000){
            if(log.is_open() && active && s->inField)log<<now-start<<" ms containers="<<connected
                <<" actors="<<scan.actors<<" layout="<<scan.layout<<" usable="<<scan.usable
                <<" fixed="<<scan.fixed<<" random="<<scan.random<<" stars="<<ui.stars<<" pending="<<ui.questions<<std::endl;
            if(log.is_open() && frames)log<<now-start<<" ms frames/s="<<frames*1000.0/(now-statsAt)
                <<" skipped="<<gaps<<" avgWorkMs="<<cpu/frames<<" peakWorkMs="<<peak<<std::endl;
            frames=gaps=0;cpu=peak=0;statsAt=now;
        }
        if(test && visible && !s && (r.status==Status::stale || r.status==Status::disconnected || now-start>5000)){
            result=(foundMedal && removedMedal && battle && updated && !IsWindowVisible(layer.button()))?0:4;
            break;
        }
        if(test && now-start>9000){result=5;break;}
        DWORD delay=ui.opened()?12:painted?50:40;
        MsgWaitForMultipleObjectsEx(event.h && painted?1:0,&event.h,delay,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    if(registered)UnregisterHotKey(nullptr,10);
    if(test && totalFrames)std::wcout<<L"frames="<<totalFrames<<L" avgWorkMs="<<totalCost/totalFrames<<std::endl;
    DestroyWindow(ui.hwnd);if(preview)DestroyWindow(preview);
    return result;
}
}
int wmain(int argc,wchar_t** argv){
    SetProcessDPIAware();
    _setmode(_fileno(stdout),_O_U16TEXT);
    bool test=argc==2 && std::wstring_view(argv[1])==L"--test-replay";
    bool controls=argc==2 && std::wstring_view(argv[1])==L"--test-controls";
    DWORD pid=argc==3 && std::wstring_view(argv[1])==L"--attach"?wcstoul(argv[2],nullptr,10):0;
    bool workshop=argc==2 && std::wstring_view(argv[1])==L"--workshop";
    bool tree=argc==2 && std::wstring_view(argv[1])==L"--tree";
#ifdef DQM4_STANDALONE_TEAM
    // This executable is an offline companion, even when launched directly
    // while an older version of the live overlay is still in use.
    if(argc==1 || tree || (argc==2 && std::wstring_view(argv[1])==L"--party"))workshop=true;
    if(!workshop && !controls)return 1;
#endif
    bool party=workshop || (argc==2 && std::wstring_view(argv[1])==L"--party");
    bool offline=tree || party || (argc>=2 && argc<=3 && std::wstring_view(argv[1])==L"--book");
    int page=tree?hud::Controls::openTreePage:party?hud::Controls::openTreeTeam:offline && argc==3?_wtoi(argv[2]):hud::Controls::dex;
#ifdef DQM4_STANDALONE_TEAM
    if(argc==1)page=hud::Controls::openLineup;
#endif
    bool validPage=(page>=hud::Controls::nearby && page<=hud::Controls::settings) ||
                   page==hud::Controls::openRanchPage || page==hud::Controls::openPartyPage || hud::Controls::treePage(page);
    if(offline && !validPage)return 1;
    if(argc>1 && !test && !controls && !pid && !offline)return 1;
    wchar_t exitName[128]{};
    DWORD chars=offline?GetEnvironmentVariableW(L"DQM4_BOOK_EXIT",exitName,128):0;
    wire::Handle bookExit(chars && chars<128?OpenEventW(SYNCHRONIZE,FALSE,exitName):nullptr);
    if(chars && !bookExit.h)return 10;
    if(bookExit.h && WaitForSingleObject(bookExit.h,0)==WAIT_OBJECT_0)return 0;
    wire::Handle instance((test || controls)?nullptr:CreateMutexW(nullptr,FALSE,workshop?L"Local\\DQM4.Companion.Workshop":L"Local\\DQM4.Companion.UI"));
    if(instance.h && GetLastError()==ERROR_ALREADY_EXISTS){
        if(workshop){
            if(bookExit.h)return 8;
            if(auto view=FindWindowW(L"DQM4WorkshopDesk",nullptr);view && IsWindowVisible(view)){
                ShowWindow(view,SW_RESTORE);SetForegroundWindow(view);
            }else if(auto book=FindWindowW(L"DQM4WorkshopControl",nullptr);book && IsWindowVisible(book)){
                ShowWindow(book,SW_RESTORE);SetForegroundWindow(book);
            }
            return 0;
        }
        if(!bookExit.h)MessageBoxW(nullptr,L"已有助手运行。请先关闭离线图鉴，或在游戏中按 F10。",L"DQM4",MB_OK);
        return 8;
    }
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token{};
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok)return 7;
    int result=controls?controlTest():offline?offlineBook(page,bookExit.h,workshop):run(test,pid);
    Gdiplus::GdiplusShutdown(token);
    return result;
}
