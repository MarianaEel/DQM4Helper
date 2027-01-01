#pragma once
#include "team_match.hpp"

namespace hud {
// The side column always refers to positions in the draft, including
// duplicate species. Changing a position keeps the current page.
struct TeamHome : TeamMatch {
    int scheme=0,schemeTier=0;
    int previousRow=0;
    static constexpr DWORD ink=0xff152132,subtle=0xff98aac1,teal=0xff163438;
    static void fillBox(Graphics& g,Box r,DWORD shade){
        SolidBrush brush{Color(shade)};
        g.FillRectangle(&brush,r.x,r.y,r.w,r.h);
    }
    static void arrow(Graphics& g,int x,int y,DWORD shade){
        Pen pen{Color(shade),2.f};
        g.DrawLine(&pen,x-8,y,x+7,y);g.DrawLine(&pen,x+1,y-6,x+7,y);g.DrawLine(&pen,x+1,y+6,x+7,y);
    }
    template<class Desk>
    static void action(Desk& d,Graphics& g,Box r,const std::wstring& label,typename Desk::Command cmd,int arg=0,DWORD tint=skyBlue){
        bool hot=d.inside(r,d.mx,d.my);
        if(hot)pill(g,r,0xff24344b,edgeBlue);
        text(g,label,r.x+8,r.y+(r.h-20)/2,r.w-10,14,hot?white:tint,true);
        d.add(r,cmd,arg);
    }
    template<class UI,class Desk>
    void navigation(UI& u,Desk& d,Graphics& g,int x,int w,bool stage,bool canRecommend){
        // Keep all four entry points visible at 1024px, including F5 in
        // the standalone window. The task list belongs to the target row.
        const wchar_t* titles[]={L"出战分析",L"目标队伍",L"牧场推荐",L"刷级代练"};
        const int pitch=std::min(114,(w-244-(u.refreshWorkshop?142:0))/4);
        for(int i=0;i<4;++i){
            const int base=x+i*pitch;
            Box tab{base,9,pitch-2,50};
            bool hover=d.inside(tab,d.mx,d.my);
            const bool on=i==(stage?1:0);
            if(on)fillBox(g,{base+4,62,pitch-12,3},gold);
            text(g,titles[i],base+7,21,pitch-9,16,on?gold:hover?white:soft,true);
            if(i==0 && !canRecommend)d.add(tab,Desk::manageRanch);
            else if(i<2)d.add(tab,Desk::teamMode,i?1:2);
            else d.add(tab,i==2?Desk::ranchAdvice:Desk::buildTrainer);
        }
        const int end=x+w;
        int right=end;
        if(u.refreshWorkshop){
            d.button(g,{end-126,15,126,36},L"F5  刷新牧场",Desk::refreshTeam);
            right-=142;
        }
        action(d,g,{right-82,15,82,36},L"我的规划",Desk::pickGroup,decltype(d.picker)::tracked,soft);
        action(d,g,{right-158,15,72,36},L"牧场",Desk::pickGroup,decltype(d.picker)::ranch,soft);
        action(d,g,{right-244,15,82,36},L"查目标",Desk::pickGroup,decltype(d.picker)::all,soft);
    }
    int directCount(int row)const{
        int count=0;
        const auto* known=road.row==row?&road:visited.contains(row)?&visited.at(row):nullptr;
        for(int k=0;k<3;++k){
            if(progress.members[row].has[k])continue;
            const auto& task=supplies.rows[row][k];
            if(known?known->carried[k].exact(draft.slots[row].trees[k]):
                task.state==TeamMaterials::Task::donor && task.onParent)++count;
        }
        return count;
    }
    std::wstring status(int row)const{
        const auto& m=progress.members[row];int count=directCount(row);
        if(m.trained==3)return L"培养达标";
        if(m.learned==3)return L"配招已齐";
        if(m.uid && m.learned)return L"已带 "+n(m.learned)+L" 项"+(count?L" · 可传 "+n(count):L"");
        if(count)return n(count)+L" 项可直传";
        if(m.uid || m.duplicate || m.otherSize)return TeamProgress::milestone(m);
        int sources=0;
        for(auto& task:supplies.rows[row])sources+=task.supplied();
        return sources?n(sources)+L" 项有材料":L"先做底板";
    }
    template<class UI,class Desk>
    void lineup(UI& u,Desk& d,Graphics& g,int w,int height,int row){
        bool saved=u.journey.saved && *u.journey.saved==draft;
        const int startY=114,pitch=std::clamp((height-306)/4,70,115);
        text(g,L"目标队伍",20,79,w-97,16,white,true);
        text(g,saved?L"已保存":L"预览",w-74,82,64,13,saved?mint:subtle,true);
        for(int i=0;i<4;++i){
            auto& slot=draft.slots[i];int y=startY+i*pitch;
            Box tile{12,y,w-24,pitch-7};
            bool on=i==row,hot=d.inside(tile,d.mx,d.my),big=pitch>=93;
            pill(g,tile,hot?0xff27394f:on?0xff24364a:0xff192536,on?gold:hot?skyBlue:0xff23344b);
            int avatar=big?51:39,tx=avatar+29;
            u.art.icon(g,slot.species,21,y+(tile.h-avatar)/2,avatar);
            int ty=y+(tile.h-(big?68:45))/2;
            if(big){
                auto role=std::wstring(StageGuide::archetypes()[arch].slots[i].roleLabel);
                text(g,(draft.starts(i)?L"":L"替补 · ")+role,tx,ty,w-tx-18,12,subtle);
                ty+=20;
            }
            auto name=u.book.name(slot.species);
            text(g,name,tx,ty,w-tx-16,name.size()>7?13:16,on?gold:white,true);
            text(g,status(i),tx,ty+24,w-tx-15,13,directCount(i) || progress.members[i].learned?mint:soft,true);
            d.add(tile,Desk::buildRow,i);
        }
        int y=startY+pitch*4+4;
        int held=progress.skills,passed=0;
        for(int i=0;i<4;++i)passed+=directCount(i);
        std::wstring summary;
        if(held)summary=L"已带 "+n(held)+L" 项";
        if(passed)summary+=(held?L"  ·  ":std::wstring{})+n(passed)+L" 项可直传";
        if(summary.empty())summary=progress.bodies?n(progress.bodies)+L" 个底板已到手":L"从一个位置开始培养";
        text(g,summary,18,y,w-31,13,held || passed?mint:subtle,true);
        d.button(g,{15,y+28,w-30,34},L"全队备料  ›",Desk::buildSupply);
        if(u.journey.saved && !saved)
            d.button(g,{15,height-104,w-30,32},L"回到目标队",Desk::buildRestore);
        else if(u.journey.canUndo)
            d.button(g,{15,height-104,w-30,32},L"撤销上次保存",Desk::buildCommit,2);
        else if(u.journey.saved)
            d.button(g,{15,height-104,w-30,32},L"取消目标队",Desk::buildCommit,1);
        rule(g,18,height-59,w-36);
        text(g,u.book.activeLabel(),18,height-42,w-32,13,skyBlue,true);
    }
    struct TreeLine {
        std::wstring source,detail,target,tag,requirement;
        DWORD color=soft;
    };
    // Keep the left column about one individual. Match exact trees,
    // then useful prerequisites, then display unused skills as such.
    std::array<const LearnedSkill*,3> currentSkills(const Individual* unit,const TeamBuild::Slot& slot,
                                                    const SkillContext& ctx)const{
        std::array<const LearnedSkill*,3> result{};
        if(!unit)return result;
        for(int pass=0;pass<3;++pass)for(int k=0;k<3;++k){
            if(result[k])continue;
            int best=pass==0?1:pass==1?100:101;
            for(auto& skill:unit->skills){
                if(std::find(result.begin(),result.end(),&skill)!=result.end())continue;
                int value=distance(ctx,skill.name,slot.trees[k]);
                if(road.carried[k].uid==unit->uid && road.carried[k].tree==skill.name)value=0;
                if(value<best){best=value;result[k]=&skill;}
            }
        }
        return result;
    }
    TreeLine describeTree(const Book& b,int row,int k,const LearnedSkill* present)const{
        using Task=TeamMaterials::Task;
        auto& slot=draft.slots[row];auto& member=progress.members[row];
        const auto& key=slot.trees[k];
        const auto& task=supplies.rows[row][k];
        const auto& pass=road.carried[k];
        TreeLine line;line.target=key;
        auto from=[&](uint32_t id,const std::wstring& tree){
            auto v=b.findUnit(id);
            if(!v || !id || !v->synced || !v->hasSkill(tree))return;
            line.source=tree;
            int sp=v->skillSp(tree);
            const auto points=sp>=0?n(sp)+L" SP":L"点数待核对";
            line.detail=id==road.current?L"已投入 "+points:b.name(v->species)+L" "+uid(id)+L"  ·  "+points;
        };
        if(member.has[k]){
            from(member.uid,key);line.color=mint;
            int gap=slot.threshold(k)-member.paid[k];
            line.tag=member.paid[k]<0?L"核对点数":gap>0?L"再投 "+n(gap):L"已达标";
            if(gap>0)line.color=skyBlue;
        }else if(pass.uid){
            from(pass.uid,pass.tree);
            line.tag=pass.tree==key?L"可直传":L"进化";
            line.color=pass.tree==key?mint:gold;
        }else if(task.state==Task::donor){
            from(task.source.first,key);
            line.tag=L"有来源";line.color=skyBlue;
        }else if(task.state==Task::precursor){
            from(task.source.first,task.source.key);
            if(task.source.other)line.detail=uid(task.source.first)+L" + "+uid(task.source.other)+L" · 合计 "+n(task.source.paid)+L" SP";
            line.tag=L"待合成";line.color=gold;
        }else if(task.native()){
            line.source=L"目标底板固有";line.detail=L"获得时选留";line.tag=L"固有";line.color=skyBlue;
        }else{
            line.source=task.state==Task::contested?L"需另备一份":L"待找来源";
            line.detail=task.state==Task::contested?L"同一编号只能用一次":L"点此查看获取方式";
            line.tag=L"待准备";
        }
        if(line.source.empty()){line.source=L"待确认";line.detail=L"刷新牧场后再看";line.tag=L"核对";line.color=gold;}
        if(!member.uid && !pass.uid && !road.states.empty()){
            const auto& unresolved=road.states.front().unresolved;
            if(auto it=unresolved.find(key);it!=unresolved.end() && !it->second){
                line.tag=task.supplied()?L"未接入":L"缺来源";line.color=gold;
            }
        }
        if(road.current){
            if(!member.has[k] && pass.uid && pass.uid!=road.current){
                if(auto v=b.findUnit(pass.uid))line.requirement=b.name(v->species)+L" "+uid(v->uid)+L" · "+pass.tree;
            }else if(!member.has[k] && !pass.uid && !road.states.empty()){
                if(auto it=road.states[0].inputs.find(key);it!=road.states[0].inputs.end()){
                    for(auto& [index,tree]:it->second)if(index>0 && index<int(road.route.nodes.size())){
                        line.requirement=L"经"+b.name(road.route.nodes[index].id)+L" · "+tree;break;
                    }
                }
                if(line.requirement.empty() && task.supplied() && task.source.first!=road.current)
                    line.requirement=L"另备 "+task.source.key+L" · "+uid(task.source.first);
            }
            line.source=present?present->name:L"未携带";
            line.detail=present?(present->sp<0?std::wstring(L"点数待核对"):L"已投 "+n(present->sp)+L" SP"):L"从其他来源准备";
            if(present && !member.has[k] && !member.uid && !road.comparison &&
               std::none_of(road.carried.begin(),road.carried.end(),[&](auto& tr){
                   return tr.uid==road.current && tr.tree==present->name;
               }))line.detail+=L"  ·  本次未选";
        }
        return line;
    }
    static std::wstring change(int delta){
        return (delta>0?L"+":L"")+n(delta);
    }
    static std::vector<std::wstring> traits(const Profiles& art,Species id,int size){
        std::vector<std::wstring> names;
        auto it=art.profiles.find(id);
        if(it==art.profiles.end())return names;
        for(int j=0;j<(size==2?6:3);++j){
            const auto& name=it->second.traits[j];
            if(!name.empty() && name!=L"—" && name!=L"-")names.push_back(name);
        }
        return names;
    }
    static std::vector<std::wstring> gained(const std::vector<std::wstring>& before,const std::vector<std::wstring>& after){
        std::vector<std::wstring> result;
        for(auto& label:after)if(std::find(before.begin(),before.end(),label)==before.end())result.push_back(label);
        return result;
    }
    template<class UI>
    std::wstring changeSummary(UI& u,int row)const{
        const auto& s=draft.slots[row];
        auto v=u.book.findUnit(road.current);
        auto& art=u.art;
        if(!v || v->species==s.species || !art.profiles.contains(v->species) || !art.profiles.contains(s.species)){
            auto effect=art.abilities.find(s.move);
            return L"核心招式   "+s.move+L"  ·  "+n(s.sp)+L" SP"+(effect==art.abilities.end()?L"":L"    "+effect->second.description);
        }
        int core=coreStat(art,s);
        auto& old=art.profiles.at(v->species);auto& goal=art.profiles.at(s.species);
        auto cap=[&](int j){return std::wstring(statLabel[j])+L" "+change(goal.cap[j]-old.cap[j]);};
        int other=core==4?2:4;
        auto result=L"上限   "+cap(core)+L"    "+cap(other)+L"    "+cap(3)+L"    "+cap(0);
        auto extra=gained(traits(art,v->species,v->size),traits(art,s.species,s.size));
        if(!extra.empty())result+=L"     新特性   "+extra.front();
        return result;
    }
    template<class UI,class Desk>
    void board(UI& u,Desk& d,Graphics& g,Box box,int row){
        const auto& s=draft.slots[row];auto& m=progress.members[row];
        const auto* v=u.book.findUnit(road.current);
        auto last=TeamBuild::preset(arch,3,row,u.art);
        bool goal=s.tier==3 || (last.species==s.species && last.trees==s.trees);
        int x=box.x,y=box.y,w=box.w,h=box.h,c=w/3;
        bool big=h>=367 && w>=885;
        int header=std::clamp(h*36/100,96,172);
        int edge=std::clamp(std::min(header-50,c/4),38,88);
        pill(g,box,ink,edgeBlue);
        pill(g,{x+c,y,c,h},0xff193039,0xff387372);
        auto body=[&](int col,Species id,const std::wstring& title,const std::wstring& name,
                     const std::wstring& noteText,DWORD accent,typename Desk::Command cmd,int arg){
            int left=x+col*c,startY=y+(big?14:8);
            int iy=y+31+(header-31-edge)/2;
            Box r{left+3,y+3,c-6,header-6};
            if(d.inside(r,d.mx,d.my))pill(g,r,col==1?0xff20404a:0xff21334a,accent);
            text(g,title,left+17,startY,c-53,14,accent,true);
            text(g,L"›",left+c-30,startY-4,19,20,accent,true);
            if(id)u.art.icon(g,id,left+15,iy,edge);
            int tx=left+(id?edge+24:17),ty=iy+(edge-(big?55:45))/2;
            int space=left+c-tx-9;
            text(g,name,tx,ty,space,name.size()>8 || (name.size()>6 && space<147)?15:big?21:17,white,true);
            text(g,noteText,tx,ty+(big?31:25),space,space<174?12:13,accent);
            d.add(r,cmd,arg);
        };
        std::wstring first=road.comparison?L"现役对照 · 非直接亲代":
            v?m.uid?L"已获得底板":v->party==1?L"当前主力":L"已备亲代":L"当前进度";
        auto before=v?u.book.name(v->species):m.otherSize?std::wstring(L"体型待核对"):m.duplicate?std::wstring(L"再做一只"):L"准备底板";
        auto who=v?uid(v->uid)+(v->level<0?L"":L"  ·  Lv."+n(v->level)):L"查看可用亲代";
        body(0,v?v->species:0,first,before,who,skyBlue,Desk::buildRoute,4);
        body(1,s.species,road.fixed?L"固定路线的目标":L"本阶段目标",u.book.name(s.species),
             sizeOf(s.size)+L"  ·  "+wide(u.book.entries.at(s.species).rank)+L" 级  ·  "+s.move,mint,Desk::buildRoute,4);
        if(goal)body(2,0,L"成型收益",s.move,n(s.sp)+L" SP  ·  查看特性和上限",gold,Desk::buildBenefits,1);
        else body(2,last.species,L"终盘参考",u.book.name(last.species),
                  sizeOf(s.size)+L"  ·  "+wide(u.book.entries.at(last.species).rank)+L" 级  ·  "+last.move,gold,Desk::buildGrowth,3);
        if(v && !road.comparison && v->species!=s.species)arrow(g,x+c,y+(header+29)/2,mint);
        auto actual=currentSkills(v,s,u.art.skillCtx);
        for(int k=0;k<3;++k){
            auto line=describeTree(u.book,row,k,actual[k]);
            int startY=y+header+(h-header)*k/3,bottom=y+header+(h-header)*(k+1)/3;
            int ty=startY+(bottom-startY-(big?51:43))/2,dy=big?27:22;
            Box lane{x+4,startY+1,w-8,bottom-startY-3};
            if(d.inside(lane,d.mx,d.my))pill(g,lane,0xff20374c,skyBlue);
            for(int j=0;j<3;++j)rule(g,x+c*j+14,startY,c-28);
            const int font=big?16:14,detailFont=big?14:12;
            text(g,line.source,x+17,ty,c-36,font,white,true);
            text(g,line.detail,x+17,ty+dy,c-33,detailFont,soft);
            int tx=x+c+16;
            text(g,line.target,tx,ty,c-103,font,white,true);
            text(g,line.tag,x+2*c-84,ty+1,82,13,line.color,true);
            text(g,line.requirement.empty()?moveAt(u.art,s,k)+L"  ·  "+n(s.threshold(k))+L" SP":line.requirement,
                 tx,ty+dy,c-24,detailFont,soft);
            tx=x+2*c+17;
            text(g,goal?moveAt(u.art,s,k):last.trees[k],tx,ty,c-48,font,white,true);
            auto detailText=goal?L"累计投入 "+n(s.threshold(k))+L" SP":last.trees[k]==s.trees[k]?
                std::wstring(L"保留这棵技能树"):moveAt(u.art,last,k)+L"  ·  "+n(last.threshold(k))+L" SP";
            text(g,detailText,tx,ty+dy,c-45,detailFont,soft);
            text(g,L"›",x+w-28,startY+(bottom-startY-26)/2,22,19,subtle,true);
            Box main{lane.x,lane.y,c*2-4,lane.h},reference{x+2*c,lane.y,w-c*2-4,lane.h};
            if(m.paid[k]>=0)d.add(main,Desk::buildPoints,k);
            else d.add(main,Desk::buildSource,k+1);
            if(goal)d.add(reference,Desk::buildBenefits,1);
            else d.add(reference,Desk::buildGrowth,3);
        }
    }
    static std::wstring stepLabel(const TeamPath::Step& item){
        if(item.kind==TrailWork::breed)return item.ready?L"可配种":L"看配方";
        if(item.source>=0)return L"查来源";
        if(item.kind==TrailWork::invest && !item.ready)return item.training?L"攒 SP":L"核对 SP";
        return TrailWork::labels[item.kind];
    }
    template<class UI,class Desk>
    void firstStep(UI& u,Desk& d,Graphics& g,Box r,int row){
        auto& s=draft.slots[row];
        bool blocked=u.reserveLoadError || u.book.waitingForSave;
        auto* job=road.steps.empty()?nullptr:&road.steps.front();
        auto title=blocked?std::wstring(L"等待当前档案的牧场快照"):road.done?u.book.name(s.species)+L" 已达培养目标":
                   job?job->title:std::wstring(L"查看目标配方");
        std::wstring why;
        if(road.done)why=L"本位置的三棵技能树和投入点数均已达标";
        else if(blocked)why=L"未确认个体时不会安排亲代";
        else if(job){
            why=job->kind==TrailWork::breed && !job->path.empty() && job->ready?
                L"用于 "+TrailWork::purpose(u.book,road.route,job->node,r.w<875?4:6):job->detail;
        }
        bool active=!blocked && job;
        bool hot=active && d.inside(r,d.mx,d.my);
        pill(g,r,hot?0xff2f3744:road.done?0xff163430:0xff282935,hot?gold:road.done?0xff306b59:0xff655439);
        int cy=r.y+r.h/2,tx=r.x+108;
        text(g,road.done?L"已达标":active?stepLabel(*job):L"下一步",r.x+18,cy-13,87,17,road.done?mint:gold,true);
        fillBox(g,{r.x+90,cy-21,1,42},0xff505063);
        text(g,title,tx,cy-25,r.w-251,r.w<875?15:17,white,true);
        text(g,why,tx,cy+3,r.w-244,13,soft);
        if(active){
            // Separate hit areas for the action and its description.
            d.add({r.x,r.y,r.w-137,r.h},Desk::buildDo,0,job->title);
            d.button(g,{r.x+r.w-130,cy-19,114,38},job->source>=0?L"看来源  ›":job->points>=0?L"看加点  ›":L"看这一步  ›",Desk::buildDo,0,true);
        }else if(road.done)d.button(g,{r.x+r.w-130,cy-19,114,38},L"看成长路线",Desk::buildGrowth,4);
        else d.button(g,{r.x+r.w-130,cy-19,114,38},L"核对牧场",Desk::manageRanch);
    }
    template<class UI,class Desk>
    void todo(UI& u,Desk& d,Graphics& g,int x,int w,int height,int row){
        const int count=int(road.steps.size());
        int y=140,bottom=height-125;
        const int pageCount=std::clamp((bottom-y)/76,3,8);
        stepCapacity=pageCount;
        stepOffset=std::clamp(stepOffset/pageCount,0,std::max(0,(count-1)/pageCount))*pageCount;
        int pitch=std::min(104,(bottom-y)/pageCount);
        if(count==0){
            firstStep(u,d,g,{x,y+24,w,106},row);
        }
        for(int i=stepOffset;i<std::min(count,stepOffset+pageCount);++i){
            auto& item=road.steps[i];Box tile{x,y+pitch*(i-stepOffset),w,pitch-9};
            auto& route=road.route;
            bool hot=d.inside(tile,d.mx,d.my);
            DWORD accent=item.ready?mint:item.kind==TrailWork::verify?soft:gold;
            int a=x+76,cy=tile.y+tile.h/2;
            pill(g,tile,hot?0xff24354a:!i?0xff183138:ink,hot?skyBlue:!i?0xff397670:edgeBlue);
            u.art.icon(g,route.nodes[item.node].id,x+14,cy-23,46);
            text(g,stepLabel(item),a,cy-12,72,15,accent,true);
            text(g,item.title,a+75,cy-(pitch>=94?34:24),w-212,16,white,true);
            auto why=item.detail;
            if(!item.path.empty() && item.kind==TrailWork::breed && item.ready)
                why=L"用于 "+item.path+(route.nodes[item.node].keep.empty()?L"":L"    ·    "+item.detail);
            text(g,why,a+75,cy+(pitch>=94?-8:3),w-212,13,soft);
            if(pitch>=94){
                auto detail=item.kind==TrailWork::breed && item.ready?
                    (item.node?L"备齐后，在游戏配种预览里确认产物和可留技能":L"核对目标体型及最终配招"):
                    item.path.empty()?std::wstring{}:L"用于 "+item.path;
                text(g,detail,a+75,cy+14,w-212,12,subtle);
            }
            text(g,L"›",x+w-34,cy-17,20,21,hot?white:accent,true);
            d.add(tile,Desk::buildDo,i,item.title);
        }
        int yy=height-111;
        if(count>pageCount){
            d.button(g,{x,yy,89,31},L"上一页",Desk::buildStepPage,-1);
            text(g,n(stepOffset/pageCount+1)+L" / "+n((count+pageCount-1)/pageCount),x+106,yy+6,68,13,soft,true);
            d.button(g,{x+164,yy,89,31},L"下一页",Desk::buildStepPage,1);
        }else text(g,count?L"点任意一项，查看配方或点数分配":L"选择其他位置继续培养",x,yy+6,w-350,14,soft);
        d.button(g,{x+w-332,yy,98,32},L"回成长页",Desk::teamMode,1);
        d.button(g,{x+w-226,yy,98,32},L"游戏进度",Desk::progress);
        d.button(g,{x+w-120,yy,120,32},L"完整合成树",Desk::buildRoute,4);
    }
    template<class UI,class Desk>
    void home(UI& u,Desk& d,Graphics& g,int x,int w,int height,int row){
        auto& s=draft.slots[row];auto& style=StageGuide::archetypes()[arch];
        bool saved=u.journey.saved && *u.journey.saved==draft;
        bool shortView=height<700;
        int y=shortView?79:86,right=x+w;
        const auto role=std::wstring(style.slots[row].roleLabel);
        auto heading=stepsView?u.book.name(s.species):editing?std::wstring(L"调整配招"):role;
        int titleW=std::clamp(int(heading.size())*22+22,110,265);
        text(g,heading,x,y,w-359,21,white,true);
        const std::wstring mode=road.done?L"培养达标":progress.members[row].learned==3?L"培养技能":
            road.continuing?L"保留本种培养":road.missingMate?L"待补技能":road.fixed?L"按固定树准备":L"试算当前路线";
        const auto detailText=stepsView?
            mode+(road.steps.empty()?L"":L"   ·   "+n(int(road.steps.size()))+L" 项"):
            std::wstring(custom?L"自选":style.shortName)+L"   /   "+stages[s.tier]+L"    ·    "+draft.formation();
        if(stepsView || w-titleW>365)text(g,detailText,x+titleW,y+6,w-titleW-(stepsView?156:336),14,subtle);
        if(stepsView){
            const int now=int(std::count_if(road.steps.begin(),road.steps.end(),[](auto& job){return job.ready;}));
            if(now)text(g,L"现在可做 "+n(now)+L" 项",right-123,y+6,123,14,mint,true);
            todo(u,d,g,x,w,height,row);
        }else{
            if(!drafts.empty())d.button(g,{right-322,y-2,86,35},L"撤销",Desk::buildUndo);
            d.button(g,{right-226,y-2,104,35},L"换方案",Desk::buildPreset,-2);
            d.button(g,{right-114,y-2,114,35},editing?L"回到成长页":L"调整配招",Desk::buildEditing,editing?0:1,editing);
            int startY=shortView?127:142;
            int actionY=height-(shortView?148:181),gainH=shortView?45:63;
            if(editing){
                int left=(w-16)*46/100,room=height-80-startY;
                int bodyH=std::min(373,room-58);
                sheet(u,d,g,{x,startY,left,bodyH},row);
                detail(u,d,g,{x+left+16,startY,w-left-16,bodyH},row);
                text(g,L"只调整当前队员，其他位置的目标保留。",x,startY+bodyH+19,w-257,14,soft);
                d.button(g,{right-240,startY+bodyH+13,112,34},L"看成长路线",Desk::buildGrowth,4);
                d.button(g,{right-120,startY+bodyH+13,120,34},L"完整配招树",Desk::buildRoute,4);
            }else{
                board(u,d,g,{x,startY,w,actionY-gainH-startY},row);
                Box benefit{x,actionY-gainH+3,w,gainH-6};
                int mid=benefit.y+benefit.h/2;
                if(d.inside(benefit,d.mx,d.my))pill(g,benefit,0xff192939,edgeBlue);
                text(g,changeSummary(u,row),x+10,mid-11,w-151,14,skyBlue,true);
                text(g,L"看收益  ›",right-104,mid-11,100,14,skyBlue,true);
                d.add(benefit,Desk::buildBenefits,1);
                firstStep(u,d,g,{x,actionY,w,shortView?73:98},row);
            }
        }
        const int foot=height-64;
        rule(g,x,foot,w);
        auto message=note.empty()?u.journey.bad?std::wstring(L"目标文件读取失败，原记录未改动"):
            u.reserveLoadError?std::wstring(L"保留记录异常，请检查档案"):!u.book.hasProfile()?std::wstring(L"预览中 · 选择档案后可保存"):
            saved?L"按当前档案跟进  ·  "+draft.formation():
            road.continuing?std::wstring(L"沿用现有底板  ·  配种时选回本种"):
            road.missingMate?std::wstring(L"底板已到手  ·  完整配招树可查看原配方"):
            road.fixed?std::wstring(L"已接入固定路线  ·  其他位置为方案预览"):std::wstring(L"方案预览  ·  暂未更改已保存的目标"):note;
        int end=right-144;
        if(!editing && !stepsView){
            end-=344;
            d.button(g,{end,foot+14,86,36},L"下一步",Desk::teamMode,3);
            d.button(g,{end+95,foot+14,110,36},L"成长路线",Desk::buildGrowth,4);
            d.button(g,{end+214,foot+14,120,36},L"完整配招树",Desk::buildRoute,4);
        }
        text(g,message,x+1,foot+22,end-x-7,13,note.empty()?soft:gold,true);
        if(saved)text(g,L"✓  已保存",right-104,foot+22,100,14,mint,true);
        else if(!u.journey.file.empty() && !u.journey.bad)
            d.button(g,{right-132,foot+14,132,36},u.journey.saved?L"替换目标队":L"设为目标队",Desk::buildCommit);
        else d.button(g,{right-132,foot+14,132,36},L"选择档案",Desk::manageRanch);
    }
    template<class Desk>
    static Box dialog(Desk& d,Graphics& g,int width,int height,int maxHeight){
        d.links.clear();
        fillBox(g,{0,0,width,height},0xd8070c15);
        int w=std::min(width-66,1010),h=std::min(height-34,maxHeight);
        Box frame{(width-w)/2,(height-h)/2,w,h};
        pill(g,frame,0xff141f2f,edgeBlue);
        return frame;
    }
    template<class UI,class Desk>
    void choosePreset(UI& u,Desk& d,Graphics& g,int width,int height){
        auto r=dialog(d,g,width,height,630);
        int x=r.x+24,y=r.y,w=r.w-48,end=x+w,foot=y+r.h-71;
        auto& all=StageGuide::archetypes();
        const auto& style=all[scheme];
        text(g,L"换一套目标队",x,y+19,311,20,white,true);
        text(g,L"点下方方案和阶段预览，应用后仍可撤销",x+225,y+24,w-359,14,soft);
        d.button(g,{end-107,y+15,107,35},L"取消  Esc",Desk::buildPreset,-1);
        int col=(w+12)/4;
        for(int i=0;i<4;++i){
            int a=x+i*col;
            Box tile{a,y+75,col-12,81};bool hot=d.inside(tile,d.mx,d.my);
            pill(g,tile,hot?0xff28384d:i==scheme?0xff22354a:ink,i==scheme?gold:hot?skyBlue:edgeBlue);
            text(g,all[i].shortName,a+16,y+88,col-45,17,i==scheme?gold:white,true);
            text(g,all[i].tag,a+16,y+120,col-45,13,soft);
            d.add(tile,Desk::buildPreset,i);
        }
        auto live=StageGuide::detectStage(u.trailSettings());
        for(int i=0;i<4;++i){
            auto label=std::wstring(stages[i])+(i==live?L"   ·   当前地图":L"");
            d.button(g,{x+i*col,y+177,col-12,37},label,Desk::buildPreset,4+i,schemeTier==i);
        }
        text(g,style.stageFocus[schemeTier],x,y+239,w,15,skyBlue,true);
        auto plan=TeamBuild::preset(scheme,schemeTier,u.art);
        auto held=TeamProgress::evaluate(plan,u.book);
        int pitch=std::min(55,(foot-y-280)/4);
        for(int i=0;i<4;++i){
            auto& slot=plan.slots[i];int yy=y+276+i*pitch;
            rule(g,x,yy,w);
            u.art.icon(g,slot.species,x+6,yy+7,pitch-14);
            text(g,u.book.name(slot.species),x+64,yy+14,171,16,white,true);
            text(g,style.slots[i].roleLabel,x+245,yy+15,120,14,soft);
            text(g,TrailWork::join(slot.skills()),x+365,yy+15,w-514,14,skyBlue,true);
            text(g,held.members[i].uid?L"已有同型底板":slot.size==2?L"L 型":L"S 型",end-127,yy+15,126,13,held.members[i].uid?mint:soft);
        }
        rule(g,x,foot,w);
        text(g,L"会替换四个位置的预览。想只改一只，可用「成长路线」。",x,foot+23,w-343,14,soft);
        d.button(g,{end-316,foot+16,131,37},L"流派详解",Desk::manageTeam);
        d.button(g,{end-171,foot+16,171,37},L"应用到预览",Desk::buildPreset,8,true);
    }
    template<class UI,class Desk>
    void compareBody(UI& u,Desk& d,Graphics& g,int width,int height,int row){
        auto r=dialog(d,g,width,height,620);
        int x=r.x+25,y=r.y,w=r.w-50,right=x+w,foot=y+r.h-62;
        auto& s=draft.slots[row];auto& art=u.art;
        auto* v=u.book.findUnit(road.current);
        bool canCompare=v && v->species!=s.species && art.profiles.contains(v->species) && art.profiles.contains(s.species);
        auto name=u.book.name(s.species);
        text(g,L"培养收益   /   "+std::wstring(StageGuide::archetypes()[arch].slots[row].roleLabel),x,y+17,w-145,20,white,true);
        d.button(g,{right-115,y+13,115,36},L"返回  Esc",Desk::buildBenefits);
        int a=x+5,follow=a+342;
        auto unit=[&](int pos,Species id,const std::wstring& text1,const std::wstring& text2){
            u.art.icon(g,id,pos,y+76,61);
            text(g,text1,pos+74,y+78,225,18,white,true);
            text(g,text2,pos+74,y+110,230,13,skyBlue);
        };
        if(canCompare){
            unit(a,v->species,u.book.name(v->species)+L" "+uid(v->uid),
                std::wstring(Individual::sizeLabel(v->size))+L" 型   ·   "+Individual::partyLabel(v->party));
            if(road.comparison)text(g,L"对照",follow-61,y+93,55,14,subtle,true);
            else arrow(g,follow-41,y+107,mint);
        }
        unit(canCompare?follow:a,s.species,name,sizeOf(s.size)+L" 型   ·   "+s.move+L" "+n(s.sp)+L" SP");
        auto move=art.abilities.find(s.move);
        if(move!=art.abilities.end())text(g,move->second.target+L"   ·   "+move->second.cost+L"   ·   "+move->second.description,
            x,y+152,w,14,skyBlue);
        int col=(w+8)/6;
        for(int j=0;j<6;++j){
            int left=x+col*j;
            pill(g,{left,y+189,col-8,92},0xff1a293c,edgeBlue);
            text(g,std::wstring(statLabel[j])+L"上限",left+13,y+197,col-29,13,soft);
            if(!art.profiles.contains(s.species))continue;
            int after=art.profiles.at(s.species).cap[j];
            int before=canCompare?art.profiles.at(v->species).cap[j]:after;
            text(g,(canCompare?n(before)+L" → ":L"")+n(after),left+12,y+222,col-18,15,white,true);
            if(canCompare)text(g,after==before?L"持平":change(after-before),left+12,y+248,col-20,14,
                after==before?soft:after>before?mint:blossom,true);
        }
        auto to=traits(art,s.species,s.size);
        auto from=canCompare?traits(art,v->species,v->size):std::vector<std::wstring>{};
        auto line=[&](int pos,const std::wstring& head,const std::wstring& desc,DWORD tint){
            text(g,head,x+1,pos,118,14,tint,true);
            text(g,desc.empty()?L"无":desc,x+116,pos,w-120,14,white,true);
        };
        line(y+306,canCompare?L"新增特性":L"目标特性",TrailWork::join(gained(from,to)),mint);
        if(canCompare)line(y+341,L"失去特性",TrailWork::join(gained(to,from)),blossom);
        else line(y+341,L"目标配招",TrailWork::join(s.skills()),skyBlue);
        std::vector<std::wstring> inherited;
        for(int k=0;k<3;++k)if(road.carried[k].exact(s.trees[k]))
            inherited.push_back(s.trees[k]+L" "+uid(road.carried[k].uid));
        line(y+376,L"亲代可直传",TrailWork::join(inherited),skyBlue);
        int dot=y+416;
        rule(g,x,dot,w);
        text(g,L"图鉴上限用于比较成长潜力。实际能力、特性解锁和继承点数请核对游戏预览。",x,dot+17,w,14,subtle);
        if(r.h>593)text(g,L"主力现有的技能树需要在配种时手动选留。",x,dot+46,w,14,subtle);
        d.button(g,{right-267,foot+6,121,37},L"调整配招",Desk::buildEditing,1);
        d.button(g,{right-132,foot+6,132,37},L"看完整配招树",Desk::buildRoute,4,true);
    }
};
}
