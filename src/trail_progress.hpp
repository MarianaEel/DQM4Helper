#pragma once
#include "hunting.hpp"

namespace hud {
// Edit a copy so a temporary day/night selection, a failed save or Esc never
// changes a live plan. The tree and the team picker share this dialog.
struct TrailProgress {
    Exploration draft;
    bool failed=false;
    int region=0,page=0;
    static constexpr int perPage=12;
    explicit TrailProgress(const Exploration& current):draft(current){
        for(int i=0;i<6;++i)
            for(const auto& z:selected())if(z.starts_with(Exploration::regions[i]))region=i;
    }
    const std::set<std::wstring>& selected()const{return draft.manual?draft.open:draft.guesses;}
    std::vector<int> displayed()const{
        std::vector<int> result;
        for(int i=0;i<int(draft.zones.size());++i)
            if(draft.zones[i].starts_with(Exploration::regions[region]))result.push_back(i);
        return result;
    }
    void turn(int delta){
        page=std::clamp(page+delta,0,std::max(0,(int(displayed().size())-1)/perPage));
    }
    template<class Desk>
    void change(typename Desk::Command cmd,int i){
        switch(cmd){
        case Desk::setProgressTime:if(i>=0 && i<3)draft.time=i;break;
        case Desk::setProgressLimit:if(i>=0 && i<3)draft.limit=i;break;
        case Desk::progressBreed:draft.breeding=!draft.breeding;break;
        case Desk::progressStory:draft.logCleared=!draft.logCleared;break;
        case Desk::progressRegion:if(i>=0 && i<6){region=i;page=0;}break;
        case Desk::progressAll:draft.toggleRegion(region);break;
        case Desk::progressGuess:draft.open=draft.guesses;draft.manual=true;break;
        case Desk::progressArea:
            if(i>=0 && i<int(draft.zones.size())){
                if(!draft.manual){draft.open=draft.guesses;draft.manual=true;}
                const auto& zone=draft.zones[i];
                if(!draft.open.erase(zone))draft.open.insert(zone);
            }
            break;
        case Desk::progressPage:turn(i);break;
        default:break;
        }
    }
    template<class Desk>
    void paint(Desk& d,Graphics& g,int width,int height)const{
        d.links.clear();
        SolidBrush shade{Color(0xbc080f18)};g.FillRectangle(&shade,0,0,width,height);
        const int w=930,h=552,x=(width-w)/2,y=(height-h)/2;
        pill(g,{x,y,w,h},0xff152235,0xff47627f);
        text(g,L"游戏进度",x+26,y+19,140,22,white,true);
        const bool temporary=draft.file.empty();
        text(g,temporary?L"未选择档案，设置仅供本次试算":L"按当前存档保存  ·  时段仅本次有效",x+148,y+25,498,14,temporary?gold:soft);
        d.button(g,{x+w-61,y+16,36,33},L"×",Desk::cancelProgress);
        rule(g,x+23,y+63,w-46);
        const int left=x+26,right=x+350;
        text(g,L"剧情",left,y+82,276,16,white,true);
        auto toggle=[&](int offsetY,const wchar_t* title,bool on,typename Desk::Command cmd){
            Box b{left,y+offsetY,294,42};
            const bool hot=Desk::inside(b,d.mx,d.my);
            pill(g,b,hot?0xff2a4057:panelBlue,hot?skyBlue:edgeBlue);
            text(g,title,left+13,y+offsetY+9,182,15,white);
            text(g,on?L"✓  是":L"否",left+222,y+offsetY+10,66,14,on?mint:soft,true);
            d.add(b,cmd);
        };
        toggle(117,L"已解锁配种",draft.breeding,Desk::progressBreed);
        toggle(168,L"已通关原木地区",draft.logCleared,Desk::progressStory);
        text(g,L"捕获时段",left,y+232,272,16,white,true);
        text(g,L"配队补抓上限",left,y+338,276,16,white,true);
        for(int i=0;i<3;++i){
            d.button(g,{left+i*100,y+265,94,37},i?Exploration::times[i]:L"不限",Desk::setProgressTime,i,draft.time==i);
            d.button(g,{left+i*100,y+371,94,37},i?std::to_wstring(i)+L" 只":L"不补抓",Desk::setProgressLimit,i,draft.limit==i);
        }
        text(g,L"只影响配队推荐，合成树仍列出全部材料。",left,y+419,301,13,soft);
        const auto zones=displayed();
        const int checked=int(std::count_if(zones.begin(),zones.end(),[&](int k){return selected().contains(draft.zones[k]);}));
        text(g,L"已到达的地点",right,y+82,180,16,white,true);
        text(g,(draft.manual?L"已选 ":L"推测 ")+std::to_wstring(selected().size())+L" 个地点",right+416,y+84,139,14,draft.manual?mint:gold,true);
        for(int i=0;i<6;++i){
            d.button(g,{right+93*i,y+116,87,37},Exploration::regionShort[i],Desk::progressRegion,i,region==i);
        }
        text(g,std::wstring(Exploration::regions[region])+L"   "+std::to_wstring(checked)+L" / "+std::to_wstring(zones.size()),
             right,y+177,220,14,skyBlue,true);
        d.button(g,{right+431,y+167,121,34},draft.regionSelected(region)?L"取消本区全选":L"全选本区",Desk::progressAll);
        for(int j=0;j<perPage && page*perPage+j<int(zones.size());++j){
            const int k=zones[page*perPage+j];
            const auto& zone=draft.zones[k];
            const bool on=selected().contains(zone);
            Box b{right+(j%2)*280,y+213+(j/2)*37,272,32};
            const bool hot=Desk::inside(b,d.mx,d.my);
            const auto ink=on?(draft.manual?mint:gold):soft;
            pill(g,b,hot?0xff2a4057:on?0xff1b3541:panelBlue,hot?skyBlue:on?0xff38746f:edgeBlue);
            text(g,on?(draft.manual?L"✓":L"?"):L"□",b.x+11,b.y+5,26,15,ink,true);
            text(g,zone.substr(zone.find(L" · ")+3),b.x+37,b.y+5,225,14,on?white:soft,on);
            d.add(b,Desk::progressArea,k);
        }
        if(!draft.manual && !draft.guesses.empty())
            d.button(g,{right,y+439,166,32},L"确认推测的地点",Desk::progressGuess);
        else if(!draft.manual)text(g,L"勾选已到达的地点后，树上会标出可直抓的怪物。",right,y+445,374,13,gold);
        if(page)d.button(g,{right+377,y+439,83,32},L"上一页",Desk::progressPage,-1);
        if((page+1)*perPage<int(zones.size()))d.button(g,{right+469,y+439,83,32},L"下一页",Desk::progressPage,1);
        rule(g,x+23,y+482,w-46);
        text(g,failed?L"未能保存进度，原设置已保留。请重试或取消。":
             draft.error?L"原进度文件异常，请核对设置后再保存。":
             !draft.manual?L"地点尚未确认，捕获信息仅供预览。":
             d.picker.active?L"更新推荐条件，保留当前列表和筛选。":L"更新捕获提示和任务。需要换路线时再点「重新规划」。",
             left,y+506,542,14,failed || draft.error || !draft.manual?gold:soft);
        d.button(g,{x+w-319,y+497,116,39},L"取消   Esc",Desk::cancelProgress);
        d.button(g,{x+w-190,y+497,165,39},temporary?L"本次应用并返回":L"保存并返回",Desk::applyProgress,0,true);
    }
};
}
