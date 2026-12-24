#include "surface.hpp"
#include "replay_source.hpp"

namespace {
using namespace hud;
using namespace field;
HWND layer{};
int stage=0;
bool smoke=false;
const wchar_t* titles[]={L"原野发现",L"进入战斗",L"驯服成功",L"配种消耗",L"同步中断"};
const wchar_t* notes[]={
    L"两个目标共需 2 只史莱姆骑士，已有 1 只。小恶魔还没收集，也属于目标材料。",
    L"原野提示已隐藏，战斗中不显示怪物标签。",
    L"史莱姆骑士的持有数量已够，名字自动淡化。能否配种仍取决于亲本条件。",
    L"配种消耗了 1 只史莱姆骑士。图鉴仍保留收集记录，缺料提示重新出现。",
    L"数据源超时，清空旧提示。库存未知时不推断为零。"};
demo::Replay provider;
const Reader& source=provider;
std::vector<Label> labels() {
    return arrange(Field(source.read()).cards({{1,1},{1,1},{2,1}}),W,area);
}
void background(Graphics& g) {
    configure(g);
    g.Clear(Color(0xff0e1926));
    text(g,L"DQM4   /   原野助手",34,20,400,22,white,true);
    text(g,L"模拟回放   ·   未连接游戏",35,55,380,14,mint);
    for(int i=0;i<5;++i){
        int x=427+i*114;
        if(i==stage) pill(g,{x,30,106,36},0xff1d393d,0xff38635d);
        text(g,titles[i],x+16,37,90,15,i==stage?mint:soft,i==stage);
    }
    auto saved=g.Save();
    g.SetClip(Rect(0,top,W,area));
    LinearGradientBrush gradient(Point(0,top),Point(W,top+area),Color(0xff1d4352),Color(0xff152a40));
    g.FillRectangle(&gradient,0,top,W,area);
    Pen terrain{Color(0x224da5a4)};
    for(int i=0;i<16;++i) {
        g.DrawEllipse(&terrain,-330-i*25,top+120-i*12,640+i*51,320+i*24);
        g.DrawEllipse(&terrain,778-i*22,top-260-i*11,630+i*47,456+i*25);
    }
    SolidBrush grid{Color(0x355cb7c4)};
    for(int x=16;x<W;x+=32) for(int y=top+16;y<top+area;y+=32) g.FillEllipse(&grid,x,y,2,2);
    if(stage!=1 && stage!=4){
        auto reading=source.read();
        if(!reading.data){g.Restore(saved);return;}
        const auto& snapshot=*reading.data;
        for(const auto& a:snapshot.visible) {
            int x=int(std::round(a.x*W)),y=int(std::round(a.y*area))+top+19;
            Pen ring{Color(0x809ac9d3),1.4f};
            g.DrawEllipse(&ring,x-12,y-12,24,24);
            SolidBrush marker{Color(0xffb4d9dd)};
            Point pts[]={{x-6,y},{x,y-7},{x+6,y},{x,y+7}};
            g.FillPolygon(&marker,pts,4);
        }
    } else text(g,stage==1?L"战斗中   ·   已隐藏提示":L"同步中断   ·   等待新数据",380,top+160,360,20,soft,true);
    g.Restore(saved);
    text(g,notes[stage],34,top+area+19,W-64,16,white);
    text(g,L"←  →  切换场景      /      空格  下一步      /      Esc  关闭",34,H-51,690,14,soft);
    text(g,L"0"+std::to_wstring(stage+1)+L"   /   05",910,H-51,100,14,mint,true);
}

// The transparent surface is owned only by this replay window.
bool refresh(HWND host) {
    if(!layer || IsIconic(host) || !IsWindowVisible(host)) return false;
    auto cards=labels();
    if(cards.empty()){ShowWindow(layer,SW_HIDE); return true;}
    return hud::present(host,layer,cards,W,H,top);
}
LRESULT CALLBACK windowProc(HWND h,UINT msg,WPARAM key,LPARAM lp) {
    switch(msg){
    case WM_TIMER:
        provider.step(stage,W,area);
        return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(h,&ps);
        RECT r{}; GetClientRect(h,&r);
        if(r.right>0 && r.bottom>0){
            Bitmap page(r.right,r.bottom);
            { Graphics g(&page);g.ScaleTransform(REAL(r.right)/W,REAL(r.bottom)/H);background(g); }
            Graphics screen(dc);screen.DrawImage(&page,0,0);
        }
        EndPaint(h,&ps);return 0;
    }
    case WM_MOVE: case WM_SIZE:
        if(IsIconic(h) && layer) ShowWindow(layer,SW_HIDE);
        else refresh(h);
        return 0;
    case WM_KEYDOWN:
        if(key==VK_ESCAPE){DestroyWindow(h);return 0;}
        if(key!=VK_LEFT && key!=VK_RIGHT && key!=VK_SPACE) break;
        stage=(stage+(key==VK_LEFT?4:1))%5;
        provider.step(stage,W,area); InvalidateRect(h,nullptr,FALSE);refresh(h);return 0;
    case WM_LBUTTONUP:{
        RECT r{}; GetClientRect(h,&r);
        int x=LOWORD(lp)*W/std::max(1L,r.right),y=HIWORD(lp)*H/std::max(1L,r.bottom);
        if(y>=25 && y<=74 && x>=427 && x<997){
            stage=(x-427)/114;provider.step(stage,W,area); InvalidateRect(h,nullptr,FALSE);refresh(h);
        }
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,msg,key,lp);
}
int run(HINSTANCE app,LPWSTR args) {
    provider.step(stage,W,area);
    if(!wcscmp(args,L"--preview")){
        Bitmap image(W,H);
        { Graphics g(&image); background(g);g.TranslateTransform(0,top);paintCards(g,labels()); }
        const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        return image.Save(L"preview.png",&png)==Ok?0:1;
    }
    smoke=!wcscmp(args,L"--smoke");
    WNDCLASSW wc{};wc.hInstance=app;wc.lpfnWndProc=windowProc;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"DQM4Replay";
    if(!RegisterClassW(&wc))return 1;
    const DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    int width=std::min(W,GetSystemMetrics(SM_CXSCREEN)*9/10);
    RECT r{0,0,width,width*H/W};AdjustWindowRect(&r,style,FALSE);
    HWND h=CreateWindowW(wc.lpszClassName,L"DQM4 Companion   ·   原野模拟回放",style,
        CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,app,nullptr);
    if(!h)return 2;
    layer=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
        L"STATIC",nullptr,WS_POPUP,0,0,0,0,h,nullptr,app,nullptr);
    if(!layer)return 3;
    ShowWindow(h,smoke?SW_SHOWNOACTIVATE:SW_SHOW);UpdateWindow(h);
    if(!refresh(h))return 4;
    if(smoke){
        SetWindowPos(h,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        SetWindowPos(layer,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        Sleep(100);
        RECT bounds{}; GetClientRect(h,&bounds);
        POINT target{200*bounds.right/W,220*bounds.bottom/H};
        ClientToScreen(h,&target);
        auto hit=WindowFromPoint(target);
        if(hit!=h) return hit==layer?8:9;
        for(int i=0;i<5;++i){
            if(stage!=i || bool(IsWindowVisible(layer))!=(i!=1 && i!=4)) return 5;
            if(GetForegroundWindow()==layer) return 6;
            SendMessageW(h,WM_KEYDOWN,VK_RIGHT,0);
            UpdateWindow(h);
        }
        DestroyWindow(h);return 0;
    }
    SetTimer(h,1,500,nullptr);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return 0;
}
}
int WINAPI wWinMain(HINSTANCE app,HINSTANCE,LPWSTR args,int) {
    SetProcessDPIAware();
    GdiplusStartupInput input; ULONG_PTR token{};
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 7;
    int result=run(app,args);
    GdiplusShutdown(token);
    return result;
}
