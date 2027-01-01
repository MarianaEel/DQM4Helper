#pragma once
#include "lineup_advice.hpp"

namespace hud {
struct LineupPage : LineupAdvice {
    enum Page { overview,plans,detail,roster,live,confirm,alternatives,settings };
    enum Action { home=1,tasks,dex,bag,fieldMenu,advanced,loadParty,edit,openLive,prevPage,nextPage,
        compareOther,compareStudy,savePlan,approve,back,clearPlan,confirmMember,training,
        findTree,acceptRemove,legacy,progress,reload,backToBook,allOffers,partyGuard,category=35,choose=50,configure=60,lock=65,chooseRole=70,openRoute=90,
        reviewMember=100,train=110,stop=120,change=130,drop=140,pick=200 };
    bool visible=false,returnHere=false;
    Page page=overview;
    int row=0,option=0,offset=0,perPage=6,total=0,filter=0,stage=-1;
    uint64_t computed=UINT64_MAX;
    bool allowBreed=false;
    std::array<std::vector<Option>,4> offers;
    std::vector<Key> shown;
    std::vector<int> choices;
    std::wstring query;
    std::array<int,4> featured{};
    struct CachedRoute {
        uint64_t revision=UINT64_MAX;
        Slot slot;
        HuntAccess access;
        Trail trail;
    };
    std::array<CachedRoute,4> cached;
    int pending=0;
    Plan proposed;
    Key replacement;
    static std::wstring lv(const Individual& u){
        return (u.level>0?L"Lv."+num(u.level):L"等级待核对")+L"  ·  "+sizeName(u.size);
    }
    static DWORD color(int role){
        return role==heal?mint:role==clear?gold:role==strike?skyBlue:lilac;
    }
    static std::wstring actor(const Book& b,Key key){
        return b.name(key.id)+L" "+uid(key.uid);
    }
    static std::wstring actions(const Profiles::Stats& profile,int size,int level){
        std::wstring label=L"1 次";
        for(int i=0;i<(size==2?6:3);++i)if(Profiles::unlocked(i,level)){
            auto& name=profile.traits[i];
            if(name.ends_with(L"次行动"))label=name.substr(0,name.size()-3)+L" 次";
        }
        return sizeName(size)+L" · "+num(size)+L" 格 · 每回合 "+label;
    }
    void resetPage(Page where){
        page=where;offset=option=pending=0;shown.clear();proposed={};replacement={};message.clear();query.clear();
    }
    void resetProfile(){
        resetPage(overview);visible=returnHere=false;row=0;computed=UINT64_MAX;cached={};
    }
    bool selected()const{return unsigned(row)<rows.size();}
    int alternate(bool trainInPlace)const{
        if(!selected() || unsigned(option)>=offers[row].size())return -1;
        const auto& active=offers[row][option].plan;
        int fallback=-1;
        for(int j=0;j<int(offers[row].size());++j){
            if(j==option)continue;
            auto& p=offers[row][j].plan;
            if(trainInPlace){
                if(p.kind==study && active.kind!=study)return j;
            }else if(p.kind!=study && p.spends()!=active.spends()){
                if(p.id==active.id)return j;
                if(fallback<0)fallback=j;
            }
        }
        return fallback;
    }
    int jobs()const{
        return int(std::count_if(rows.begin(),rows.end(),[](auto& r){return r.plan.kind!=none;}));
    }
    template<class UI> bool enabled(const UI& u)const{
        return !bad && !file.empty() && !u.book.waitingForSave && !u.reserveLoadError &&
            (u.offline || u.book.liveRanch) && file==path(u.book,u.teamFolder());
    }
    template<class UI> void refresh(UI& u){
        auto access=u.trailAccess();
        bool breed=access.breeding || access.estimated;
        const int region=std::clamp(StageGuide::detectStage(u.trailSettings()),0,3);
        if(computed==u.book.revision && breed==allowBreed && stage==region)return;
        computed=u.book.revision;allowBreed=breed;stage=region;
        offers={};
        if(u.frozen && enabled(u))for(int i=0;i<int(rows.size());++i)
            offers[i]=suggest(u.book,u.art,*u.frozen,u.pins,i,breed,stage);
        if(!selected() && (page==detail || page==alternatives || (page==confirm && pending!=loadParty)))resetPage(overview);
        if(selected() && unsigned(option)>=offers[row].size())option=0;
    }
    struct Step {
        Trail tree;
        TrailWork work;
        const Individual* result=nullptr;
        std::wstring title,detail;
    };
    template<class UI> Step step(UI& u,int i){
        Step s;
        if(!u.frozen || !enabled(u)){s.title=L"请同步当前存档";return s;}
        const auto& r=rows[i];auto& p=r.plan;
        auto access=u.trailAccess();
        auto& cache=cached[i];
        if(cache.revision!=u.book.revision || cache.slot!=r || cache.access.places!=access.places ||
           cache.access.breeding!=access.breeding || cache.access.estimated!=access.estimated || cache.access.limit!=access.limit){
            cache={u.book.revision,r,access,route(u.book,r,*u.frozen,u.pins,u.art.skillCtx,access)};
        }
        auto t=cache.trail;
        for(int j=0;j<int(rows.size());++j)if(i!=j){
            for(auto key:{rows[j].who,rows[j].plan.a,rows[j].plan.b})if(key.uid)t.team.keep[key.uid]=key.id;
        }
        auto checks=t.check(u.book,*u.frozen,u.pins,access,&u.art.skillCtx);
        s.work.refresh(u.book,u.art,t,checks,access);
        s.tree=std::move(t);
        auto v=checks.empty()?nullptr:u.book.findUnit(checks[0].uid);
        if(v && s.work.achieved && p.fits(*v) && !contains(rows,v->uid,i) && v->skillSp(p.tree)>=p.sp &&
           (p.kind!=study || v->uid==r.who.uid) && (p.kind!=swap || v->uid==p.a.uid)){
            s.result=v;s.title=p.kind==study?L"已学会 "+p.move:L"可接替 · "+actor(u.book,Key::of(*v));
            s.detail=lv(*v)+L"   ·   "+p.tree+L" "+num(v->skillSp(p.tree))+L" SP";
        }else if(!s.work.tasks.empty()){
            auto& q=s.work.tasks.front();
            s.title=TrailWork::labels[q.kind]+std::wstring(L"  ·  ")+q.title;s.detail=q.detail;
        }else{
            s.title=L"核对目标个体与技能";s.detail=TrailWork::join(p.keep);
        }
        return s;
    }
    static void panorama(Graphics& g,int w,int horizon,int h){
        LinearGradientBrush sky(Point(0,horizon),Point(0,horizon+h),Color(0xff364e7b),Color(0xffedaf83));
        g.FillRectangle(&sky,0,horizon,w,h);
        SolidBrush sun(Color(0xffffe0a2));int x=w*62/100;
        g.FillEllipse(&sun,x-30,horizon+h/2-28,60,60);
        for(int k=0;k<3;++k){
            std::vector<Point> points;
            for(int j=0;j<=32;++j){
                int y=horizon+h*(48+16*k+(j*13+17*k)%23-12)/100;
                points.emplace_back(j*w/32,y);
            }
            points.emplace_back(w,horizon+h);points.emplace_back(0,horizon+h);
            SolidBrush ridge(Color(k==0?0xff756581:k==1?0xff495674:0xff20354e));
            g.FillPolygon(&ridge,points.data(),int(points.size()));
        }
        SolidBrush castle(Color(0xff263650));
        for(int i=0;i<5;++i){
            int tx=w*73/100+i*14,ty=horizon+h/3+abs(i-2)*9;
            g.FillRectangle(&castle,tx-7,ty,14,horizon+h-ty);
            Point roof[]={{tx-10,ty},{tx,ty-21},{tx+10,ty}};
            g.FillPolygon(&castle,roof,3);g.FillRectangle(&sun,tx-2,ty+5,3,6);
        }
        LinearGradientBrush shade(Point(0,0),Point(w*65/100+2,0),Color(journalInk),Color(0x00101622));
        g.FillRectangle(&shade,0,horizon,w*65/100,h);
        LinearGradientBrush mist(Point(0,horizon+h/2),Point(0,horizon+h),Color(0x00101622),Color(journalInk));
        g.FillRectangle(&mist,0,horizon+h/2,w,h-h/2);
    }
    template<class UI,class Desk> void paint(UI& u,Desk& d,Graphics& g,int width,int height){
        refresh(u);
        auto& b=u.book;
        const int pad=std::max(24,(width-1230)/2),w=width-pad*2,end=pad+w;
        const int floor=height-56;
        const bool searchView=page==roster || page==alternatives;
        if(d.finder && (!searchView || d.progressPanel) && IsWindowVisible(d.finder)){
            ShowWindow(d.finder,SW_HIDE);SetFocus(d.window);
        }
        auto search=[&](int x,int y,int wide){
            pill(g,{x,y,wide,35},panelBlue,edgeBlue);
            if(!d.finder){text(g,query.empty()?L"搜名称、编号、技能":query,x+12,y+7,wide-20,14,soft);return;}
            if(d.progressPanel)return;
            if(!IsWindowVisible(d.finder)){
                d.restoringFinder=true;
                SetWindowTextW(d.finder,query.c_str());
                SendMessageW(d.finder,0x1501,TRUE,reinterpret_cast<LPARAM>(L"搜名称、编号、技能"));
                d.restoringFinder=false;
            }
            SetWindowPos(d.finder,nullptr,int((x+10)*d.dpi),int((y+6)*d.dpi),int((wide-20)*d.dpi),int(24*d.dpi),
                         SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
        };
        auto matches=[&](Species id){
            return query.empty() || u.fits(id,b.entries.at(id),query==L"火焰怪"?L"烈焰怪":query);
        };
        auto hot=[&](Box r){return d.inside(r,d.mx,d.my);};
        auto button=[&](int x,int y,int wide,const std::wstring& label,int cmd,bool active=false){
            d.button(g,{x,y,wide,34},label,Desk::journal,cmd,active);
        };
        auto tab=[&](int x,int wide,const std::wstring& label,int cmd,bool active=false){
            Box rect{x,4,wide,52};
            text(g,label,x+10,18,wide-12,15,active?gold:hot(rect)?white:soft,true);
            if(active){rule(g,x+6,54,wide-16,gold);rule(g,x+6,55,wide-16,gold);}
            d.add(rect,Desk::journal,cmd);
        };
        spark(g,pad+12,28,14,gold);
        text(g,L"原野手记",pad+38,12,120,21,white,true);
        bool planPage=page==plans || (page==confirm && (pending==clearPlan || pending==confirmMember));
        tab(pad+174,98,L"我的队伍",home,!planPage);
        tab(pad+285,125,L"培养计划"+(jobs()?L"  "+num(jobs()):L""),tasks,planPage);
        tab(pad+426,72,L"图鉴",dex);
        tab(end-306,72,L"牧场",bag);
        tab(end-224,104,u.offline?L"探索图鉴":L"原野探索",fieldMenu);
        button(end-112,11,112,u.treeIsRoot?L"关闭手记":L"返回手记",backToBook);
        rule(g,0,57,width);
        auto section=[&](const std::wstring& name,const std::wstring& sub){
            text(g,name,pad,76,w-170,23,white,true);
            text(g,sub,pad,113,w-158,14,soft);
            button(end-112,81,112,L"‹  返回",back);
        };
        auto tile=[&](Box rect,int cmd,DWORD tint=panelBlue){
            pill(g,rect,hot(rect)?0xff2a3c56:tint,hot(rect)?skyBlue:edgeBlue);
            d.add(rect,Desk::journal,cmd);
        };
        if(page==overview){
            const bool draft=rows.empty();
            Rows sample=draft?party(b,u.art):rows;
            if(!enabled(u))sample.clear();
            int h=std::clamp(height/6,96,146);
            panorama(g,width,58,h+38);
            text(g,draft?L"建立主线队伍":L"主线队伍",pad,74,w-168,25,white,true);
            auto access=u.trailAccess();
            text(g,(access.estimated?std::wstring(L"进度未确认"):std::wstring(TeamWorkshop::stages[stage]))+
                 L"    ·    "+num(int(sample.size()))+(draft?L" 名出战成员    ":L" 名主力    ")+num(cells(sample))+L" / 4 格",pad,113,w-175,14,white);
            if(!draft)button(end-122,82,122,L"编辑队伍",edit);
            else if(!sample.empty()){
                button(end-288,82,132,L"从牧场选择",change);
                button(end-145,82,145,L"导入出战队伍",loadParty,true);
            }
            int y=h+52,cardH=std::clamp((height-232-h)/2,114,172);
            if(sample.empty()){
                pill(g,{pad,y,w,cardH},panelBlue,edgeBlue);
                text(g,bad?L"主力档案读取失败，原文件已保留":!enabled(u)?L"等待同步游戏存档":L"从牧场选出你的主力",pad+22,y+20,w-210,20,white,true);
                text(g,L"首次同步后可导入出战队伍。以后临时换人、代练都不会覆盖已保存的主力。",pad+22,y+63,w-205,15,soft);
                if(enabled(u))button(end-159,y+39,138,L"从牧场选择",edit,true);
            }else{
                int cw=(w+12)/int(sample.size())-12;
                for(int i=0;i<int(sample.size());++i){
                    auto& r=sample[i];auto v=r.who.get(b);
                    int x=pad+i*(cw+12),sz=std::min(cardH-60,cw>=300?82:62);
                    DWORD tint=color(r.role);
                    tile({x,y,cw,cardH},draft?openLive:choose+i,0xff1b293d);
                    text(g,roles[r.role],x+15,y+9,cw-44,14,tint,true);
                    text(g,L"›",x+cw-25,y+4,20,22,tint);
                    u.art.icon(g,r.who.id,x+15,y+(cardH-sz)/2,sz);
                    int tx=x+29+sz;
                    text(g,b.name(r.who.id),tx,y+cardH/2-25,cw-40-sz,17,white,true);
                    text(g,v?lv(*v):L"原个体待核对",tx,y+cardH/2+3,cw-40-sz,13,soft);
                    auto state=draft?L"出战预览":!v?L"待接替":r.plan.kind?L"查看计划":offers[i].empty()?L"保持现状":
                        offers[i][0].plan.later()?L"后续目标":
                        offers[i][0].plan.kind==study?L"继续培养":L"比较升级";
                    text(g,state,x+15,y+cardH-26,cw-109,13,r.plan.kind?skyBlue:gold,true);
                    text(g,v?Individual::partyLabel(v->party):L"待接替",x+cw-69,y+cardH-26,64,13,soft);
                }
            }
            y+=cardH+12;
            spark(g,pad+9,y+16,9,gold);
            text(g,draft && !sample.empty()?L"当前出战能做什么":L"培养建议",pad+29,y+2,222,18,white,true);
            text(g,draft?L"未保存主力":L"优先利用现有资源",end-132,y+6,132,13,soft);
            y+=39;
            int bottom=floor-66;
            std::vector<int> order;
            featured={};
            // Only show actions that can coexist. Positions not chosen here
            // keep their full set of alternatives on their own page.
            std::set<Species> targets;
            std::set<uint32_t> materials;
            if(!draft)for(int i=0;i<int(rows.size());++i)if(rows[i].plan.kind){
                order.push_back(i);targets.insert(rows[i].plan.id);
            }
            while(!draft && order.size()<3){
                int high=INT_MIN,member=-1;
                for(int i=0;i<int(rows.size());++i){
                    if(std::find(order.begin(),order.end(),i)!=order.end())continue;
                    for(int j=0;j<int(offers[i].size());++j){
                        auto& o=offers[i][j];auto& p=o.plan;
                        if(o.priority<=high)break;
                        if((p.kind!=study && targets.contains(p.id)) || !o.tradeoff.empty() ||
                            materials.contains(p.a.uid) || materials.contains(p.b.uid))continue;
                        high=o.priority;member=i;featured[i]=j;break;
                    }
                }
                if(member<0)break;
                order.push_back(member);
                auto& p=offers[member][featured[member]].plan;
                if(p.kind!=study)targets.insert(p.id);
                if(p.a.uid)materials.insert(p.a.uid);
                if(p.b.uid)materials.insert(p.b.uid);
            }
            int pitch=std::min(82,(bottom-y)/std::max(1,std::min(3,int(order.size()))));
            if(draft && !sample.empty()){
                int covered=0,best=-1,who=0;
                Option preview;
                LineupAdvice test;
                test.rows=sample;
                for(int i=0;i<int(sample.size());++i){
                    auto v=sample[i].who.get(b);
                    if(!v)continue;
                    covered|=TeamTactics::scan(*v,u.art).mask;
                    if(!u.frozen)continue;
                    test.rows[i].pref=stay;
                    auto options=test.suggest(b,u.art,*u.frozen,u.pins,i,false);
                    for(auto& o:options)if(o.earn==0 && o.priority>best){
                        best=o.priority;preview=o;who=i;
                    }
                }
                std::wstring gaps;
                for(int k:{TeamTactics::sweep,TeamTactics::hit,TeamTactics::healing})
                    if(!(covered&TeamTactics::bit(k)))gaps+=(gaps.empty()?L"":std::wstring(L"、"))+TeamTactics::roles[k];
                int h1=std::min(68,(bottom-y)/3);
                pill(g,{pad,y,w,h1*2},panelBlue,edgeBlue);
                text(g,L"已学招式    "+TeamTactics::describe(covered)+(gaps.empty()?L"":L"      ·      还没确认 "+gaps),
                     pad+18,y+(h1-22)/2,w-40,15,white,true);
                rule(g,pad+16,y+h1,w-32);
                if(best>=0){
                    u.art.icon(g,sample[who].who.id,pad+14,y+h1+(h1-36)/2,36);
                    text(g,title(b,sample[who],preview)+L"    ·    "+preview.reason,pad+62,y+h1+(h1-22)/2,w-197,15,mint);
                    text(g,L"可直接加点",end-116,y+h1+(h1-20)/2,106,14,mint,true);
                }else text(g,L"导入后可逐个位置比较培养、换人和配种的收益。",pad+18,y+h1+(h1-22)/2,w-40,15,soft);
                text(g,L"只需导入一次。正在带练时，可以直接从牧场选主力。",pad+4,y+h1*2+9,w,14,soft);
            }else if(order.empty()){
                text(g,draft?L"只需导入一次。如果正在代练，可以直接从牧场选主力。":L"没有可确认的升级。可以调整职责，或打开模板查看远期方向。",pad+4,y+12,w-162,15,soft);
                button(end-130,y+5,130,L"查看配队模板",advanced);
            }
            for(int n=0;n<std::min(3,int(order.size()));++n){
                int i=order[n];const auto& r=rows[i];
                std::wstring label,sub,fee;
                if(r.plan.kind){
                    auto a=step(u,i);label=b.name(r.plan.id)+L"  ·  "+a.title;sub=a.detail;fee=L"计划中";
                }else{
                    auto& o=offers[i][featured[i]];label=title(b,r,o);sub=o.reason;fee=cost(o);
                }
                Box rect{pad,y,w,pitch-2};
                tile(rect,choose+i,0xff182334);
                u.art.icon(g,r.who.id,pad+12,y+(pitch-38)/2,36);
                text(g,label,pad+64,y+pitch/2-23,w-346,15,white,true);
                text(g,sub,pad+64,y+pitch/2,w-346,13,soft);
                text(g,fee,end-265,y+pitch/2-11,158,13,color(r.role));
                text(g,r.plan.kind?L"继续计划  ›":L"看方案  ›",end-97,y+pitch/2-12,95,14,skyBlue,true);
                y+=pitch;
            }
            tile({pad,floor-55,w,46},openLive);
            text(g,L"游戏出战",pad+16,floor-45,94,15,white,true);
            int x=pad+108,temporary=0;
            for(auto& s:party(b,u.art)){
                u.art.icon(g,s.who.id,x,floor-50,35);x+=42;
                if(std::none_of(rows.begin(),rows.end(),[&](auto& a){return a.who==s.who;}))++temporary;
            }
            text(g,draft?L"尚未设置主力":temporary?num(temporary)+L" 名临时成员，主力不变":L"与长期主力分开管理",x+8,floor-43,end-x-148,14,soft);
            text(g,L"查看阵容  ›",end-108,floor-44,103,14,skyBlue,true);
        }
        if(page==detail && selected()){
            const auto& r=rows[row];auto self=r.who.get(b);
            section(std::wstring(roles[r.role])+L"    /    "+actor(b,r.who),
                self?lv(*self)+L"   ·   "+Individual::partyLabel(self->party)+L"   ·   "+(self->unspentSp<0?std::wstring(L"余点未知"):L"可用 "+num(self->unspentSp)+L" SP"):L"原个体未出现在当前快照中");
            auto core=self?current(moves(*self,r.role,u.art)):Move{};
            auto style=r.style.empty()?core.style:r.style;
            const std::wstring pref[]={L"保持职责",style.empty()?L"同类招式":L"只用"+style,L"保留这只"};
            for(int j=0;j<3;++j)button(pad+j*112,148,103,pref[j],lock+j,r.pref==j);
            button(end-126,148,126,L"调整成员职责",configure+row);
            if(offers[row].empty()){
                text(g,L"现有数据里没有符合偏好的升级方案。",pad,235,w,20,white,true);
                text(g,!allowBreed?L"游戏进度尚未开放配种，当前仅比较已持有的怪物和技能。":L"请核对牧场、已学招式和角色定位。可以查看进度或从配队模板选远期目标。",pad,280,w,15,soft);
                button(pad,332,132,L"游戏进度",progress);button(pad+146,332,136,L"配队模板",advanced);
            }else{
                auto& o=offers[row][option];auto& p=o.plan;
                int split=pad+w/2;
                int y=198;
                auto unit=[&](int x,Species id,const std::wstring& label,const std::wstring& sub,bool before){
                    pill(g,{x,y,w/2-20,86},before?panelBlue:0xff183538,before?edgeBlue:mint);
                    u.art.icon(g,id,x+12,y+12,62);
                    text(g,label+L"    "+b.name(id),x+88,y+13,w/2-123,17,before?white:mint,true);
                    text(g,sub,x+88,y+48,w/2-123,14,soft);
                };
                unit(pad,r.who.id,L"当前",core.name.empty()?L"尚无可确认的招式":
                     sizeName(r.size)+L"   ·   "+core.name+(core.paid<core.sp?L"（待学）":L"")+L"   "+core.tree+L" "+num(core.paid)+L" SP",true);
                text(g,L"→",split-13,y+27,32,19,gold,true);
                unit(split+20,p.id,kinds[p.kind],sizeName(p.size)+L"   ·   "+p.move+L"   "+num(p.sp)+L" SP",false);
                int line=std::clamp((floor-354)/6,30,51);
                y+=97;
                auto info=[&](const std::wstring& key,const std::wstring& val,DWORD tint=white){
                    rule(g,pad,y,w);text(g,key,pad+8,y+6,132,14,soft);text(g,val,pad+145,y+6,w-151,15,tint);y+=line;
                };
                info(L"提升方向",o.reason,mint);
                auto& a=u.art.profiles.at(r.who.id);auto& c=u.art.profiles.at(p.id);
                auto target=p.kind==swap?p.a.get(b):self;
                int targetLevel=p.pairs()?20:target?target->level:1;
                auto before=actions(a,r.size,self?self->level:1);
                auto after=actions(c,p.size,targetLevel);
                info(L"位置与行动",before+(before==after?L"    ·    不变":L"    →    "+after)+(p.pairs()?L"   （目标 Lv.20）":L""));
                std::wstring delta;
                for(int j:{4,2,3,1,0,5}){
                    int change=c.cap[j]-a.cap[j];
                    if(change)delta+=std::wstring(TeamWorkshop::statLabel[j])+(change>0?L" +":L" ")+num(change)+L"    ";
                }
                info(L"图鉴上限",delta.empty()?L"不变":delta);
                std::wstring how=p.kind==study?L"直接为当前个体加点":p.kind==swap?L"改用 "+actor(b,p.a):
                    p.kind==seekMate?L"先准备 "+b.name(p.a.id)+L"，再与 "+actor(b,r.who)+L" 配种，得到 "+b.name(p.id):
                    p.kind==seekBody?L"先取得 "+b.name(p.id)+L"，再与 "+actor(b,r.who)+L" 配种，选回 "+b.name(p.id):
                    p.kind==direct?actor(b,r.who)+L" × "+actor(b,p.a)+L" → "+b.name(p.id):
                    p.kind==returnTo?actor(b,p.a)+L" × "+actor(b,r.who)+L" → 选回 "+b.name(p.id):
                    actor(b,p.a)+L" × "+actor(b,p.b)+L" → "+b.name(p.id)+(p.kind==prepare?L"   再与 "+actor(b,r.who)+L" 配种，选回本种":L"");
                info(L"获得方式",how);
                std::wstring skills=p.tree;
                if(p.pairs()){
                    skills+=o.inherit<0?L" 点数待核对":L" 预计继承 "+num(o.inherit)+L" SP，距目标差 "+num(std::max(0,p.sp-o.inherit))+L" 点";
                    if(p.keep.size()>1)skills+=L"   ·   同时保留 "+TrailWork::join({p.keep.begin()+1,p.keep.end()});
                }else skills+=L"   ·   "+p.move;
                info(p.pairs()?L"技能继承":L"目标技能",skills);
                info(L"培养成本",cost(o)+(p.spends()?L"    ·    消耗本位主力，配种前核对体型与技能":p.kind==study?L"    ·    无需换人":L"    ·    保留原主力")+
                     (o.partyMaterial?L"    ·    含临时出战成员":L""),gold);
                if(offers[row].size()>1)button(pad,floor-49,128,L"全部方案",allOffers);
                int cx=pad+139;
                if(alternate(false)>=0){
                    button(cx,floor-49,148,p.spends()?L"看保留主力方案":L"看主力传承方案",compareOther);cx+=158;
                }
                if(alternate(true)>=0)button(cx,floor-49,136,L"看原地培养",compareStudy);
                button(end-166,floor-49,166,o.consent()?L"核对配种亲本  ›":L"加入培养计划",savePlan,true);
            }
        }
        if(page==alternatives && selected()){
            auto& r=rows[row];
            section(b.name(r.who.id)+L"   /   "+roles[r.role],L"按可用材料、招式与特性比较。后续目标还要取得亲本，需在游戏中核对配种预览。");
            const wchar_t* names[]={L"全部",L"继续培养",L"牧场换人",L"现有亲本",L"后续目标"};
            auto group=[](auto& p){return p.later()?4:p.pairs()?3:p.kind;};
            std::array<int,5> counts{};
            choices.clear();
            for(int i=0;i<int(offers[row].size());++i){
                auto& p=offers[row][i].plan;
                if(!matches(p.id) && p.move.find(query)==std::wstring::npos && p.tree.find(query)==std::wstring::npos &&
                    offers[row][i].reason.find(query)==std::wstring::npos)continue;
                int type=group(p);++counts[type];++counts[0];
                if(!filter || filter==type)choices.push_back(i);
            }
            for(int j=0;j<5;++j)button(pad+142*j,145,134,names[j]+std::wstring(L"  ")+num(counts[j]),category+j,filter==j);
            search(pad+711,145,w-711);
            total=int(choices.size());perPage=std::max(1,(floor-249)/68);
            if(offset>=total)offset=0;
            for(int j=0;j<perPage && j+offset<total;++j){
                int k=choices[j+offset];auto& o=offers[row][k];auto& p=o.plan;
                int y=191+j*68;
                tile({pad,y,w,62},pick+j,k==option?0xff263d53:panelBlue);
                u.art.icon(g,p.id,pad+11,y+8,46);
                text(g,b.name(p.id)+L"   ·   "+p.move+L"    /    "+kinds[p.kind],pad+73,y+6,w-405,15,white,true);
                text(g,o.reason,pad+73,y+32,w-365,13,soft);
                text(g,p.spends()?L"消耗主力":L"保留主力",end-270,y+18,86,14,p.spends()?gold:mint);
                text(g,cost(o),end-173,y+18,148,13,soft);
                text(g,L"›",end-24,y+12,20,22,skyBlue);
            }
            if(!total)text(g,L"当前条件下没有这类方案。",pad,213,w,16,soft);
            if(offset)button(pad,floor-50,116,L"‹  上一页",prevPage);
            text(g,num(offset/perPage+1)+L" / "+num(std::max(1,(total+perPage-1)/perPage)),pad+140,floor-44,110,15,soft);
            if(offset+perPage<total)button(pad+252,floor-50,116,L"下一页  ›",nextPage);
        }
        if(page==plans){
            section(L"培养计划",L"按存档跟随实际进度。完成后确认接替，游戏内出战不会自动变化。");
            button(end-258,81,132,L"其他追踪目标",legacy);
            const int pitch=std::min(150,(floor-146)/std::max(1,jobs()));
            int y=148;
            for(int i=0;i<int(rows.size());++i){
                auto& r=rows[i];auto& p=r.plan;if(!p.kind)continue;
                auto a=step(u,i);
                pill(g,{pad,y,w,pitch-8},panelBlue,edgeBlue);
                u.art.icon(g,p.id,pad+16,y+(pitch-68)/2,60);
                int x=pad+92;
                text(g,b.name(r.who.id)+(p.kind==study?L"  ·  "+p.move:L"  →  "+b.name(p.id))+L"     /     "+kinds[p.kind],x,y+9,w-465,16,white,true);
                text(g,a.title,x,y+35,w-465,15,gold,true);
                text(g,a.detail,x,y+59,w-465,13,soft);
                int by=y+(pitch-42)/2;
                if(a.result)button(end-358,by,128,p.kind==study?L"确认完成":L"确认接替",reviewMember+i,true);
                else if(!a.work.trainable.empty())button(end-358,by,128,L"加入代练",train+i,true);
                button(end-220,by,120,p.pairs()?L"查看合成树":L"查看任务",openRoute+i);
                button(end-90,by,76,L"移除",stop+i);y+=pitch;
            }
            if(!jobs()){
                text(g,L"还没有安排培养任务",pad+12,220,w-32,22,white,true);
                text(g,L"从队伍选一个位置，比较提升和代价后再加入计划。",pad+12,271,w-28,16,soft);
                button(pad+12,325,170,L"查看我的队伍",home,true);
            }
        }
        if(page==settings || page==live){
            const bool active=page==live;
            auto list=active?party(b,u.art):rows;
            section(active?L"游戏出战":L"编辑主线队伍",active?L"跟随游戏同步。临时带练不会改动已选主力。":L"选定主力会保护该个体。更改职责和成员后立即保存，仅影响助手。");
            int y=150,stepH=std::min(102,(floor-210)/4);
            if(!active && !list.empty() && !selected())row=0;
            for(int i=0;i<int(list.size());++i){
                const auto& r=list[i];auto v=r.who.get(b);
                pill(g,{pad,y,w,stepH-6},!active && i==row?0xff25374d:panelBlue,!active && i==row?skyBlue:edgeBlue);
                u.art.icon(g,r.who.id,pad+13,y+10,stepH-26);
                text(g,actor(b,r.who),pad+stepH,y+11,236,16,white,true);
                text(g,v?lv(*v):L"原个体待接替",pad+stepH,y+39,225,13,soft);
                if(active){
                    bool main=std::any_of(rows.begin(),rows.end(),[&](auto& item){return item.who==r.who;});
                    text(g,main?L"主力成员":L"临时出战",pad+340,y+19,160,16,main?mint:gold);
                    std::vector<std::wstring> names;if(v)for(auto& k:v->skills)names.push_back(k.name);
                    text(g,TrailWork::join(names),pad+510,y+19,w-534,15,soft);
                }else if(!r.plan.kind){
                    int ax=end-638;
                    for(int k=0;k<5;++k)button(ax+94*k,y+(stepH-40)/2,89,roles[k],chooseRole+i*5+k,r.role==k);
                    button(end-164,y+(stepH-40)/2,79,L"替换",change+i);
                    button(end-79,y+(stepH-40)/2,68,L"移出",drop+i);
                }else button(end-180,y+(stepH-40)/2,160,L"已有计划 · 查看",tasks);
                y+=stepH;
            }
            if(active && list.empty())text(g,L"还没有同步到完整的出战队伍。",pad,y+10,w,16,soft);
            if(!active && enabled(u) && cells(rows)<4)button(pad,y+4,190,L"＋  从牧场添加主力",change+int(rows.size()),true);
            if(!active && enabled(u) && !party(b,u.art).empty() && !jobs())button(end-174,y+4,174,L"重新导入出战队伍",loadParty);
            if(active){
                button(pad,floor-50,144,L"管理代练",training);
                button(pad+154,floor-50,144,L"出战保护",partyGuard);
            }
        }
        if(page==roster){
            int space=4-cells(rows,row);
            section(L"从牧场选择主力",L"最多可用 "+num(space)+L" 格。其他位置的主力和计划用料已排除。");
            search(end-396,81,260);
            shown.clear();
            std::vector<const Individual*> pool;
            for(auto& v:b.units)if(v.uid && v.synced && v.size>0 && v.size<=space && !v.lineup && b.entries.contains(v.species) &&
                (matches(v.species) || v.nickname.find(query)!=std::wstring::npos || uid(v.uid).find(query)!=std::wstring::npos ||
                std::any_of(v.skills.begin(),v.skills.end(),[&](auto& sk){return sk.name.find(query)!=std::wstring::npos;})))pool.push_back(&v);
            std::stable_sort(pool.begin(),pool.end(),[](auto a,auto c){return a->level>c->level;});
            total=int(pool.size());perPage=3*std::max(1,(floor-206)/92);
            if(offset>=total)offset=0;
            int cw=(w-20)/3;
            for(int n=0;n<perPage && offset+n<total;++n){
                auto& v=*pool[offset+n];shown.push_back(Key::of(v));
                int x=pad+(cw+10)*(n%3),y=147+92*(n/3);
                tile({x,y,cw,82},pick+n);
                u.art.icon(g,v.species,x+12,y+14,54);
                text(g,actor(b,shown.back()),x+78,y+12,cw-86,16,white,true);
                text(g,lv(v)+L"   "+Individual::partyLabel(v.party),x+78,y+42,cw-90,13,soft);
            }
            if(!total)text(g,L"没有符合空位要求的已同步个体。",pad,200,w,17,soft);
            if(offset)button(pad,floor-50,116,L"‹  上一页",prevPage);
            text(g,num(offset/perPage+1)+L" / "+num(std::max(1,(total+perPage-1)/perPage)),pad+140,floor-44,110,15,soft);
            if(offset+perPage<total)button(pad+252,floor-50,116,L"下一页  ›",nextPage);
        }
        if(page==confirm){
            section(L"确认调整",L"只更新本存档的助手记录，不会在游戏中执行任何操作。");
            std::wstring title,sub,extra,ok;
            if(pending==loadParty){
                title=L"把当前出战设为主力？";ok=L"导入出战队伍";
                for(auto& r:party(b,u.art))sub+=(sub.empty()?L"":L"    /    ")+actor(b,r.who);
                extra=L"原阵容将被替换。以后临时换人不影响长期主力。";
            }else if(selected()){
                auto& r=rows[row];
                if(pending==approve){
                    title=actor(b,r.who)+L"  →  "+b.name(proposed.id);
                    sub=proposed.spends()?L"会用掉主力 "+actor(b,r.who):L"保留原主力，使用";
                    if(proposed.later())sub+=L"   ·   还需取得 "+b.name(proposed.a.id);
                    for(auto key:{proposed.a,proposed.b})if(key.uid){
                        auto v=key.get(b);
                        sub+=L"   "+actor(b,key)+(v && v->needsConsent()?L"（出战中）":L"");
                    }
                    extra=L"选留 "+TrailWork::join(proposed.keep)+L"。只为本计划放行，配种前请确认体型和继承点数。";
                    ok=L"允许传承，加入计划";
                }else if(pending==clearPlan){
                    title=L"移除「"+b.name(r.plan.id)+L"」培养计划？";ok=L"移除计划";
                    sub=L"当前主力不变。独立固定的合成树和已加入的代练任务会保留。";
                }else if(pending==acceptRemove){
                    title=L"移出主力 · "+actor(b,r.who);ok=L"确认移出";
                    sub=L"移出后解除该位置的自动保护。手动保留与游戏出战保持不变。";
                }else{
                    title=r.plan.kind==study?actor(b,r.who)+L"  ·  已学会 "+r.plan.move:
                        actor(b,r.who)+L"  →  "+actor(b,replacement);
                    sub=L"核对同步个体后完成计划。保留位置职责，不改变游戏出战。";
                    extra=L"已核对目标体型、技能树和核心招式。配种血统请在游戏内确认。";
                    ok=r.plan.kind==study?L"完成培养":L"确认接替";
                }
            }
            pill(g,{pad,176,w,190},panelBlue,edgeBlue);
            text(g,title,pad+24,203,w-48,22,white,true);
            text(g,sub,pad+24,261,w-48,16,gold);
            text(g,extra,pad+24,309,w-48,15,soft);
            button(end-315,396,103,L"取消",back);
            if(!ok.empty())button(end-198,396,198,ok,pending,true);
        }
        rule(g,0,floor,width);
        std::wstring footer=bad?L"档案读取失败，未覆盖原文件":message.empty()?
            b.activeLabel()+(u.offline?L"   ·   离线快照":L"   ·   游戏同步")+
            L"    /    主力按个体保留，配种请核对游戏预览":message;
        text(g,footer,pad,floor+17,w-403,13,message.empty() && !bad?soft:gold);
        button(end-396,floor+11,90,L"进度",progress);
        button(end-296,floor+11,92,L"合成树",findTree);
        button(end-194,floor+11,98,L"配队模板",advanced);
        button(end-88,floor+11,88,u.refreshWorkshop?L"刷新":L"代练",u.refreshWorkshop?reload:training);
    }
    template<class UI,class Desk> void handle(UI& u,Desk& d,int cmd){
        auto& b=u.book;
        auto write=[&](Rows nextRows,Page dest,const std::wstring& note){
            if(!enabled(u)){message=L"请先同步当前存档";return;}
            if(commit(b,u.art,u.teamFolder(),std::move(nextRows))){
                resetPage(dest);message=note;computed=UINT64_MAX;
                u.populate();
            }
        };
        auto ask=[&](int what){page=confirm;pending=what;};
        if(cmd==back){
            Page dest=page==confirm?(pending==approve?detail:pending==clearPlan || pending==confirmMember?plans:
                pending==acceptRemove?settings:overview):page==roster?settings:page==alternatives?detail:overview;
            if(page==overview)cmd=backToBook;
            else{int old=option;resetPage(dest);if(dest==detail)option=old;return;}
        }
        if(cmd==backToBook){visible=false;d.closePicker();u.act(UI::trailReturn);return;}
        if(cmd==home || cmd==tasks || cmd==edit || cmd==openLive){
            resetPage(cmd==home?overview:cmd==tasks?plans:cmd==edit?settings:live);return;
        }
        if(cmd==dex || cmd==bag || cmd==fieldMenu || cmd==legacy || cmd==training){
            u.act(cmd==dex?UI::treeDex:cmd==bag?UI::treeManageRanch:cmd==fieldMenu?UI::treeExplore:
                  cmd==legacy?UI::treeGoals:UI::treeManageTeam);
            if(cmd==training)u.act(UI::trainToggle);
            return;
        }
        if(cmd==progress){d.invoke(u,{{},Desk::progress,0,{}});return;}
        if(cmd==partyGuard){d.invoke(u,{{},Desk::myParty,0,{}});return;}
        if(cmd==advanced || cmd==findTree){
            visible=false;d.findTarget(u,0,cmd==advanced?TrailPicker::team:TrailPicker::all);
            d.picker.fromJournal=true;returnHere=true;return;
        }
        if(cmd==reload && u.refreshWorkshop){
            bool ok=u.refreshWorkshop();computed=UINT64_MAX;
            message=ok?L"已刷新牧场快照":L"没有可读取的更新";return;
        }
        if(!enabled(u)){message=L"请先同步游戏存档";return;}
        if(computed!=b.revision || u.book.dirty){computed=UINT64_MAX;message=L"牧场已变化，请重新核对";return;}
        if(cmd==loadParty && !jobs()){
            auto now=party(b,u.art);
            if(now.empty()){message=L"缺少完整的出战名单或体型";return;}
            if(page!=confirm && !rows.empty()){ask(loadParty);return;}
            write(std::move(now),overview,L"主线队伍已保存，后续出战变化不会覆盖主力");return;
        }
        if(cmd==prevPage || cmd==nextPage){
            offset=std::clamp(offset+(cmd==prevPage?-perPage:perPage),0,std::max(0,total-1));return;
        }
        if(cmd==allOffers){page=alternatives;filter=offset=0;message.clear();query.clear();return;}
        if(cmd>=category && cmd<category+5 && page==alternatives){filter=cmd-category;offset=0;return;}
        if(cmd>=change && cmd<change+4){
            row=cmd-change;
            if(row<=int(rows.size()) && (!selected() || !rows[row].plan.kind))resetPage(roster);
            return;
        }
        if(cmd>=pick){
            if(page==alternatives && unsigned(cmd-pick+offset)<choices.size()){
                option=choices[cmd-pick+offset];page=detail;return;
            }
            if(page!=roster || unsigned(cmd-pick)>=shown.size())return;
            auto v=shown[cmd-pick].get(b);
            if(!v || v->lineup || (selected() && rows[row].plan.kind))return;
            auto copy=rows;
            Slot fresh{Key::of(*v),v->size,infer(*v,u.art)};
            if(selected()){
                fresh.role=copy[row].role;
                if(copy[row].pref==sameStyle){fresh.pref=sameStyle;fresh.style=copy[row].style;}
                copy[row]=fresh;
            }else copy.push_back(fresh);
            write(std::move(copy),settings,L"主力已更新，游戏出战不变");return;
        }
        if(cmd>=chooseRole && cmd<chooseRole+20){
            int pos=(cmd-chooseRole)/5;
            if(unsigned(pos)>=rows.size() || rows[pos].plan.kind)return;
            auto copy=rows;copy[pos].role=(cmd-chooseRole)%5;copy[pos].pref=flexible;copy[pos].style.clear();row=pos;
            write(std::move(copy),settings,L"已更新职责");return;
        }
        for(int base:{choose,configure,openRoute,reviewMember,train,stop,drop})if(cmd>=base && cmd<base+4){
            row=cmd-base;if(!selected())return;
            if(base==choose){
                resetPage(rows[row].plan.kind?plans:rows[row].who.get(b)?detail:settings);
                if(unsigned(featured[row])<offers[row].size())option=featured[row];
                return;
            }
            if(base==configure){resetPage(settings);return;}
            if(base==drop && !rows[row].plan.kind){ask(acceptRemove);return;}
            if(!rows[row].plan.kind)return;
            if(base==stop){ask(clearPlan);return;}
            auto a=step(u,row);
            if(base==reviewMember){
                if(a.result){replacement=Key::of(*a.result);ask(confirmMember);}
                return;
            }
            if(a.tree.nodes.empty())return;
            visible=false;
            u.startTrail(std::move(a.tree),false,false);
            returnHere=true;d.picker.returnable=true;d.tasksOpen=true;
            if(base==train && !a.work.trainable.empty()){
                d.checks=u.itinerary.check(b,*u.frozen,u.pins,u.trailAccess(),&u.art.skillCtx);
                d.checkedRevision=b.revision;d.planWork=std::move(a.work);
                d.invoke(u,{{},Desk::queueTraining,0,{}});
            }
            return;
        }
        if(!selected())return;
        auto copy=rows;auto& r=copy[row];
        if(cmd>=lock && cmd<lock+3 && !r.plan.kind){
            r.pref=cmd-lock;
            if(r.pref==sameStyle){
                auto v=r.who.get(b);
                if(!v)return;
                if(r.style.empty())r.style=current(moves(*v,r.role,u.art)).style;
                if(r.style.empty()){message=L"未识别到此职责可用的招式";return;}
            }else r.style.clear();
            write(std::move(copy),detail,L"偏好已保存，建议已重新计算");return;
        }
        if(cmd==compareOther || cmd==compareStudy){
            int which=alternate(cmd==compareStudy);
            if(which>=0)option=which;
            return;
        }
        if(cmd==clearPlan && pending==cmd){
            r.plan={};write(std::move(copy),plans,L"培养计划已移除");return;
        }
        if(cmd==acceptRemove && pending==cmd && !r.plan.kind){
            copy.erase(copy.begin()+row);row=0;write(std::move(copy),settings,L"已移出主力");return;
        }
        if(cmd==confirmMember && pending==cmd && r.plan.kind){
            auto a=step(u,row);
            if(!a.result || replacement!=Key::of(*a.result)){resetPage(plans);message=L"候选已变化，请重新核对";return;}
            r.who=replacement;r.size=a.result->size;r.plan={};
            write(std::move(copy),overview,L"培养完成，已更新主力。游戏出战保持不变");return;
        }
        if((cmd==savePlan || (cmd==approve && pending==cmd)) && !r.plan.kind && unsigned(option)<offers[row].size()){
            Plan p=offers[row][option].plan;
            if(cmd==savePlan && offers[row][option].consent()){proposed=p;ask(approve);return;}
            if(cmd==approve && proposed!=p){resetPage(detail);message=L"候选已变化，请重新核对";return;}
            if(p.pairs())for(auto& v:b.units)if(v.uid && v.synced && v.species==p.id)p.prior.insert(v.uid);
            r.plan=std::move(p);
            write(std::move(copy),plans,L"已加入培养计划。实际配种和加点请在游戏中完成");return;
        }
    }
};
}
