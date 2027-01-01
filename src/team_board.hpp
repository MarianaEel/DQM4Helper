#pragma once
#include "team_workshop.hpp"

namespace hud {
struct TeamBoard : TeamWorkshop {
    static void meter(Graphics& g,int x,int y,int w,int used,int total,DWORD color){
        int gap=total>4?3:5;
        SolidBrush empty{Color(0xff32435b)},done{Color(color)};
        for(int j=0;j<total;++j){
            int left=j*(w+gap)/total;
            g.FillRectangle(j<used?&done:&empty,x+left,y,(j+1)*(w+gap)/total-left-gap,5);
        }
    }
    template<class UI,class Desk>
    void pickerPanel(UI& u,Desk& d,Graphics& g,int width,int height,int row){
        d.links.clear();
        SolidBrush shade{Color(0xd0080d18)};g.FillRectangle(&shade,0,0,width,height);
        int w=std::min(width-64,970),h=std::min(height-40,724),x=(width-w)/2,y=(height-h)/2;
        pill(g,{x,y,w,h},0xff141e2e,edgeBlue);
        auto& s=draft.slots[row];
        auto title=edit==0?L"替换底板":edit<4?L"选择技能树":L"设置加点目标";
        auto heading=edit>=4?s.trees[edit-4]:u.book.name(s.species);
        text(g,std::wstring(title)+L"    /    "+heading,x+24,y+18,w-(edit<4?645:186),19,white,true);
        if(edit<4){
            const wchar_t* bodies[]={L"配合核心",L"攻击上限",L"智力上限",L"速度上限",L"牧场同型"};
            const wchar_t* skills[]={L"全部",L"群攻",L"单攻",L"恢复",L"牧场已有"};
            for(int j=0;j<5;++j)d.button(g,{x+w-612+j*92,y+14,84,33},edit?skills[j]:bodies[j],Desk::buildFilter,j,ranking==j);
        }
        d.button(g,{x+w-140,y+13,116,34},L"取消  Esc",Desk::buildEdit,-1);
        pill(g,{x+24,y+65,w-48,42},panelBlue,gold);
        if(d.finder){
            const auto cue=edit==0?L"搜怪物、编号或特性":edit<=3?L"搜技能树或招式，例如 攻击力提升4":L"搜招式或能力";
            if(!IsWindowVisible(d.finder))SendMessageW(d.finder,0x1501,TRUE,reinterpret_cast<LPARAM>(cue));
            SetWindowPos(d.finder,nullptr,int((x+39)*d.dpi),int((y+75)*d.dpi),int((w-78)*d.dpi),int(24*d.dpi),
                         SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
        }else text(g,query.empty()?L"输入名字搜索":query,x+39,y+75,w-78,14,soft);
        int count=int(choices.size()),visibleRows=std::max(1,(h-205)/62);
        capacity=visibleRows*2;
        int start=cursor/capacity*capacity,cw=(w-60)/2,preview=cursor;
        for(int i=start;i<std::min(start+capacity,count);++i){
            auto& c=choices[i];
            int xx=x+24+((i-start)%2)*(cw+12),yy=y+121+((i-start)/2)*62;
            Box b{xx,yy,cw,55};bool hot=d.inside(b,d.mx,d.my);
            if(hot)preview=i;
            pill(g,b,hot?0xff293e57:i==cursor?0xff213349:panelBlue,i==cursor?gold:hot?skyBlue:edgeBlue);
            int tx=xx+13;
            if(!edit){u.art.icon(g,c.id,xx+10,yy+7,40);tx+=50;}
            text(g,c.key,tx,yy+5,cw-(tx-xx)-105,15,i==cursor?gold:white,true);
            text(g,c.description,tx,yy+29,cw-(tx-xx)-12,12,soft);
            if(edit>=4)text(g,n(c.sp)+L" SP",xx+cw-84,yy+8,78,14,mint,true);
            else if(c.owned)text(g,L"牧场有",xx+cw-77,yy+8,72,13,mint,true);
            d.add(b,Desk::buildSelect,i,c.key);
        }
        if(!count)text(g,L"没有匹配结果，试试招式名或更短的关键词。",x+30,y+142,w-60,15,soft);
        int pages=std::max(1,(count+capacity-1)/capacity);
        auto tip=edit==0?L"换底板保留三树。「配合核心」优先相关特性，再看能力上限。":
            edit<=3?L"选好后可单独调整目标 SP。三棵技能树不可重复。":L"只改这棵树的目标点数，按个体核对。";
        text(g,tip,x+25,y+h-65,w-370,13,soft);
        if(start)d.button(g,{x+w-315,y+h-72,94,36},L"上一页",Desk::buildPage,-1);
        text(g,n(cursor/capacity+1)+L" / "+n(pages),x+w-199,y+h-63,76,14,white,true);
        if(start+capacity<count)d.button(g,{x+w-118,y+h-72,94,36},L"下一页",Desk::buildPage,1);
        if(count){
            const auto& pick=choices[preview];
            auto detail=edit==0?pick.key+L"   ·   "+compare(u.art,s.species,pick.id):edit<=3?source(u.book,u.art,row,edit-1,pick.key):
                u.art.abilities.contains(pick.key)?u.art.abilities.at(pick.key).description:pick.key;
            if(!edit && u.art.profiles.contains(pick.id)){
                const auto& traits=u.art.profiles.at(pick.id).traits;
                int i=s.size==2?3:0;
                detail+=(i?L"   ·   L 追加  ":L"   ·   ")+traits[i]+L" / "+traits[i+1]+L" / "+traits[i+2];
            }
            text(g,detail,x+25,y+h-37,w-50,13,skyBlue);
        }
    }
    template<class UI,class Desk>
    void supplyPanel(UI& u,Desk& d,Graphics& g,int width,int height){
        using Task=TeamMaterials::Task;
        d.links.clear();
        SolidBrush shade{Color(0xdc070d16)};g.FillRectangle(&shade,0,0,width,height);
        int w=std::min(width-46,1120),h=std::min(height-34,708),x=(width-w)/2,y=(height-h)/2;
        int a=x+23,r=x+w-23,room=w-46,infoW=room/5;
        pill(g,{x,y,w,h},0xff141e2e,edgeBlue);
        text(g,L"全队备料",a,y+18,146,20,white,true);
        text(g,L"已上身  "+n(progress.skills)+L" / 12       可直传  "+n(supplies.direct)+L"       有前置  "+n(supplies.precursors),
             a+154,y+22,room-310,15,skyBlue,true);
        d.button(g,{r-116,y+16,116,34},L"回队伍  Esc",Desk::buildSupply,-1);
        text(g,L"一只亲本能给同一个后代传多棵树。相同编号只用一次，点技能看来源，点底板看合成。",a,y+58,room,13,soft);
        int pitch=(h-208)/4,cw=(room-infoW)/3;
        const wchar_t* colTitle[]={L"核心技能",L"技能二",L"技能三"};
        text(g,L"底板",a,y+93,infoW,14,soft,true);
        for(int k=0;k<3;++k)text(g,colTitle[k],a+infoW+k*cw+10,y+93,cw-20,14,soft,true);
        for(int i=0;i<4;++i){
            const auto& s=draft.slots[i];const auto& m=progress.members[i];
            int yy=y+122+i*pitch;
            Box head{a,yy,infoW-10,pitch-9};bool hover=d.inside(head,d.mx,d.my);
            pill(g,head,hover?0xff293e57:0xff192637,hover?skyBlue:edgeBlue);
            int cy=yy+head.h/2;
            u.art.icon(g,s.species,a+8,cy-20,40);
            text(g,u.book.name(s.species),a+56,cy-23,infoW-71,14,white,true);
            text(g,sizeOf(s.size)+(m.uid?L"  "+uid(m.uid):std::wstring(L"  待合成")),a+56,cy+3,infoW-71,12,m.uid?mint:soft);
            d.add(head,Desk::supplyItem,i+12);
            for(int k=0;k<3;++k){
                int xx=a+infoW+k*cw,index=i*3+k;
                const auto& task=supplies.rows[i][k];
                bool done=task.state==Task::learned,on=supplies.first==index;
                DWORD tint=done?mint:task.state==Task::invest?skyBlue:task.supplied()?gold:soft;
                Box box{xx,yy,cw-8,pitch-9};
                bool hot=d.inside(box,d.mx,d.my);
                pill(g,box,hot?0xff293e57:done?0xff183335:on?0xff293347:0xff192637,on?gold:hot?skyBlue:edgeBlue);
                int off=pitch>=113?34:24;
                text(g,s.trees[k],xx+12,cy-off,cw-103,15,done?mint:white,true);
                text(g,n(s.threshold(k))+L" SP",xx+cw-79,cy-off+1,66,13,soft);
                text(g,task.label(u.book,s,m,k),xx+12,cy-off+25,cw-30,13,tint,true);
                if(pitch>=113){
                    auto hint=task.state==Task::precursor?TeamForge::describe(u.book,task.source):moveAt(u.art,s,k);
                    text(g,hint,xx+12,cy-off+49,cw-30,12,soft);
                }
                d.add(box,Desk::supplyItem,index);
            }
        }
        rule(g,a,y+h-79,room);
        auto message=std::wstring(L"全队培养达标");
        if(supplies.first>=0){
            int i=supplies.first/3,k=supplies.first%3;
            const auto& s=draft.slots[i];
            message=L"先做   "+u.book.name(s.species)+L"  /  "+s.trees[k]+L"    ·    "+
                supplies.rows[i][k].label(u.book,s,progress.members[i],k);
            d.button(g,{r-157,y+h-59,157,37},L"看这一步  ›",Desk::supplyItem,supplies.first,true);
        }
        text(g,message,a,y+h-51,room-174,15,gold,true);
    }
    template<class UI,class Desk>
    void growthPanel(UI& u,Desk& d,Graphics& g,int width,int height,int row){
        const auto& s=draft.slots[row];const auto& chain=StageGuide::archetypes()[arch].slots[row];
        d.links.clear();
        SolidBrush shade{Color(0xdc070d16)};g.FillRectangle(&shade,0,0,width,height);
        int w=std::min(width-54,1104),h=std::min(height-38,704),x=(width-w)/2,y=(height-h)/2;
        int a=x+24,r=x+w-24,room=w-48;
        pill(g,{x,y,w,h},0xff141e2e,edgeBlue);
        text(g,std::wstring(L"成长路线  /  ")+chain.roleLabel+L"     ·     位置 "+n(row+1),a,y+16,room-144,19,white,true);
        text(g,L"选一套阶段配招，看看哪些技能值得留。四个阶段可以跳选，底板之间不一定能直接合成。",a,y+48,room-144,13,soft);
        d.button(g,{r-118,y+19,118,35},L"回队伍  Esc",Desk::buildGrowth,-1);
        int gap=11,ch=std::min(244,h-363),cw=(room+gap)/4-gap;
        auto selected=TeamBuild::preset(arch,growth,row,u.art);
        for(int i=0;i<4;++i){
            auto target=TeamBuild::preset(arch,i,row,u.art);
            int xx=a+i*(cw+gap),yy=y+87;
            Box card{xx,yy,cw,ch};
            bool hot=d.inside(card,d.mx,d.my);
            pill(g,card,growth==i?0xff203248:hot?0xff293c54:0xff192637,growth==i?gold:hot?skyBlue:edgeBlue);
            text(g,stages[i],xx+13,yy+10,90,14,growth==i?gold:soft,true);
            if(target==s)text(g,L"当前",xx+cw-62,yy+10,55,13,mint,true);
            else if(i==3)text(g,L"终点",xx+cw-62,yy+10,55,13,skyBlue,true);
            u.art.icon(g,target.species,xx+12,yy+39,43);
            auto name=u.book.name(target.species);
            text(g,name,xx+62,yy+38,cw-69,name.size()>7?13:15,white,true);
            text(g,target.move+L" · "+n(target.sp)+L" SP",xx+62,yy+62,cw-67,12,skyBlue);
            rule(g,xx+12,yy+96,cw-24);
            for(int k=0;k<3;++k){
                const int pos=yy+106+k*((ch-113)/3);
                bool savedTree=std::find(s.trees.begin(),s.trees.end(),target.trees[k])!=s.trees.end();
                text(g,labels[k+1],xx+11,pos,55,12,soft);
                text(g,target.trees[k],xx+71,pos,cw-76,13,savedTree?mint:white,true);
            }
            d.add(card,Desk::buildGrowth,i);
        }
        int yy=y+ch+104;
        bool earlier=growth<s.tier;
        const auto& from=earlier?selected:s;
        const auto& to=earlier?s:selected;
        text(g,u.book.name(from.species)+L"   →   "+u.book.name(to.species)+L"     /     技能去留",a,yy,room-370,16,white,true);
        text(g,stats(u.art,selected.species),r-361,yy+2,361,13,skyBlue);
        int col=(room+12)/3-12;
        for(int k=0;k<3;++k){
            int xx=a+k*(col+12),ty=yy+36;
            pill(g,{xx,ty,col,70},0xff192637,edgeBlue);
            text(g,from.trees[k],xx+13,ty+9,col-26,14,white,true);
            auto advice=inheritance(u.art.skillCtx,from,to,k);
            text(g,advice,xx+13,ty+37,col-26,13,advice.starts_with(L"此方案")?soft:mint,true);
        }
        auto explanation=StageGuide::loadout(chain,growth,u.art).explanation;
        text(g,explanation,a,yy+120,room,13,skyBlue,true);
        if(yy+175<y+h-89)text(g,compare(u.art,from.species,to.species),a,yy+151,room,13,white);
        rule(g,a,y+h-89,room);
        text(g,L"只改这个位置的预览，保留体型和其他队员。",a,y+h-57,room-388,13,soft);
        d.button(g,{r-325,y+h-65,147,38},L"只换底板",Desk::buildApply,0);
        d.button(g,{r-165,y+h-65,165,38},L"套用底板和配招",Desk::buildApply,1,true);
    }
    template<class UI,class Desk>
    void pointsPanel(UI& u,Desk& d,Graphics& g,int width,int height,int row){
        const auto& s=draft.slots[row];const auto& m=progress.members[row];
        auto order=TeamProgress::pointsPlan(s,m,spend);
        int w=std::min(946,width-70),h=std::min(583,height-46),x=(width-w)/2,y=(height-h)/2;
        int a=x+24,r=x+w-24;
        d.links.clear();
        SolidBrush shade{Color(0xdc070d16)};g.FillRectangle(&shade,0,0,width,height);
        pill(g,{x,y,w,h},0xff141e2e,edgeBlue);
        u.art.icon(g,s.species,a,y+15,48);
        text(g,L"加点顺序  /  "+u.book.name(s.species)+L"   "+uid(m.uid),a+59,y+15,w-314,18,white,true);
        text(g,L"点选想优先练的技能，剩余点数按核心、技能二、技能三分配。",a+59,y+45,w-314,13,soft);
        d.button(g,{r-116,y+20,116,34},L"回队伍  Esc",Desk::buildPoints,-1);
        int used=0,due=0;
        for(auto& p:order){used+=p.now;due+=p.due;}
        auto summary=m.spare<0?std::wstring(L"余点待核对"):L"余点 "+n(m.spare)+L" SP     /     本次分配 "+n(used)+L" SP     /     留下 "+n(m.spare-used)+L" SP";
        text(g,summary,a,y+89,w-288,16,mint,true);
        if(m.spare>=0 && due>used)text(g,L"已带技能还缺 "+n(due-used)+L" SP",r-216,y+89,216,15,gold,true);
        for(int k=0;k<3;++k){
            auto& p=order[k];int yy=y+131+k*100,goal=s.threshold(k);
            Box b{a,yy,w-48,89};bool on=k==spend,hot=d.inside(b,d.mx,d.my);
            pill(g,b,on?0xff1e334a:hot?0xff28384d:0xff192637,on?gold:hot?skyBlue:edgeBlue);
            text(g,on?L"优先":labels[k+1],a+16,yy+17,72,14,on?gold:soft,true);
            text(g,s.trees[k],a+95,yy+15,222,17,white,true);
            text(g,moveAt(u.art,s,k)+L" · "+n(goal)+L" SP",a+95,yy+46,226,14,skyBlue);
            if(p.confirmed){
                int after=m.paid[k]+p.now;
                auto desc=n(m.paid[k])+L"   →   "+n(after)+L"  /  "+n(goal)+L" SP";
                text(g,desc,a+330,yy+15,w-630,15,white,true);
                meter(g,a+330,yy+55,w-652,std::min(after,goal)*12/std::max(1,goal),12,after>=goal?mint:skyBlue);
                text(g,!p.due?std::wstring(L"已达标"):m.spare<0?L"还需投入 "+n(p.due)+L" SP":p.now?L"现在投 "+n(p.now)+L" SP":L"暂无余点",
                     r-213,yy+16,204,16,!p.due?mint:gold,true);
                text(g,!p.due?std::wstring(L"无需追加"):m.spare<0?L"先核对余点":p.later?L"再攒 "+n(p.later)+L" SP":L"本次可达标",r-213,yy+47,204,13,soft);
                d.add(b,Desk::buildPoints,k);
            }else{
                text(g,m.has[k]?L"投入待确认":L"还要继承这棵树",a+330,yy+31,w-630,15,soft);
                d.button(g,{r-177,yy+26,152,36},L"查看技能合成",Desk::buildSource,k+1);
            }
        }
        rule(g,a,y+h-96,w-48);
        text(g,L"只计算已确认的技能。请在游戏里手动加点，牧场同步后会核对进度。",a,y+h-72,w-248,14,soft);
        if(m.learned<3)text(g,L"配种前记得选留已有目标技能，子代点数需要重新核对。",a,y+h-43,w-248,13,skyBlue);
        d.button(g,{r-154,y+h-72,154,40},L"看下一项目标",Desk::buildStep,spend,true);
    }
    template<class UI,class Desk>
    void forgePanel(UI& u,Desk& d,Graphics& g,int width,int height,int row){
        auto& f=forge;
        const auto& p=f.page;
        if(!f.active() || p.key.empty())return;
        const auto& s=draft.slots[row];const auto& m=progress.members[row];
        const bool inputs=!p.inputs.empty(),onBody=m.uid && m.has[part-1] && f.path.size()==1;
        const auto& node=u.art.skillCtx.talents.at(p.key);
        auto describe=[&](const TeamForge::Part& entry){
            const int owner=entry.claimed?supplies.assignedTo(progress,entry.first):-1;
            const auto* unit=u.book.findUnit(entry.first);
            if(owner<0 || owner==row || !unit)return TeamForge::describe(u.book,entry);
            return u.book.name(unit->species)+L" "+uid(entry.first)+L"  ·  留给第 "+n(owner+1)+
                   L" 位 "+u.book.name(draft.slots[owner].species);
        };
        d.links.clear();
        SolidBrush shade{Color(0xdc070d16)};g.FillRectangle(&shade,0,0,width,height);
        int w=std::min(width-64,1000),h=std::min(height-38,724),x=(width-w)/2,y=(height-h)/2;
        int a=x+24,right=x+w-24,room=w-48;
        pill(g,{x,y,w,h},0xff141e2e,edgeBlue);
        u.art.icon(g,s.species,a,y+15,45);
        text(g,L"技能合成   /   "+u.book.name(s.species)+L"    ·    "+labels[part],a+57,y+13,room-340,17,white,true);
        std::wstring path;
        for(auto& key:f.path){if(!path.empty())path+=L"   ‹   ";path+=key;}
        text(g,path,a+57,y+39,room-340,13,skyBlue);
        if(f.path.size()>1)d.button(g,{right-246,y+20,118,34},L"‹  上一级",Desk::forgeBack);
        d.button(g,{right-116,y+20,116,34},shopping?L"回备料  Esc":L"回队伍  Esc",Desk::forgeBack,1);
        pill(g,{a,y+78,room,91},0xff1d3046,edgeBlue);
        text(g,p.key,a+16,y+87,222,18,gold,true);
        const bool direct=f.path.size()==1 && !onBody && p.current.usable();
        text(g,direct?L"已有携带者，传承时选留这棵树，无需重做前置":p.rule,a+235,y+89,room-246,15,white,true);
        const bool innate=u.art.innateSkill.contains(s.species) && u.art.innateSkill.at(s.species)==p.key;
        auto status=onBody?L"底板 "+uid(m.uid)+L" 已有此树，"+(m.paid[part-1]<0?std::wstring(L"点数待核对"):
            m.paid[part-1]>=s.threshold(part-1)?std::wstring(L"已达标"):L"再投入 "+n(s.threshold(part-1)-m.paid[part-1])+L" SP 即可达标"):
            innate?std::wstring(L"目标底板的固有技能，获得时选留"):describe(p.current);
        if(!onBody && !innate && p.current.usable())status+=f.path.size()==1?L" · 可考虑直传":L" · "+TeamForge::action(p.current);
        text(g,status,a+16,y+127,room-32,14,onBody || p.current.usable() || innate?mint:soft,true);
        text(g,direct?L"另做一份时":inputs?L"前置技能":node.kind==SkillNode::random?L"可能携带的怪物":L"技能来源",a,y+186,172,16,white,true);
        text(g,direct?p.rule:inputs?L"点选前置技能继续追溯。点数按每行单独核对，实际双亲以合成树为准。":
             node.kind==SkillNode::random?L"列表只表示可能携带。点选怪物看地点与配方，实际技能以捕获后为准。":
             L"点选怪物查看获取路线，返回后可继续规划传承。",a+173,y+188,room-174,13,soft);
        f.capacity=std::max(1,(h-311)/62);
        int start=f.cursor/f.capacity*f.capacity;
        for(int i=start;i<std::min(f.count(),start+f.capacity);++i){
            int rowY=y+220+(i-start)*62;
            const bool train=inputs && p.inputs[i].train();
            Box b{a,rowY,room-(train?128:0),55};
            bool hot=d.inside(b,d.mx,d.my);
            pill(g,b,hot?0xff2a3f59:0xff192637,i==f.cursor?gold:hot?skyBlue:edgeBlue);
            if(inputs){
                auto& entry=p.inputs[i];
                text(g,entry.key,a+14,rowY+6,194,15,white,true);
                bool must=node.kind==SkillNode::requiredPair && !i;
                auto desc=std::wstring(must?L"必选":node.optionalPair()?L"可选":L"需要")+L" · "+n(entry.need)+L" SP";
                text(g,desc,a+14,rowY+29,199,12,must?gold:soft);
                text(g,describe(entry),a+215,rowY+6,b.w-400,14,entry.usable()?skyBlue:soft,true);
                const auto split=TeamForge::splitHint(entry);
                if(!split.empty())text(g,split,a+215,rowY+29,b.w-400,13,mint,true);
                else if(entry.usable() && entry.known)meter(g,a+215,rowY+36,180,std::min(entry.need,entry.paid)*10/std::max(1,entry.need),10,entry.enough()?mint:skyBlue);
                else text(g,TeamForge::rule(u.art.skillCtx.talents.at(entry.key)),a+215,rowY+29,b.w-400,12,soft);
                text(g,TeamForge::action(entry),a+b.w-173,rowY+16,133,14,entry.enough()?mint:gold,true);
                d.add(b,Desk::forgePick,i,entry.key);
                if(train)d.button(g,{right-118,rowY+8,118,38},L"加入代练",Desk::forgeTrain,i);
            }else{
                auto id=p.owners[i];auto& e=u.book.entries.at(id);
                u.art.icon(g,id,a+12,rowY+6,42);
                text(g,u.book.name(id),a+68,rowY+5,222,15,white,true);
                text(g,wide(e.rank)+L" 级 · "+Book::family(e.family),a+68,rowY+28,226,12,soft);
                auto how=!e.locations.empty()?L"出没 · "+e.locations.front():!e.recipes.empty()?L"配方 · "+u.book.describe(e.recipes.front()):e.notice;
                text(g,how,a+294,rowY+17,room-455,14,skyBlue);
                text(g,L"查看获取路线",right-140,rowY+17,112,14,soft,true);
                d.add(b,Desk::forgePick,i,u.book.name(id));
            }
            text(g,L"›",a+b.w-28,rowY+12,23,19,skyBlue,true);
        }
        if(!f.count())text(g,p.rule,a,y+235,room,15,skyBlue,true);
        rule(g,a,y+h-85,room);
        if(start)d.button(g,{a,y+h-62,89,36},L"上一页",Desk::forgePage,-1);
        if(f.count()>f.capacity){
            text(g,n(start/f.capacity+1)+L" / "+n((f.count()+f.capacity-1)/f.capacity),a+106,y+h-54,75,14,white,true);
            if(start+f.capacity<f.count())d.button(g,{a+175,y+h-62,89,36},L"下一页",Desk::forgePage,1);
        }
        int off=f.count()>f.capacity?285:0;
        const bool bound=direct && supplies.rows[row][part-1].onParent;
        auto msg=!note.empty()?note:bound?L"从现成亲本继续，核对「"+u.book.name(s.species)+L"」的三棵目标树":
            inputs && p.preferred>=0 && !onBody && !p.current.usable()?
            L"先看「"+p.inputs[p.preferred].key+L"」 · "+TeamForge::action(p.inputs[p.preferred]):
            L"配种时在子代上选留「"+f.path.front()+L"」";
        text(g,msg,a+off,y+h-54,room-off-188,13,note.empty()?soft:gold,true);
        d.button(g,{right-175,y+h-63,175,38},bound?L"继续完整配招":L"看底板与技能合成树",Desk::buildRoute,bound?4:part,true);
    }
    // Editing is a separate view so the overview can stay focused on inheritance.
    template<class UI,class Desk>
    void sheet(UI& u,Desk& d,Graphics& g,Box b,int row){
        const auto& s=draft.slots[row];const auto& m=progress.members[row];
        int x=b.x,y=b.y,w=b.w,h=b.h;
        int pitch=std::min(70,(h-41)/4);
        text(g,L"培养目标",x,y+3,110,16,white,true);
        if(m.uid)text(g,uid(m.uid)+(m.spare>=0?L"  ·  余 "+n(m.spare)+L" SP":L"  ·  余点未知"),x+111,y+6,w-114,13,skyBlue);
        else text(g,L"点选底板或技能看来源",x+110,y+6,w-114,13,soft);
        for(int j=0;j<4;++j){
            int base=y+37+j*pitch;
            Box box{x,base,w,pitch-6};
            bool hot=d.inside(box,d.mx,d.my),on=j==part;
            pill(g,box,hot?0xff293c54:on?0xff203248:0xff172334,on?gold:hot?skyBlue:edgeBlue);
            const bool known=j?m.has[j-1]:bool(m.uid),done=j?m.paid[j-1]>=s.threshold(j-1):bool(m.uid);
            auto name=j?s.trees[j-1]:u.book.name(s.species);
            const auto& task=supplies.rows[row][std::max(0,j-1)];
            using Task=TeamMaterials::Task;
            auto status=!j?m.uid?L"已获得":m.duplicate?L"再做一只":L"未获得":
                        known?m.paid[j-1]<0?L"待核对":L"已携带":
                        task.native()?L"底板固有":task.state==Task::donor?L"有携带者":
                        task.state==Task::precursor?L"有前置":task.state==Task::contested?L"需另备":L"查来源";
            auto value=j && known && m.paid[j-1]>=0?n(m.paid[j-1])+L" / "+n(s.threshold(j-1)):
                !j?sizeOf(s.size)+L" · "+status:std::wstring(status);
            int mid=base+(box.h-21)/2;
            text(g,labels[j],x+12,mid,56,12,on?gold:soft,true);
            text(g,name,x+69,mid-(pitch>=59?11:0),w-177,14,white,true);
            if(pitch>=59){
                auto sub=j?moveAt(u.art,s,j-1)+L" · "+n(s.threshold(j-1))+L" SP":wide(u.book.entries.at(s.species).rank)+L" 级 · "+Book::family(u.book.entries.at(s.species).family);
                text(g,sub,x+69,mid+11,w-163,12,soft);
            }
            text(g,value,x+w-102,mid,97,13,done?mint:known?skyBlue:j && task.supplied()?gold:soft,true);
            d.add(box,Desk::buildPart,j);
        }
    }
    template<class UI,class Desk>
    void detail(UI& u,Desk& d,Graphics& g,Box b,int row){
        const auto& s=draft.slots[row];const auto& m=progress.members[row];
        const auto& e=u.book.entries.at(s.species);
        const int x=b.x,y=b.y,w=b.w,h=b.h;
        pill(g,b,0xff151f2e,edgeBlue);
        const int pad=15,a=x+pad,room=w-2*pad;
        int pitch=std::min(33,(h-110)/4);
        auto line=[&](int j,const std::wstring& val,DWORD tint=soft,bool bold=false){
            text(g,val,a,y+47+j*pitch,room,13,tint,bold);
        };
        if(!part){
            text(g,u.book.name(s.species)+L"  ·  "+sizeOf(s.size)+L" 型",a,y+12,w-152,17,white,true);
            d.button(g,{x+w-130,y+10,115,30},s.size==2?L"换为 S 型":L"换为 L 型",Desk::buildSize);
            line(0,stats(u.art,s.species),skyBlue);
            if(u.art.profiles.contains(s.species)){
                const auto& traits=u.art.profiles.at(s.species).traits;
                if(s.size==2)line(1,L"L 追加 · "+traits[3]+L" · "+traits[4]+L" · "+traits[5],white,true);
                else line(1,traits[0]+L" · "+traits[1]+L" · "+traits[2],white,true);
            }
            auto sourceHint=!e.recipes.empty()?L"配方 · "+u.book.describe(e.recipes.front()):!e.locations.empty()?L"出没 · "+e.locations.front():e.notice;
            line(2,m.uid?TrailWork::identify(u.book,*u.book.findUnit(m.uid)):sourceHint);
            line(3,TeamProgress::next(s,m),m.uid?mint:gold,true);
            auto fit=synergy(u.art,s,s.species);
            if(h>=277 && !fit.trait.empty())line(4,L"核心搭配 · "+s.move+L" × "+fit.trait,skyBlue);
            else if(h>=277 && s.tier<3){
                const auto& next=StageGuide::archetypes()[arch].slots[row];
                line(4,std::wstring(L"下一阶段参考 · ")+u.book.name(next.speciesAt(s.tier+1))+L" · "+next.primaryMove[s.tier+1],skyBlue);
            }
        }else{
            const int k=part-1,paid=m.paid[k],target=s.threshold(k);
            const auto& key=s.trees[k];const auto& move=moveAt(u.art,s,k);
            text(g,move+L"  ·  "+n(target)+L" SP",a,y+12,w-136,16,white,true);
            d.button(g,{x+w-110,y+10,96,30},L"改目标点",Desk::buildEdit,k+4);
            const auto& skill=u.art.skillCtx.talents.at(key);
            if(auto it=u.art.abilities.find(move);it!=u.art.abilities.end()){
                const auto& ab=it->second;
                line(0,ab.target+L" · "+ab.cost+L" · "+ab.description,skyBlue);
            }else line(0,key+L"  ·  "+move,skyBlue);
            const auto& task=supplies.rows[row][k];
            line(1,m.has[k]?L"底板已携带 · "+u.book.name(s.species)+L" "+uid(m.uid):source(u.book,u.art,row,k,key),white,true);
            if(paid>=0){
                line(2,L"已投 "+n(paid)+L" / "+n(target)+L" SP  ·  "+(m.spare>=0?L"余 "+n(m.spare)+L" SP":std::wstring(L"余点待确认")));
            }else if(!skill.inputs.empty()){
                auto prefix=skill.kind==SkillNode::requiredPair?L"首项必选，再选一项 · ":skill.kind==SkillNode::pair?L"任选两项 · ":L"前置 · ";
                line(2,std::wstring(prefix)+TrailWork::join(skill.inputs));
            }else line(2,skill.kind==SkillNode::random?L"捕获后核对技能，随机携带不保证出现":skill.requirement.empty()?L"配种时核对留存的三项技能":skill.requirement);
            std::wstring todo;
            if(paid>=target)todo=L"已达目标 · "+n(paid)+L" SP";
            else if(paid>=0)todo=L"再投 "+n(target-paid)+L" SP  ·  "+(m.spare<0?L"余点待确认":
                m.spare>=target-paid?std::wstring(L"现在可以加点"):L"还要攒 "+n(target-paid-m.spare)+L" SP");
            else if(m.has[k])todo=L"已携带，投入点数待核对";
            else if(task.state==TeamMaterials::Task::donor)todo=L"已找到携带者 · 配种时选留「"+key+L"」";
            else if(task.state==TeamMaterials::Task::precursor)todo=task.source.key+L" · "+TeamForge::action(task.source);
            else if(task.native())todo=L"制作底板时选留「"+key+L"」";
            else if(!skill.inputs.empty()){
                auto& first=skill.inputs.front();
                todo=skill.kind==SkillNode::pair?L"查看各项前置，优先用已有技能":L"查找「"+first+L"」的来源";
            }else todo=skill.kind==SkillNode::random?L"抓到后核对技能，再安排继承":L"先核对来源，再把技能传到底板";
            line(3,todo,paid>=target?mint:gold,true);
            if(h>=277){
                auto hint=MoveFit::groupHint(u.art,s.skills());
                if(!hint.empty())line(4,hint,gold);
                else if(paid>=0 && m.learned<3)line(4,L"下次配种时记得选留「"+key+L"」",skyBlue);
                else if(!skill.inputs.empty() && paid<0)line(4,L"双亲与传承步骤在合成树里核对",skyBlue);
            }
        }
        int yy=y+h-49;
        bool train=part && m.paid[part-1]>=0 && m.spare>=0 && m.paid[part-1]+m.spare<s.threshold(part-1);
        bool carried=part && m.paid[part-1]>=0;
        d.button(g,{a,yy,98,34},part?L"换技能树":L"换底板",Desk::buildEdit,part);
        if(train)d.button(g,{a+106,yy,98,34},L"加入代练",Desk::buildQueue);
        else if(!part && !m.uid)d.button(g,{a+106,yy,98,34},L"只做底板",Desk::buildRoute,0);
        else if(!part)d.button(g,{a+106,yy,98,34},L"配招进阶",Desk::buildGrowth,4);
        else if(carried)d.button(g,{a+106,yy,98,34},L"技能合成",Desk::buildSource);
        else if(part)d.button(g,{a+106,yy,98,34},L"看传承树",Desk::buildRoute,part);
        if(carried)d.button(g,{x+w-136,yy,121,34},L"看加点顺序",Desk::buildPoints,part-1,true);
        else if(part)d.button(g,{x+w-136,yy,121,34},L"看技能合成",Desk::buildSource,0,true);
        else d.button(g,{x+w-136,yy,121,34},m.uid?L"看底板合成":L"底板 ＋ 核心",Desk::buildRoute,m.uid?0:1,true);
    }
};
}
