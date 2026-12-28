#include "sprites.hpp"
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
    int unitCount=0;
    for(const auto& u:syncedUnits){
        if(!u.synced || !entries.contains(u.species))continue;
        unitRows<<"UNIT "<<u.uid<<' '<<u.species<<' '<<u.party<<' '<<u.size<<' '
                <<u.level<<' '<<u.plus<<' '<<u.unspentSp<<' '
                <<std::quoted(field::Pins::toUtf8(u.nickname))<<' '<<u.skills.size();
        for(const auto& sk:u.skills)unitRows<<' '<<std::quoted(field::Pins::toUtf8(sk.name))<<' '<<sk.sp;
        unitRows<<'\n';
        ++unitCount;
    }
    SYSTEMTIME t{};GetLocalTime(&t);
    auto tmp=target;tmp+=L".tmp";
    std::ofstream out(tmp);
    out<<"DQM4-26482399 "<<t.wYear<<' '<<t.wMonth<<' '<<t.wDay<<' '<<t.wHour<<' '<<t.wMinute<<' '<<count<<'\n'<<rows.str();
    if(unitCount)out<<"UNITS "<<unitCount<<'\n'<<unitRows.str();
    out.close();
    return out && MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING);
}
bool saveStock(const std::filesystem::path& dir,const hud::Book& book,const Snapshot& s){
    return saveStock(book.currentSnapshotPath(dir),book.entries,s,book.liveRanch?book.units:std::vector<hud::Individual>{});
}
std::shared_ptr<Snapshot> loadStock(const std::filesystem::path& dir,hud::Controls& ui){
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
        if(!ok || (in>>extraTag))return {};
        {
            ui.book.units=std::move(cachedUnits);
            ui.book.applyReservedUnitKeys();
            ui.book.dirty=true;
        }
    }
    wchar_t stamp[40];swprintf_s(stamp,L"快照 %02d/%02d %02d:%02d",m,d,h,min);
    ui.stockStamp=stamp;
    return s;
}
int controlTest(){
    hud::Controls ui;
    auto root=std::filesystem::temp_directory_path()/(L"DQM4-click-"+std::to_wstring(GetCurrentProcessId()));
    if(!std::filesystem::create_directory(root))return 10;
    ui.init(root);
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
    click(685,31);click(384,169);click(378,392);
    if(ui.tab!=ui.settings || ui.opts.mode!=2 || ui.opts.list)return 14;
    if(!press(ui.editTags) || !ui.editLabels)return 93;
    click(331,339); // 生命树之根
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
    click(398,105);if(!press(ui.routes))return 21;
    if(ui.tab!=ui.routes || ui.book.lines.empty())return 21;
    click(315,105);
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_TAB,0);
    if(ui.tab!=ui.skills || !IsWindowVisible(ui.search))return 18;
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
        if(!press(ui.showAdvisor) || !ui.inAdvisor() || !ui.partyView)return 101;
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
        if(!press(ui.huntParty) || !ui.squad.withCatch || !press(ui.huntList) || !ui.showHunt || !press(ui.huntList) || !press(ui.huntParty))return 107;
        if(!press(ui.partyAdopt) || !ui.squad.adopted || !ui.squad.checklist || !press(ui.partySteps) || ui.squad.checklist ||
           !press(ui.partyUndo) || ui.squad.adopted || !press(ui.advisorSingle) || ui.partyView)return 105;
        if(!press(ui.buildFilter) || !press(ui.buildSelect) || !press(ui.advisorWish) ||
           !ui.pins.counts.contains(ui.advisor.current()->target))return 108;
        ui.pins.counts.erase(ui.advisor.current()->target);ui.pins.labels.erase(ui.advisor.current()->target);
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
        if(!saveStock(file,ui.book.entries,sample,{u}) || !open(a) || !open(b) ||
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
        for(auto& path:{hub,a,b})std::filesystem::remove_all(path);
    }
    std::filesystem::remove(root/L"ranch.txt");
    std::filesystem::remove(root/L"reserves.txt");
    std::filesystem::remove(root/L"profile.ini");
    std::filesystem::remove(root/L"profile-1.txt");
    std::filesystem::remove(root/L"explore-slot1.txt");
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
int offlineBook(int page,bool party){
    wchar_t exe[2048]{};
    GetModuleFileNameW(nullptr,exe,2048);
    auto dir=std::filesystem::path(exe).parent_path();
    hud::Controls ui;ui.offline=true;
    ui.init(dir);
    if(!ui.hwnd || ui.book.entries.empty()){
        MessageBoxW(nullptr,L"请检查助手目录下的 data 文件夹。",L"DQM4 图鉴",MB_OK|MB_ICONERROR);
        return 2;
    }
    ui.onProfileChanged=[&](int){
        ui.frozen=loadStock(dir,ui);
        ui.book.dirty=true;
    };
    ui.tab=(page==ui.openRanchPage || page==ui.openPartyPage)?ui.nearby:page;
    ui.show(GetDesktopWindow(),hud::shared_ranch::offline(dir,hud::shared_ranch::root(),ui,loadStock));ui.game=nullptr;
    if(party || page==ui.openPartyPage)ui.openPage(ui.openPartyPage);
    else if(page==ui.openRanchPage)ui.openPage(ui.openRanchPage);
    if(ui.searchable())SetFocus(ui.search);
    MSG msg{};
    while(ui.opened() && GetMessageW(&msg,nullptr,0,0)>0){
        if(msg.message==WM_SYSKEYDOWN && msg.wParam==VK_F10){ui.dismiss();break;}
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    DestroyWindow(ui.hwnd);return 0;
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
    ui.init(dir);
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
    uint64_t saveAt=0,waitingSince=0,lastFieldSave=0;
    std::shared_ptr<const Snapshot> lastFieldSnap;
    hud::Completion completion;
    hud::TagStability stability;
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
            ui.tab=(target==ui.openRanchPage || target==ui.openPartyPage)?ui.nearby:target;
            ui.show(h?h:GetDesktopWindow(),panelSnapshot());ui.game=h;
            ui.openPage(target);
        }
        if(!test){
            bool focused=GetForegroundWindow()==ui.hwnd;
            if(ui.opened() && !focused && !h)ui.dismiss(false);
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
                    ui.show(h,panelSnapshot());
                }
            }
            held=down;
        }
        std::wstring status;
        bool painted=false;
        if(ui.opened())status=L"面板已打开";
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
                if(auto need=toCatch.find(card.actor.species);need!=toCatch.end()){
                    card.shortage=std::max<int64_t>(card.shortage.value_or(0),need->second);
                    card.target=std::max(card.target,card.owned.value_or(0)+need->second);
                    card.skillTag=L"阵容补抓 ×"+std::to_wstring(need->second);
                }
                auto& family=entry.family;
                auto& needs=ui.book.plan.families;
                if(needs.contains(family) && !card.target){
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
            if(ranchReady && ui.trainer.monitoring && !ui.trainer.alertDismissed && !ui.book.waitingForSave)
                ui.trainer.sync(ui.advisor,ui.book,ui.art,ui.pins,ui.directory);
            if(panelStyle.format && w>=int(310*panel.zoom) && height>220){
                const int limit=std::clamp((int((height-42)/panel.zoom)-82)/29,1,6);
                if(ranchReady && ui.trainer.monitoring && !ui.trainer.alertDismissed && ui.trainer.totalReady()>0){
                    panel.rows.push_back({L"✓ 培养达标",std::to_wstring(ui.trainer.totalReady())+L" 只可换下",true});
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
                if(panel.summary.empty() && panelStyle.format==1 && !panel.rows.empty()){
                    const auto& first=panel.rows.front();
                    panel.summary=(panel.total>1?std::to_wstring(panel.total)+L" 项 · ":L"")+first.name+L"   "+first.quantity;
                }
            }
            std::optional<hud::Box> reserved;
            if(!panel.rows.empty() || !panel.summary.empty()){
                int pw=panel.summary.empty()?274:std::clamp(44+int(panel.summary.size())*15,140,274);
                int ph=panel.summary.empty()?82+int(panel.rows.size())*29:34;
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
    bool party=argc==2 && std::wstring_view(argv[1])==L"--party";
    bool offline=party || (argc>=2 && argc<=3 && std::wstring_view(argv[1])==L"--book");
    int page=party?hud::Controls::openPartyPage:offline && argc==3?_wtoi(argv[2]):hud::Controls::dex;
    bool validPage=(page>=hud::Controls::nearby && page<=hud::Controls::settings) ||
                   page==hud::Controls::openRanchPage || page==hud::Controls::openPartyPage;
    if(offline && !validPage)return 1;
    if(argc>1 && !test && !controls && !pid && !offline)return 1;
    wire::Handle instance((test || controls)?nullptr:CreateMutexW(nullptr,FALSE,L"Local\\DQM4.Companion.UI"));
    if(instance.h && GetLastError()==ERROR_ALREADY_EXISTS){
        MessageBoxW(nullptr,L"已有助手运行。请先关闭离线图鉴，或在游戏中按 F10。",L"DQM4",MB_OK);
        return 8;
    }
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token{};
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok)return 7;
    int result=controls?controlTest():offline?offlineBook(page,party):run(test,pid);
    Gdiplus::GdiplusShutdown(token);
    return result;
}
