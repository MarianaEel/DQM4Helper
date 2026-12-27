#pragma once
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "layout.hpp"

namespace hud {
using namespace Gdiplus;
constexpr int W=1024,H=576,top=95,area=360;
constexpr DWORD mint=0xff85dfcb,gold=0xffffce82,lilac=0xffc9b3ff,white=0xfff7f7fa,soft=0xffb8bcce;
constexpr DWORD journalInk=0xff101622,panelBlue=0xff1d2738,edgeBlue=0xff344760;
constexpr DWORD skyBlue=0xff98c9fa,blossom=0xffff9ac7;
inline void spark(Graphics& g,int x,int y,int r,DWORD tint){
    int k=std::max(1,r/4);
    Point pts[]={{x,y-r},{x+k,y-k},{x+r,y},{x+k,y+k},{x,y+r},{x-k,y+k},{x-r,y},{x-k,y-k}};
    SolidBrush brush{Color(tint)};g.FillPolygon(&brush,pts,8);
}
inline void rule(Graphics& g,int x,int y,int w,DWORD tint=0xff2f3a4d){
    SolidBrush brush{Color(tint)};g.FillRectangle(&brush,x,y,w,1);
}
inline std::wstring wide(const std::string& s) {
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.c_str(),-1,nullptr,0);
    if (!n) return L"未知";
    std::wstring result(n,0);
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.c_str(),-1,result.data(),n);
    result.resize(n-1);
    return result;
}
inline void text(Graphics& g,const std::wstring& value,int x,int y,int w,int size,DWORD color,bool bold=false) {
    Font font(L"Microsoft YaHei",REAL(size),bold?FontStyleBold:FontStyleRegular,UnitPixel);
    SolidBrush brush{Color(color)};
    StringFormat fmt;
    fmt.SetFormatFlags(StringFormatFlagsNoWrap);
    fmt.SetTrimming(StringTrimmingEllipsisCharacter);
    g.DrawString(value.c_str(),-1,&font,RectF(REAL(x),REAL(y),REAL(w),REAL(size+14)),&fmt,&brush);
}
inline void pill(Graphics& g,Box b,DWORD fill,DWORD stroke) {
    GraphicsPath path;
    int r=std::min({18,b.w,b.h});
    path.AddArc(b.x,b.y,r,r,180,90);
    path.AddArc(b.x+b.w-r,b.y,r,r,270,90);
    path.AddArc(b.x+b.w-r,b.y+b.h-r,r,r,0,90);
    path.AddArc(b.x,b.y+b.h-r,r,r,90,90);
    path.CloseFigure();
    SolidBrush brush{Color(fill)};
    Pen pen{Color(stroke)};
    g.FillPath(&brush,&path);
    g.DrawPath(&pen,&path);
}
inline void crestIcon(Graphics& g,int x,int y,int r){
    Pen outline{Color(gold),r>12?1.6f:1.1f};
    int w=r*5/6;
    Point points[]={{x,y-r},{x+w,y},{x,y+r},{x-w,y}};
    g.DrawPolygon(&outline,points,4);spark(g,x,y,2*r/3,gold);
}
inline void configure(Graphics& g) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
}
inline DWORD tagColor(const field::Card& c){
    if(c.format){
        if(c.order==70)return lilac;
        if(c.order==65 || c.order==40 || c.order==10)return mint;
        if(c.order==20)return skyBlue;
    }
    return c.plant==1 ? mint : c.plant==2 ? blossom : c.medal || c.shortage.value_or(0)>0 ? gold : c.container ? skyBlue : c.candidate ? mint : c.uncollected ? lilac : soft;
}
inline void paintCards(Graphics& g,const std::vector<Label>& labels) {
    configure(g);
    for (const auto& l: labels) {
        auto b=l.rect;
        auto& c=l.card;
        auto accent=tagColor(c);
        if(c.format==1)continue;
        Pen p{Color(accent),1.2f};
        g.DrawLine(&p,l.ax,l.ay,std::clamp(l.ax,b.x+10,b.x+b.w-10),b.y>l.ay?b.y:b.y+b.h);
        SolidBrush dot{Color(accent)};
        g.FillEllipse(&dot,l.ax-3,l.ay-3,6,6);
    }
    for (const auto& l: labels) {
        auto b=l.rect;
        auto& c=l.card;
        bool need=c.shortage.value_or(0)>0;
        auto accent=tagColor(c);
        if(c.format==1 || c.format==2){
            pill(g,b,0xf4101622,accent&0xb8ffffff);
            text(g,c.icon,b.x+5,b.y+(c.format==1?2:5),20,15,accent,true);
            if(c.format==2){
                int tail=int(c.caption.size())*15;
                if(!c.container){
                    auto title=wide(c.actor.label)+(c.rank.empty()?L"":L" "+wide(c.rank));
                    text(g,title,b.x+25,b.y+4,b.w-tail-30,16,white,true);
                }
                if(tail)text(g,c.caption,b.x+b.w-tail-4,b.y+5,tail+3,14,accent,true);
            }
            continue;
        }
        pill(g,b,c.highlighted()||c.selected?0xf4101622:0xe01d2738,c.selected?mint:c.highlighted()?(accent&0xb8ffffff):0x99607895);
        if(c.container && !c.medal && !c.plant)text(g,L"?",b.x+6,b.y+6,16,15,skyBlue,true);
        else if(c.highlighted() || c.selected)spark(g,b.x+12,b.y+17,6,accent);
        else{SolidBrush marker{Color(accent)};g.FillEllipse(&marker,b.x+9,b.y+14,5,5);}
        int rightReserve=c.selected?72:29;
        if(!c.rank.empty() && !c.container && !c.plant)rightReserve+=26;
        text(g,wide(c.actor.label),b.x+21,b.y+6,std::max(30,b.w-rightReserve),16,c.highlighted()||c.selected?white:soft,true);
        if(!c.rank.empty() && !c.container && !c.plant){
            int rx=b.x+b.w-(c.selected?74:28);
            DWORD rcol=(c.rank=="X" || c.rank=="S")?gold:c.rank=="A"?lilac:(c.rank=="B" || c.rank=="C")?skyBlue:soft;
            pill(g,{rx,b.y+7,20,18},0xff182233,rcol&0xaaffffff);
            Font rf(L"Microsoft YaHei",11.f,FontStyleBold,UnitPixel);
            SolidBrush rb{Color(rcol)};
            StringFormat rfmt;rfmt.SetAlignment(StringAlignmentCenter);rfmt.SetLineAlignment(StringAlignmentCenter);
            auto rw=wide(c.rank);
            g.DrawString(rw.c_str(),-1,&rf,RectF(REAL(rx),REAL(b.y+7),20.f,18.f),&rfmt,&rb);
        }
        if(c.selected)text(g,L"选中",b.x+b.w-48,b.y+8,44,13,mint,true);
        if(b.h<50) continue;
        int x=b.x+11;
        if(c.uncollected) {text(g,L"未收集",x,b.y+30,58,14,lilac,true); x+=60;}
        std::wstring detail;
        if(c.skillTag.starts_with(L"阵容补抓"))detail=c.skillTag;
        else if(c.target){
            detail=(c.owned?std::to_wstring(*c.owned):L"?")+L" / "+std::to_wstring(c.target);
            detail+=!c.shortage?L"  未知":need?L"  缺 "+std::to_wstring(*c.shortage):L"  已够";
        }else if(c.medal)detail=L"小徽章机会";
        else if(!c.skillTag.empty())detail=L"技能 · "+c.skillTag;
        else if(c.candidate)detail=L"系别候选";
        else if(c.selected || c.unknown || c.detailed)
            detail=c.owned?L"持有 "+std::to_wstring(*c.owned):L"库存未知";
        if(c.detailed && !c.target && !c.unknown && c.actor.level)
            detail+=L"   Lv."+std::to_wstring(*c.actor.level);
        if(c.unknown && !c.target && !c.candidate && !c.medal && c.skillTag.empty())detail=L"图鉴未知  "+detail;
        if(c.target>0 && c.owned){
            int w=b.w-24;
            rule(g,b.x+12,b.y+b.h-6,w,0xff445772);
            int done=int(double(std::min(c.target,*c.owned))*w/c.target);
            if(done>0)rule(g,b.x+12,b.y+b.h-6,done,need?gold:mint);
        }
        text(g,detail,x,b.y+30,b.x+b.w-x-5,14,need || c.medal?gold:(!c.skillTag.empty() || c.candidate)?mint:soft,true);
    }
}
}
