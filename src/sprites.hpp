#pragma once
#include "controls.hpp"
namespace hud {
// Cache each small ARGB card. Camera motion normally only changes its window position.
struct Sprite {
    HWND window{};
    int x=INT_MIN,y=INT_MIN;
    bool visible=false;
    std::wstring key;
    Sprite(bool interactive=false) {
        window=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|
            (interactive?0:WS_EX_TRANSPARENT),L"STATIC",nullptr,WS_POPUP|(interactive?SS_NOTIFY:0),
            0,0,0,0,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    }
    Sprite(const Sprite&)=delete;
    ~Sprite(){if(window)DestroyWindow(window);}
    void hide(){if(visible)ShowWindow(window,SW_HIDE);visible=false;}
    template<class Paint>
    bool place(HDWP& batch,POINT pos,Box size,float scale,int opacity,const std::wstring& stamp,Paint paint){
        if(!window)return false;
        if(stamp!=key){
            SIZE px{LONG(std::ceil(size.w*scale)),LONG(std::ceil(size.h*scale))};
            HDC dc=CreateCompatibleDC(nullptr);
            BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),px.cx,-px.cy,1,32,BI_RGB};
            void* buffer=nullptr;
            HBITMAP dib=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&buffer,nullptr,0);
            if(!dib){DeleteDC(dc);hide();return false;}
            auto old=SelectObject(dc,dib);
            {
                Bitmap image(px.cx,px.cy,px.cx*4,PixelFormat32bppPARGB,static_cast<BYTE*>(buffer));
                Graphics g(&image);configure(g);g.Clear(Color(0,0,0,0));
                g.ScaleTransform(scale,scale);paint(g);
            }
            POINT zero{};BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(opacity),AC_SRC_ALPHA};
            BOOL ok=UpdateLayeredWindow(window,nullptr,&pos,&px,dc,&zero,0,&blend,ULW_ALPHA);
            SelectObject(dc,old);DeleteObject(dib);DeleteDC(dc);
            if(!ok){hide();return false;}
            key=stamp;x=pos.x;y=pos.y;
        }
        if(!visible || x!=pos.x || y!=pos.y){
            constexpr UINT flags=SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_SHOWWINDOW;
            if(batch)batch=DeferWindowPos(batch,window,nullptr,pos.x,pos.y,0,0,flags);
            if(!batch)SetWindowPos(window,nullptr,pos.x,pos.y,0,0,flags);
            visible=true;x=pos.x;y=pos.y;
        }
        return true;
    }
};
class Sprites {
    std::vector<std::unique_ptr<Sprite>> cards;
    Sprite menu{};
public:
    HWND button() const{return menu.window;}
    void clear(){for(auto& c:cards)c->hide();menu.hide();}
    bool draw(HWND owner,const std::vector<Label>& labels,const Panel& panel,float scale){
        POINT origin{};ClientToScreen(owner,&origin);
        auto position=[&](int x,int y)->POINT{
            return {origin.x+LONG(std::round(x*scale)),origin.y+LONG(std::round(y*scale))};
        };
        auto style=std::to_wstring(scale)+L":";
        size_t n=std::min(labels.size(),size_t(36));
        while(cards.size()<n)cards.emplace_back(std::make_unique<Sprite>());
        for(size_t i=n;i<cards.size();++i)cards[i]->hide();
        auto batch=BeginDeferWindowPos(int(n+1));
        for(size_t i=0;i<n;++i){
            auto& l=labels[i];auto& c=l.card;auto b=l.rect;
            // Limit the pointer to the edge of its own label rather than allocating
            // a full-screen bitmap for every frame.
            bool above=l.ay>b.y;
            auto logical=tagBox(c);
            int anchor=std::clamp(int((l.ax-b.x)/c.zoom),12,logical.w-12);
            int pointer=std::clamp((anchor/12)*12,12,logical.w-12);
            auto stamp=style+std::to_wstring(c.actor.species)+L"/"+std::to_wstring(c.target)+L"/"+
                std::to_wstring(c.owned.value_or(-1))+L"/"+std::to_wstring(c.actor.level.value_or(0))+
                L"/"+std::to_wstring(pointer)+L"/"+std::to_wstring(above+2*c.uncollected+4*c.unknown+8*c.detailed+16*c.candidate+32*c.medal+64*c.container+128*c.plant)+wide(c.rank)+wide(c.actor.label);
            stamp+=L"/"+std::to_wstring(c.format)+L"/"+std::to_wstring(c.alpha)+L"/"+std::to_wstring(c.zoom)+
                L"/"+c.icon+L"/"+c.caption+L"/"+c.skillTag+L"/"+std::to_wstring(c.order);
            int dy=above?2:24;
            cards[i]->place(batch,position(b.x-2,b.y-int(dy*c.zoom)),{0,0,logical.w+4,logical.h+26},scale*c.zoom,c.alpha,stamp,
                [&](Graphics& g){
                    Label local{c,{2,dy,logical.w,logical.h},pointer+2,above?logical.h+21:5};
                    paintCards(g,{local});
                });
        }
        auto b=panel.box;
        auto stamp=style+panel.title+L"/"+panel.action+L"/"+panel.step+L"/"+
            std::to_wstring(panel.total)+panel.clue+L"/"+panel.summary+L"/"+
            std::to_wstring(panel.zoom)+L"/"+std::to_wstring(panel.alpha);
        for(auto& r:panel.rows)stamp+=L"|"+r.name+L":"+r.quantity+(r.ready?L"+":L"-")+std::to_wstring(r.kind);
        bool ok=true;
        if(!b.w)menu.hide();
        else ok=menu.place(batch,position(b.x-2,b.y-2),{0,0,b.w+4,b.h+4},scale*panel.zoom,panel.alpha,stamp,[&](Graphics& g){
            Panel p=panel;p.box.x=2;p.box.y=2;paintPanel(g,p);
        });
        if(batch && !EndDeferWindowPos(batch)){clear();return false;}
        return ok;
    }
};
}
