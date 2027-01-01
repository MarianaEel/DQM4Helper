#pragma once
#include "team_board.hpp"
#include "team_tactics.hpp"

namespace hud {
struct TeamMatch : TeamBoard {
    TeamTactics tactics;
    bool testing=false;
    template<class UI,class Desk>
    void questions(UI& u,Desk& d,Graphics& g,int w,int height){
        auto& t=tactics;
        text(g,L"实战场景",20,85,w-40,16,white,true);
        int pitch=std::min(75,(height-244)/6);
        for(int i=0;i<TeamTactics::count;++i){
            bool on=i==t.topic,covered=t.isCovered(i);
            int y=120+i*pitch;
            Box b{15,y,w-30,pitch-8};bool hot=d.inside(b,d.mx,d.my);
            pill(g,b,hot?0xff293c54:on?0xff203248:0xff192536,on?gold:hot?skyBlue:edgeBlue);
            text(g,TeamTactics::labels[i],28,y+(b.h-22)/2,w-103,14,on?gold:white,true);
            text(g,covered?L"能应对":L"待补",w-77,y+(b.h-18)/2,58,12,covered?mint:soft,true);
            d.add(b,Desk::testRole,i);
        }
        rule(g,20,height-117,w-40);
        text(g,t.incomplete?L"部分技能或体型待核对":L"只看确认学会的招式",20,height-96,w-40,13,t.incomplete?gold:soft);
        text(g,L"不估算速度、MP 和胜率",20,height-70,w-40,13,soft);
        text(g,u.book.activeLabel(),20,height-40,w-40,13,skyBlue,true);
    }
    static std::wstring identity(const Book& b,uint32_t id){
        auto v=b.findUnit(id);return v?b.name(v->species)+L" "+uid(id):uid(id);
    }
    static std::wstring evidence(const Book& book,const TeamTactics& t,int role){
        for(int j=0;j<int(t.main.size());++j){
            auto& kit=t.main[j];int key=role;
            if(role==TeamTactics::recovery){
                if(j==t.healer)continue;
                if(kit.names[key].empty())key=TeamTactics::healing;
            }
            if(!kit.names[key].empty())return identity(book,kit.id)+L"  ·  "+kit.names[key];
        }
        return L"没有确认能应对的队员";
    }
    template<class UI,class Desk>
    void matches(UI& u,Desk& d,Graphics& g,int x,int w,int height){
        auto& t=tactics;auto& b=u.book;
        auto o=t.active();
        bool covered=t.isCovered(t.topic);
        text(g,L"当前主力   "+n(t.cells)+L" / 4 格",x,132,218,16,white,true);
        text(g,L"点选队员锁定上场  ·  只影响这次试排",x+222,135,w-366,13,soft);
        if(!t.locks.empty())d.button(g,{x+w-118,125,118,32},L"全部解锁",Desk::testLock,-1);
        int pitch=std::clamp((height-600)/3+103,103,170),cardW=(w+12)/4-12;
        for(int j=0;j<int(t.main.size());++j){
            auto& kit=t.main[j];auto v=b.findUnit(kit.id);if(!v)continue;
            int a=x+j*(cardW+12),y=169;
            Box tile{a,y,cardW,pitch};
            bool hot=d.inside(tile,d.mx,d.my),kept=t.locks.contains(v->uid),leaves=o && (o->removed&TeamTactics::bit(j));
            pill(g,tile,hot?0xff293c54:kept?0xff203248:0xff192536,kept?gold:hot?skyBlue:edgeBlue);
            u.art.icon(g,v->species,a+9,y+9,40);
            text(g,b.name(v->species),a+54,y+9,cardW-60,14,white,true);
            text(g,uid(v->uid)+L" · "+sizeOf(v->size),a+54,y+31,cardW-58,12,soft);
            if(pitch>=131)text(g,TeamTactics::describe(kit.mask&~TeamTactics::bit(TeamTactics::recovery)),a+12,y+59,cardW-24,13,skyBlue);
            text(g,kept?L"已锁定":leaves?L"试排换下":o && v->uid==o->id?L"本次加点":L"留在主力",
                 a+12,y+pitch-35,cardW-88,13,kept||leaves?gold:mint,true);
            text(g,v->unspentSp>=0?n(v->unspentSp)+L" SP":L"余点未知",a+cardW-73,y+pitch-35,72,12,soft);
            d.add(tile,Desk::testLock,j);
        }
        if(t.main.empty())text(g,L"未读到当前主力。请先在游戏里编队，或到目标队伍预览培养方向。",x+2,193,w-4,16,soft);
        int y=185+pitch,h=height-y-81;
        int a=x+19,right=x+w-18;
        pill(g,{x,y,w,h},0xff151f2e,edgeBlue);
        text(g,std::wstring(TeamTactics::labels[t.topic])+L"    /    "+(covered?L"当前能应对":o?o->later()?L"再练一段":L"现在能补上":L"暂时缺招"),
             a,y+13,w-323,18,covered?mint:gold,true);
        if(t.choices.size()>1){
            if(t.selected)d.button(g,{right-260,y+11,84,32},L"上一种",Desk::testOption,-1);
            text(g,n(t.selected+1)+L" / "+n(int(t.choices.size())),right-160,y+16,76,13,soft);
            if(t.selected+1<int(t.choices.size()))d.button(g,{right-84,y+11,84,32},L"下一种",Desk::testOption,1);
        }
        text(g,TeamTactics::rules[t.topic],a,y+49,w-42,14,soft);
        rule(g,a,y+81,w-38);
        int step=std::clamp((h-98)/4,30,44);
        auto line=[&](int i,const std::wstring& label,const std::wstring& body,DWORD ink=white){
            int yy=y+96+i*step;
            text(g,label,a,yy,111,13,soft,true);
            text(g,body,a+118,yy-1,w-161,15,ink,true);
        };
        if(covered){
            line(0,L"可用招式",evidence(b,t,t.topic),mint);
            if(t.topic==TeamTactics::recovery && t.healer>=0)line(1,L"假设倒下",identity(b,t.main[t.healer].id),skyBlue);
            else line(1,L"已覆盖",TeamTactics::describe(t.before),skyBlue);
            line(2,L"建议",L"目前可以保留主力，继续培养目标队。");
        }else if(o){
            std::wstring change;
            for(int j=0;j<int(t.main.size());++j)if(o->removed&TeamTactics::bit(j)){
                if(!change.empty())change+=L"、";
                change+=identity(b,t.main[j].id);
            }
            if(!change.empty())change+=L"  →  ";
            change+=identity(b,o->id);
            line(0,o->source==1?L"不用换人":o->source==2?L"替补上场":L"牧场调入",change);
            auto how=o->due?o->tree+L"  +"+n(o->due)+L" SP  →  "+o->move:o->move+L"  ·  已学会";
            if(o->unknown)how+=L"  ·  余点待核对";
            else if(o->earn)how+=L"  ·  再攒 "+n(o->earn)+L" SP";
            line(1,o->due?L"加点":L"可用招式",how,o->later()?gold:mint);
            line(2,L"新增",TeamTactics::describe(o->after&~t.before),mint);
            int lost=t.before&~o->after;
            line(3,L"代价",lost?L"失去 "+TeamTactics::describe(lost):o->cells<t.cells?L"主力空出 "+n(4-o->cells)+L" 格":L"保留已确认的其他职责",lost?gold:skyBlue);
            if(h>=310)line(4,L"试排后",TeamTactics::describe(o->after),skyBlue);
        }else if(!t.main.empty()){
            line(0,L"现有主力",TeamTactics::describe(t.before),skyBlue);
            line(1,L"当前限制",t.topic==TeamTactics::recovery && t.healer<0?L"先补一名会治疗的主力。":L"现有技能里没有找到加点或调一只队员就能补上的方案。");
            line(2,L"下一步",t.locks.empty()?L"查看目标队，合成缺少的技能树。":L"可解除部分上场锁定再比较。",gold);
        }
        rule(g,x,height-65,w);
        text(g,note.empty()?L"仅供试排。沿用目标队配招，只替换对应底板。":note,x,height-43,w-376,13,note.empty()?soft:gold,true);
        if(o && o->earn && !o->unknown)d.button(g,{x+w-376,height-51,100,36},L"加入代练",Desk::testTrain);
        if(!t.main.empty())d.button(g,{x+w-266,height-51,126,36},L"用现队底板",Desk::testUse,0,!o || o->source==1);
        if(o && o->source!=1)d.button(g,{x+w-132,height-51,132,36},L"用试排底板",Desk::testUse,1,true);
        else d.button(g,{x+w-132,height-51,132,36},L"回目标队",Desk::teamMode,1);
    }
};
}
