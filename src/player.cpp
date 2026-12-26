#include "sprites.hpp"
#include "pins.hpp"
#include "../include/dqm4/local.hpp"
#include <iostream>
#include <fcntl.h>
#include <io.h>
#include <string_view>
#include <fstream>
#include <future>

namespace {
using namespace dqm4::v1;
// Persist one complete observation, never merge stock across saves or sessions.
bool saveStock(const std::filesystem::path& dir,const hud::Book& book,const Snapshot& s){
    if(!s.inField || s.origin!=Origin::steam)return false;
    std::ostringstream rows;
    int count=0;
    for(auto& [id,row]:s.inventory)if(book.entries.contains(id) && (row.owned || row.record!=Record::unknown)){
        rows<<id<<' '<<int(row.record)<<' '<<row.owned.value_or(-1)<<'\n';++count;
    }
    if(!count)return false;
    SYSTEMTIME t{};GetLocalTime(&t);
    auto tmp=dir/L"ranch.tmp";
    std::ofstream out(tmp);
    out<<"DQM4-26482399 "<<t.wYear<<' '<<t.wMonth<<' '<<t.wDay<<' '<<t.wHour<<' '<<t.wMinute<<' '<<count<<'\n'<<rows.str();
    out.close();
    return out && MoveFileExW(tmp.c_str(),(dir/L"ranch.txt").c_str(),MOVEFILE_REPLACE_EXISTING);
}
std::shared_ptr<Snapshot> loadStock(const std::filesystem::path& dir,hud::Controls& ui){
    std::ifstream in(dir/L"ranch.txt");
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
    auto click=[&](int x,int y){
        SendMessageW(ui.hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(int(x*ui.zoom),int(y*ui.zoom)));
    };
    auto press=[&](int action){
        for(const auto& hit:ui.hits)if(hit.action==action){
            auto b=hit.rect;
            click(b.x+b.w/2,b.y+b.h/2);
            return true;
        }
        return false;
    };
    if(!press(ui.inc))return 12;
    if(ui.pins.counts[1]!=3)return 12;
    click(225,107);if(!press(ui.dec))return 13;
    if(ui.tab!=ui.goals || ui.pins.counts[1]!=2)return 13;
    click(414,106);click(384,169);click(378,392);
    if(ui.tab!=ui.settings || ui.opts.mode!=2 || ui.opts.list)return 14;
    click(105,108);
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
    click(290,109);
    if(ui.tab!=ui.routes || ui.book.lines.empty())return 21;
    click(105,108);
    SendMessageW(ui.hwnd,WM_KEYDOWN,VK_TAB,0);
    if(ui.tab!=ui.skills || !IsWindowVisible(ui.search))return 18;
    if(!press(ui.filter) || !ui.filterOpen || !press(ui.setSkillSource+4) || ui.skillIds.size()!=7)return 33;
    click(96,214);
    if(ui.filterOpen || ui.previewSkill!=ui.skillIds.front())return 34;
    if(!press(ui.filter) || !press(ui.clearFilter) || ui.skillIds.size()!=318)return 35;
    if(!press(ui.setEffect+1) || !press(ui.setScope+1) || ui.skillIds.size()!=34)return 41;
    if(!press(ui.clearFilter) || ui.skillIds.size()!=318)return 42;
    SetWindowTextW(ui.search,L"群奶");
    if(ui.skillIds.size()!=34 || ui.art.talentOrder.at(ui.previewSkill)!=L"白龙王")return 43;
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
    click(350,106);click(389,203);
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
    std::filesystem::remove(root/L"ranch.txt");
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
int offlineBook(int page){
    wchar_t exe[2048]{};
    GetModuleFileNameW(nullptr,exe,2048);
    hud::Controls ui;ui.offline=true;
    ui.init(std::filesystem::path(exe).parent_path());
    if(!ui.hwnd || ui.book.entries.empty()){
        MessageBoxW(nullptr,L"请检查助手目录下的 data 文件夹。",L"DQM4 图鉴",MB_OK|MB_ICONERROR);
        return 2;
    }
    ui.tab=page;
    ui.show(GetDesktopWindow(),loadStock(std::filesystem::path(exe).parent_path(),ui));ui.game=nullptr;
    if(page==ui.dex || page==ui.skills || page==ui.medals)SetFocus(ui.search);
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
    uint64_t saveAt=0;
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
        HWND h=test?preview:foregroundGame();
        if(!test && active && s->inField && now>=saveAt){
            saveAt=now+5000;
            if(!pending.valid() || pending.wait_for(std::chrono::seconds(0))==std::future_status::ready){
                try{
                    if(pending.valid() && !pending.get() && log.is_open())log<<"No ranch snapshot saved\n";
                    pending=std::async(std::launch::async,[dir,&ui,s]{return saveStock(dir,ui.book,*s);});
                }catch(const std::exception&){if(log.is_open())log<<"Ranch snapshot unavailable\n";}
            }
        }
        if(ui.requestedTab){
            int target=ui.requestedTab;ui.requestedTab=0;
            layer.clear();ui.tab=target;
            ui.show(h?h:GetDesktopWindow(),active?s:nullptr);ui.game=h;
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
                    ui.show(h,active?s:nullptr);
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
            const float scale=std::clamp(float(rc.bottom)/1080.f,0.85f,1.75f)*(.8f+.2f*opt.size);
            int w=int(rc.right/scale),height=int(rc.bottom/scale);
            ui.book.refresh(*s,ui.pins,&ui.art.skillCtx);
            auto rows=field::Field(r).cards(ui.book.needs);
            for(auto& card:rows)if(ui.book.entries.contains(card.actor.species)){
                auto& entry=ui.book.entries.at(card.actor.species);
                card.rank=entry.rank;
                card.medal=ui.notifyMedals && hud::medalCandidate(card.actor.species);
                if(ui.book.skillSources.contains(card.actor.species))
                    card.skillTag=ui.book.skillSources.at(card.actor.species);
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
            if(opt.mode==1)std::erase_if(rows,[](const auto& c){return !c.highlighted() && !c.unknown && !c.target;});
            for(auto& c:rows)c.detailed=opt.mode==2;
            hud::Panel panel;
            if((opt.list || ui.medalFocus) && w>=620 && height>220){
                const int limit=std::clamp((height-150)/29,1,6);
                for(auto& [id,n]:ui.pins.counts){
                    auto stock=s->lookup(id);
                    auto name=ui.pins.labels.contains(id)?hud::wide(ui.pins.labels.at(id)):L"#"+std::to_wstring(id);
                    auto qty=stock.owned?std::to_wstring(*stock.owned)+L" / "+std::to_wstring(n):L"未知 / "+std::to_wstring(n);
                    panel.rows.push_back({name,qty,stock.owned.value_or(-1)>=n});
                }
                for(auto [id,n]:ui.book.plan.missing)if(!ui.pins.counts.contains(id)){
                    auto qty=s->lookup(id).owned?L"缺 "+std::to_wstring(n):L"待核";
                    panel.rows.insert(panel.rows.begin(),{ui.book.name(id),qty,false});
                }
                for(auto& [family,n]:ui.book.plan.families)
                    panel.rows.insert(panel.rows.begin(),{hud::Book::family(family),L"候选 × "+std::to_wstring(n),false});
                int skillShown=0;
                for(auto& [sid,sname]:ui.book.skillSources){
                    if(ui.pins.counts.contains(sid) || ui.book.plan.missing.contains(sid))continue;
                    if(++skillShown>3)break;
                    panel.rows.push_back({L"技能 · "+ui.book.name(sid),sname,false});
                }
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
            }
            const int pw=panel.rows.empty()?172:274;
            panel.box={opt.side?w-pw-20:20,32,pw,panel.rows.empty()?36:82+int(panel.rows.size())*29};
            auto cards=hud::arrange(std::move(rows),w,height,panel.box);
            painted=layer.draw(h,cards,panel,scale,opt);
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
    bool offline=argc>=2 && argc<=3 && std::wstring_view(argv[1])==L"--book";
    int page=offline && argc==3?_wtoi(argv[2]):hud::Controls::dex;
    if(offline && (page<hud::Controls::nearby || page>hud::Controls::settings))return 1;
    if(argc>1 && !test && !controls && !pid && !offline)return 1;
    wire::Handle instance((test || controls)?nullptr:CreateMutexW(nullptr,FALSE,L"Local\\DQM4.Companion.UI"));
    if(instance.h && GetLastError()==ERROR_ALREADY_EXISTS){
        MessageBoxW(nullptr,L"已有助手运行。请先关闭离线图鉴，或在游戏中按 F10。",L"DQM4",MB_OK);
        return 8;
    }
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token{};
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok)return 7;
    int result=controls?controlTest():offline?offlineBook(page):run(test,pid);
    Gdiplus::GdiplusShutdown(token);
    return result;
}
