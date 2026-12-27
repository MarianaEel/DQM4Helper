#pragma once
#include "draw.hpp"
namespace hud {
struct Wish {std::wstring name,quantity;bool ready;};
struct Panel {
    Box box{};
    std::vector<Wish> rows;
    size_t total=0;
    int page=0,pages=1;
    std::wstring clue;
    float zoom=1.f;
    int alpha=255;
    std::wstring summary;
};
inline void paintPanel(Graphics& g,const Panel& panel) {
    auto b=panel.box;
    pill(g,b,0xf5101622,edgeBlue);
    if(!panel.summary.empty()){
        crestIcon(g,b.x+16,b.y+17,9);
        text(g,panel.summary,b.x+31,b.y+6,b.w-36,14,gold,true);
        return;
    }
    crestIcon(g,b.x+19,b.y+21,11);
    rule(g,b.x+13,b.y+40,b.w-26,edgeBlue);
    text(g,L"原野手记   ·   "+std::to_wstring(panel.total),b.x+35,b.y+10,149,16,white,true);
    std::wstring hint=L"F10 菜单";
    text(g,hint,b.x+192,b.y+12,85,13,soft);
    int y=b.y+46;
    for(const auto& wish:panel.rows){
        spark(g,b.x+18,y+10,5,wish.ready?mint:gold);
        text(g,wish.name,b.x+29,y,136,14,white);
        text(g,wish.quantity,b.x+166,y,105,14,wish.ready?mint:gold,true);
        y+=29;
    }
    if(!panel.clue.empty()){text(g,panel.clue,b.x+14,y+3,251,13,gold);return;}
    text(g,panel.total>panel.rows.size()?L"打开面板查看全部目标":L"当前持有  /  目标数量",b.x+14,y+3,251,13,soft);
}
inline bool present(HWND host, HWND layer, const std::vector<Label>& cards, int vw, int vh, int offset,
                    const Panel* panel=nullptr) {
    RECT client{}; GetClientRect(host,&client);
    if(client.right<=0 || client.bottom<=0) return false;
    SIZE size{client.right,client.bottom};
    POINT origin{}, zero{}; ClientToScreen(host,&origin);
    HDC dc=CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER),size.cx,-size.cy,1,32,BI_RGB};
    void* pixels=nullptr;
    HBITMAP dib=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    if(!dib){DeleteDC(dc);return false;}
    auto before=SelectObject(dc,dib);
    {
        Bitmap canvas(size.cx,size.cy,size.cx*4,PixelFormat32bppPARGB,static_cast<BYTE*>(pixels));
        Graphics g(&canvas);
        g.Clear(Color(0,0,0,0));
        g.ScaleTransform(REAL(size.cx)/vw,REAL(size.cy)/vh);
        g.TranslateTransform(0,REAL(offset));
        paintCards(g,cards);
        if(panel)paintPanel(g,*panel);
    }
    BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    BOOL ok=UpdateLayeredWindow(layer,nullptr,&origin,&size,dc,&zero,0,&blend,ULW_ALPHA);
    SelectObject(dc,before); DeleteObject(dib); DeleteDC(dc);
    ShowWindow(layer,ok?SW_SHOWNOACTIVATE:SW_HIDE);
    return ok!=FALSE;
}
}
