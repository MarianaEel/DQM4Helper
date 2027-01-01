#pragma once
#include "party.hpp"
#include "team_home.hpp"

namespace hud {
struct TrailTeam : TeamHome {
    struct Member {
        Species id=0;
        std::wstring role,move,detail,reason,primary;
        std::vector<std::wstring> skills;
        std::optional<RanchBuild> build;
    };
    std::vector<Member> members;
    bool stage=true,canRecommend=false;
    bool suggestFirst=true;
    template<class UI>
    void refresh(UI& u){
        canRecommend=!u.reserveLoadError && !u.book.waitingForSave && u.book.hasProfile() && (u.offline || u.book.liveRanch) &&
                     std::any_of(u.book.units.begin(),u.book.units.end(),[](auto& v){return v.synced && v.uid;});
        if(!prepared){
            const bool explicitStage=u.inAdvisor() && u.stageView;
            const int step=explicitStage?u.stageTierIdx:StageGuide::detectStage(u.trailSettings());
            if(u.journey.saved)use(*u.journey.saved);
            else if(explicitStage || u.trailError || !resumePinned(u.storedTrail,u.art,u.stageArchIdx,step))
                resetPreset(u.stageArchIdx,step,u.art);
        }
        if(!canRecommend){stage=true;testing=false;}
        members.clear();
        if(testing){tactics.refresh(u.book,u.art);return;}
        if(stage){
            refreshBuild(u);
            refreshForge(u.book,u.art,u.desk.picker.row);
            for(const auto& slot:draft.slots){
                Member m;
                m.id=slot.species;m.skills=slot.skills();m.primary=slot.move;
                members.push_back(std::move(m));
            }
        }else{
            u.syncAdvisor();
            u.squad.sync(u.advisor,u.book,u.art);
            auto& lineup=u.squad.plan();
            for(int i=0;i<int(lineup.members.size());++i){
                const auto& b=lineup.members[i];
                if(b.moves.empty() || b.stock.empty())continue;
                Member m;
                m.build=b;m.id=b.target;m.role=RanchBuild::roles[b.role()];
                if(!b.depth() && b.stock.front().uid)m.role+=L"  ·  #"+std::to_wstring(b.stock.front().uid);
                const auto& primary=b.moves.front();
                m.primary=primary.move;
                m.move=primary.move+(primary.need?L" · 再投 "+std::to_wstring(primary.need)+L" SP":L" · 已学会");
                m.reason=b.moves.front().trait;
                m.detail=std::wstring(i<lineup.front?L"主力":L"替补")+L" · "+b.stage();
                for(const auto& move:b.moves)
                    if(std::find(m.skills.begin(),m.skills.end(),move.tree)==m.skills.end())m.skills.push_back(move.tree);
                members.push_back(std::move(m));
            }
        }
    }
    template<class UI,class Desk>
    void paint(UI& u,Desk& d,Graphics& g,int x,int w,int height,int row,int& perPage,int& columns){
        if(testing){
            text(g,L"主力实战",x,83,192,20,white,true);
            d.button(g,{x+w-340,80,100,35},L"选材设置",Desk::myParty);
            d.button(g,{x+w-230,80,103,35},L"预览阵容",Desk::teamMode,0);
            d.button(g,{x+w-117,80,117,35},L"整队推荐  ›",Desk::manageTeam);
            matches(u,d,g,x,w,height);return;
        }
        if(stage){
            perPage=columns=4;
            home(u,d,g,x,w,height,row);
            if(presets)choosePreset(u,d,g,x+w+28,height);
            else if(benefits)compareBody(u,d,g,x+w+28,height,row);
            else if(edit>=0)pickerPanel(u,d,g,x+w+28,height,row);
            else if(forge.active())forgePanel(u,d,g,x+w+28,height,row);
            else if(spend>=0)pointsPanel(u,d,g,x+w+28,height,row);
            else if(growth>=0)growthPanel(u,d,g,x+w+28,height,row);
            else if(shopping)supplyPanel(u,d,g,x+w+28,height);
            return;
        }else{
            d.button(g,{x,80,145,35},L"‹  回到出战分析",Desk::teamMode,2);
            d.button(g,{x+w-224,80,98,35},L"游戏进度",Desk::progress);
            d.button(g,{x+w-118,80,118,35},L"整队推荐  ›",Desk::manageTeam);
            if(u.squad.viewing){
                text(g,L"正在使用的队伍",x,142,w-200,17,mint,true);
                d.button(g,{x+w-168,137,168,34},L"看最新推荐",Desk::teamScene,u.squad.scene);
            }else{
                for(int i=0;i<3;++i)d.button(g,{x+i*87,136,79,34},PartyPlanner::scenes[i],Desk::teamScene,i,u.squad.scene==i);
                if(u.advisor.access.breeding)
                    d.button(g,{x+270,136,126,34},u.squad.budget?L"配种 ≤ "+std::to_wstring(u.squad.budget)+L" 次":L"零配种",
                             Desk::teamBudget,(u.squad.budget+1)%3,u.squad.budget>0);
                if(u.advisor.access.limit)
                    d.button(g,{x+404,136,105,34},u.squad.withCatch?L"允许补抓":L"仅牧场",Desk::teamHunt,0,u.squad.withCatch);
            }
            const auto& lineup=u.squad.plan();
            text(g,L"主力 "+std::to_wstring(lineup.slots[0])+L" / 4    ·    替补 "+std::to_wstring(lineup.slots[1])+
                 L" / 4    ·    配种 "+std::to_wstring(lineup.steps)+L" 次",x,187,w-12,15,soft);
        }
        const int y0=232;
        columns=2;
        int rows=std::clamp((height-70-y0)/131,2,4);
        perPage=rows*columns;
        int start=row/perPage*perPage;
        int cw=(w-16)/2,ch=std::min(206,(height-y0-69)/rows-11);
        if(members.empty()){
            text(g,L"当前没有满足条件的队员",x+6,y0+18,w-12,19,white,true);
            text(g,L"可以放宽配种或补抓限制，也可以直接从阶段蓝图选一个培养目标。",x+6,y0+58,w-12,14,soft);
            d.button(g,{x+6,y0+100,150,36},L"看阶段蓝图",Desk::teamMode,1,true);
        }
        for(int i=start;i<std::min(int(members.size()),start+perPage);++i){
            auto& m=members[i];
            const auto& e=u.book.entries.at(m.id);
            int px=x+(i-start)%2*(cw+16),py=y0+(i-start)/2*(ch+11);
            Box box{px,py,cw,ch};
            bool hot=d.inside(box,d.mx,d.my),on=i==row;
            pill(g,box,hot?0xff293c54:on?0xff203248:0xff172334,hot?skyBlue:on?gold:edgeBlue);
            int avatar=ch>=165?60:46,tx=px+avatar+26;
            u.art.icon(g,m.id,px+14,py+13,avatar);
            text(g,u.book.name(m.id),tx,py+11,cw-avatar-150,17,on?gold:white,true);
            text(g,m.detail,px+cw-121,py+14,112,12,soft);
            text(g,wide(e.rank)+L" 级  ·  "+m.role,tx,py+38,cw-avatar-50,14,soft);
            const int base=py+avatar+23;
            std::wstring skills;
            for(auto& sk:m.skills)skills+=(skills.empty()?L"":L"  ·  ")+sk;
            text(g,skills,px+14,base,cw-25,skills.size()>23?13:14,skyBlue,true);
            if(ch>=178 && !m.reason.empty())text(g,m.reason,px+14,base+29,cw-30,13,soft);
            text(g,m.move,px+14,py+ch-32,cw-145,13,mint,true);
            text(g,L"预览合成树  ›",px+cw-114,py+ch-34,107,14,hot?white:gold,true);
            d.add(box,Desk::pickMember,i);
        }
    }
};
}
