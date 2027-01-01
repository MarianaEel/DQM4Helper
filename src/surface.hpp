#pragma once
#include "draw.hpp"
namespace hud {
struct Wish {
    std::wstring name,quantity;
    bool ready;
    enum Kind { normal, detail, group, allocation } kind=normal;
};
struct Panel {
    Box box{};
    std::vector<Wish> rows;
    size_t total=0;
    int page=0,pages=1;
    std::wstring clue;
    float zoom=1.f;
    int alpha=255;
    std::wstring summary,title,action,step;
    static constexpr int taskBase=108,taskLine=26;
    int height()const{
        if(!summary.empty())return 34;
        return action.empty()?82+int(rows.size())*29:taskBase+int(rows.size())*taskLine;
    }
};
// Leave the whole right-hand instruction visible. Only long labels can yield
// space, and the two columns share a baseline even at a small field zoom.
inline void taskLine(Graphics& g,int x,int y,int width,const std::wstring& left,const std::wstring& right,
                     int size,DWORD ink,DWORD accent,bool bold=false,bool emphasis=true){
    StringFormat format;
    format.SetFormatFlags(StringFormatFlagsNoWrap);
    format.SetTrimming(StringTrimmingEllipsisCharacter);
    for(int pt=size;pt>=11;--pt){
        Font first(L"Microsoft YaHei",REAL(pt),bold?FontStyleBold:FontStyleRegular,UnitPixel);
        Font second(L"Microsoft YaHei",REAL(pt),emphasis?FontStyleBold:FontStyleRegular,UnitPixel);
        auto measure=[&](const std::wstring& s,Font& font){
            if(s.empty())return 0;
            RectF bounds;
            g.MeasureString(s.c_str(),-1,&font,PointF(0,0),&format,&bounds);
            return int(std::ceil(bounds.Width))+2;
        };
        int r=measure(right,second),gap=left.empty() || !r?0:6;
        if(pt>11 && measure(left,first)+gap+r>width)continue;
        r=std::min(r,width-gap);
        const REAL topY=REAL(y+(size-pt)/2);
        if(!left.empty()){
            SolidBrush brush{Color(ink)};
            g.DrawString(left.c_str(),-1,&first,RectF(REAL(x),topY,REAL(width-r-gap),REAL(size+10)),&format,&brush);
        }
        if(r){
            SolidBrush brush{Color(accent)};
            format.SetAlignment(StringAlignmentFar);
            g.DrawString(right.c_str(),-1,&second,RectF(REAL(x+width-r),topY,REAL(r),REAL(size+10)),&format,&brush);
        }
        return;
    }
}
inline void paintTask(Graphics& g,const Panel& panel){
    const auto b=panel.box;
    taskLine(g,b.x+35,b.y+10,b.w-47,panel.title,L"F10 菜单",15,white,soft,true,false);
    taskLine(g,b.x+13,b.y+46,b.w-26,panel.action,panel.step,15,gold,soft,true,false);
    int y=b.y+76;
    for(const auto& r:panel.rows){
        bool group=r.kind==Wish::group,detail=r.kind==Wish::detail;
        int pad=r.kind==Wish::allocation?30:14;
        if(group){spark(g,b.x+18,y+10,5,skyBlue);pad=29;}
        taskLine(g,b.x+pad,y,b.w-pad-13,r.name,r.quantity,14,
                 group?skyBlue:detail?soft:white,detail?soft:r.ready?mint:gold,group,!detail);
        y+=Panel::taskLine;
    }
    rule(g,b.x+14,y,b.w-28,edgeBlue);
    taskLine(g,b.x+13,y+5,b.w-26,panel.clue,{},13,mint,mint);
}
inline void paintPanel(Graphics& g,const Panel& panel) {
    auto b=panel.box;
    pill(g,b,0xf5101622,edgeBlue);
    if(!panel.summary.empty()){
        crestIcon(g,b.x+16,b.y+17,9);
        if(!panel.action.empty()){
            taskLine(g,b.x+31,b.y+6,b.w-39,panel.summary,{},14,gold,gold,true);
            return;
        }
        text(g,panel.summary,b.x+31,b.y+6,b.w-36,14,gold,true);
        return;
    }
    crestIcon(g,b.x+19,b.y+21,11);
    rule(g,b.x+13,b.y+40,b.w-26,edgeBlue);
    if(!panel.action.empty()){paintTask(g,panel);return;}
    text(g,panel.title.empty()?L"原野手记   ·   "+std::to_wstring(panel.total):panel.title,b.x+35,b.y+10,149,16,white,true);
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
