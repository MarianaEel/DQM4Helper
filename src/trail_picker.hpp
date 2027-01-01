#pragma once
#include "trail.hpp"
#include "trail_team.hpp"

namespace hud {
// Searching never assigns a goal or changes the build in the tree behind this view.
struct TrailPicker {
    enum Group { all, tracked, ranch, upgrades, team };
    bool active=false,dirty=true,returnable=false,fromJournal=false,onlyFree=false;
    int group=all,rank=0,row=0,perPage=6,columns=2;
    Species material=0;
    std::wstring query;
    struct StockFilter {std::wstring query;int rank,row;};
    std::optional<StockFilter> stockFilter;
    Species lastMaterial=0;
    std::optional<StockFilter> lastStock;
    TrailTeam teams;
    std::array<StockFilter,5> filters{};
    bool filtersReady=false;
    uint64_t searchNumber=0;
    std::vector<Species> results;
    std::map<Species,int> stock,available;
    int freeCount(Species id)const{
        return available.contains(id)?std::max(0,available.at(id)):0;
    }
    template<class UI>
    std::vector<std::wstring> stockNotes(const UI& u,Species id)const{
        std::vector<std::wstring> notes;
        if(!u.frozen || !u.frozen->lookup(id).owned)return {L"库存待核对，请同步牧场"};
        int main=0;
        if(u.book.hasProfile())for(const auto& unit:u.book.units)if(unit.species==id && !unit.reserved && unit.protectedParent())++main;
        if(main)notes.push_back(L"队伍保护 "+std::to_wstring(main)+L" 只");
        if(auto n=u.book.reserve(id))notes.push_back(L"已保留 "+std::to_wstring(n)+L" 只");
        if(u.pins.counts.contains(id))notes.push_back(L"追踪目标 · "+std::to_wstring(u.pins.counts.at(id))+L" 只");
        for(const auto& [goal,used]:u.book.parentAllocations)
            if(used.contains(id) && used.at(id)>0)notes.push_back(L"材料 → "+u.book.name(goal));
        for(const auto& [key,route]:u.book.skillRoutes){
            bool used=false;
            for(const auto& [leaf,source]:route.sources)for(const auto& pick:source.picks)
                if(!pick.parent && !pick.shared && pick.species==id && pick.count>0)used=true;
            if(used)notes.push_back(L"技能 → "+key);
        }
        if(notes.empty() && !freeCount(id))notes.push_back(L"请核对保留和目标占用");
        return notes;
    }
    std::vector<Trail> paths;
    std::map<Species,size_t> pathIndex;
    bool pathsReady=false,materialUnavailable=false;
    void invalidate(){
        dirty=true;pathsReady=false;
    }
    void restart(){dirty=true;row=0;}
    void remember(){
        if(!filtersReady)return;
        filters[group]={query,rank,row};
        if(group==upgrades){lastMaterial=material;lastStock=stockFilter;}
    }
    void start(Species seed=0,int view=all){
        remember();filtersReady=true;
        ++searchNumber;
        active=true;query.clear();rank=0;returnable=false;
        stockFilter.reset();
        if(seed!=material){material=seed;pathsReady=false;}
        group=seed?upgrades:view;
        restart();
        if(!seed && view!=all)restore();
    }
    void restore(){
        const auto& f=filters[group];
        query=f.query;rank=f.rank;row=f.row;dirty=true;
        if(group==upgrades){
            if(material!=lastMaterial)pathsReady=false;
            material=lastMaterial;stockFilter=lastStock;
        }
    }
    void switchTo(int g){
        if(g<all || g>team || group==g)return;
        remember();chooseGroup(g);restore();
    }
    void chooseGroup(int g){
        if(g<all || g>team)return;
        if(g!=upgrades)stockFilter.reset();
        if(material && g!=upgrades){material=0;pathsReady=false;}
        group=g;rank=0;restart();
    }
    Species picked()const{return row>=0 && row<int(results.size())?results[row]:0;}
    void move(int by){
        row=std::clamp(row+by,0,std::max(0,int(results.size())-1));
    }
    void turn(int direction){
        int last=std::max(0,int(results.size())-1)/perPage;
        row=std::clamp(row/perPage+direction,0,last)*perPage;
    }
    template<class UI>
    void refresh(UI& u){
        if(!dirty)return;
        dirty=false;results.clear();stock.clear();available.clear();
        if(group==team){
            teams.refresh(u);
            if(teams.stage && teams.suggestFirst){
                teams.suggestFirst=false;
                int pinned=teams.pinRow(u.storedTrail,teams.draft);
                row=pinned>=0 && teams.progress.members[pinned].trained<3?pinned:
                    teams.supplies.first<0?teams.progress.first:teams.supplies.first/3;
                teams.part=teams.focusPart(row);
            }
            for(auto& m:teams.members)results.push_back(m.id);
            move(0);return;
        }
        if(!u.book.waitingForSave){
            for(const auto& unit:u.book.units)if(unit.synced && unit.uid)++stock[unit.species];
            if(u.frozen)for(const auto& [id,item]:u.frozen->inventory)if(item.owned){
                if(*item.owned>0)stock[id]=*item.owned;
                else stock.erase(id);
            }
        }
        if(group==ranch && u.frozen)available=Trail::Supply(u.book,*u.frozen,u.pins,0).available;
        if(group==upgrades && !pathsReady){
            Snapshot empty{};
            const auto& snap=u.frozen?*u.frozen:empty;
            paths=Trail::upgrades(u.book,snap,u.pins,material);
            materialUnavailable=material && paths.empty() && Trail::Supply(u.book,snap,u.pins,0).available[material]<=0;
            pathIndex.clear();
            for(size_t i=0;i<paths.size();++i)pathIndex[paths[i].nodes.front().id]=i;
            pathsReady=true;
        }
        std::wstring term=query;
        if(auto p=term.find(L"危笑");p!=std::wstring::npos)term[p]=L'微';
        auto matches=[&](Species id){
            const auto& e=u.book.entries.at(id);
            if(rank && Book::rankScore(e.rank)!=rank)return false;
            if(group==tracked && u.pins.monsterSkills.contains(id)){
                for(const auto& skill:u.pins.monsterSkills.at(id))if(skill.find(term)!=std::wstring::npos)return true;
            }
            return term.empty() || u.fits(id,e,term);
        };
        if(group==upgrades){
            for(const auto& path:paths)if(matches(path.nodes.front().id))results.push_back(path.nodes.front().id);
        }else{
            for(const auto& [id,e]:u.book.entries){
                if(group==ranch && (!stock.contains(id) || !stock.at(id) || (onlyFree && !freeCount(id))))continue;
                if(group==tracked && !u.pins.counts.contains(id))continue;
                if(matches(id))results.push_back(id);
            }
            std::stable_sort(results.begin(),results.end(),[&](Species a,Species b){
                const auto& x=u.book.entries.at(a);const auto& y=u.book.entries.at(b);
                if(!term.empty()){
                    auto score=[&](Species id){auto s=u.book.name(id);return s==term?0:s.starts_with(term)?1:2;};
                    int l=score(a),r=score(b);if(l!=r)return l<r;
                }
                if(group==tracked && (a==u.book.priority)!=(b==u.book.priority))return a==u.book.priority;
                if(group==ranch && bool(freeCount(a))!=bool(freeCount(b)))return freeCount(a)>0;
                return x.number<y.number;
            });
        }
        move(0);
    }
    template<class UI,class Desk>
    void paint(UI& u,Desk& d,Graphics& g,int width,int height){
        refresh(u);
        const int rail=width>=1250?248:212;
        const int x=rail+28,w=width-x-28;
        const bool onRanch=group==ranch || group==upgrades;
        const int y0=onRanch?249:200;
        columns=w>=1035?3:2;
        const int rows=std::max(1,(height-y0-74)/85),cw=(w+14)/columns-14;
        perPage=rows*columns;
        const int start=row/perPage*perPage,stop=std::min(int(results.size()),start+perPage);
        auto card=[&](int i){return Box{x+(i-start)%columns*(cw+14),y0+(i-start)/columns*85,cw,74};};
        int preview=row;
        if(group==upgrades)for(int i=start;i<stop;++i)if(d.inside(card(i),d.mx,d.my))preview=i;
        const bool hasTree=!u.itinerary.nodes.empty();
        SolidBrush side{Color(0xff151f2e)};
        g.FillRectangle(&side,0,0,rail,height);
        d.button(g,{16,15,rail-32,36},stockFilter?L"‹   返回持有列表":
                 group==team && teams.editing?L"‹   回到成长页":
                 hasTree && !fromJournal?L"‹   返回当前树":group==team && u.treeIsRoot?L"关闭配队":u.treeReturnLabel(),Desk::cancelBrowse);
        if(group==team){
            teams.navigation(u,d,g,x,w,teams.stage,teams.canRecommend);
        }else{
            text(g,L"合成树",x,18,88,23,white,true);
            const int views[]={all,ranch,team,tracked};
            const wchar_t* tabs[]={L"查目标",L"牧场选材",L"配队推荐",L"我的规划"};
            for(int i=0;i<4;++i)d.button(g,{x+96+i*106,14,98,37},tabs[i],Desk::pickGroup,views[i],
                group==views[i] || (views[i]==ranch && onRanch));
            const bool closes=u.treeIsRoot && !stockFilter && (!hasTree || fromJournal);
            d.button(g,{x+520,14,100,37},L"出战保护",Desk::myParty);
            text(g,width<1120?(closes?L"Esc 关闭":L"Esc 返回"):closes?L"Ctrl + F 查怪     Esc 关闭":L"Ctrl + F 查怪     Esc 返回",
                      width<1120?width-98:width-211,24,width<1120?87:193,13,soft);
        }
        rule(g,0,66,width);
        if(group==team && (teams.stage || teams.testing)){
            d.leftMax=d.leftScroll=0;
            if(teams.edit<0 && d.finder && IsWindowVisible(d.finder))ShowWindow(d.finder,SW_HIDE);
            if(teams.testing)teams.questions(u,d,g,rail,height);
            else{teams.refreshPath(u,row);teams.lineup(u,d,g,rail,height,row);}
            teams.paint(u,d,g,x,w,height,row,perPage,columns);
            return;
        }
        auto shortcut=[&](int y,Species id,const std::wstring& note,auto cmd,int index,bool highlight){
            Box b{14,y,rail-28,58};
            bool hot=d.inside(b,d.mx,d.my);
            if(highlight || hot)pill(g,b,hot?0xff283e58:0xff203249,highlight?gold:edgeBlue);
            u.art.icon(g,id,23,y+10,38);
            text(g,u.book.name(id),69,y+7,rail-93,14,highlight?gold:white,true);
            text(g,note,69,y+31,rail-93,12,soft);
            d.add(b,cmd,index);
        };
        int sy=88;
        const bool hasSteps=group==upgrades && !results.empty();
        const bool hasMaterial=group==ranch && picked();
        if(hasMaterial){
            const auto id=picked();
            const auto count=freeCount(id);
            auto notes=stockNotes(u,id);
            text(g,u.book.name(id),21,sy,rail-34,16,white,true);sy+=28;
            text(g,L"持有 "+std::to_wstring(stock.at(id))+L" 只    可用 "+std::to_wstring(count)+L" 只",21,sy,rail-32,14,count?mint:gold,true);sy+=26;
            if(u.book.precious(id)){text(g,L"稀有材料 · 建议保留",21,sy,rail-31,14,gold);sy+=24;}
            for(int j=0;j<std::min(3,int(notes.size()));++j){
                text(g,notes.size()>3 && j==2?L"另有 "+std::to_wstring(notes.size()-2)+L" 项占用":notes[j],
                     21,sy,rail-31,13,soft);sy+=23;
            }
            if(u.frozen && u.frozen->lookup(id).owned.value_or(0)>0){
                d.button(g,{17,sy+6,rail-34,34},L"查看牧场个体  ›",Desk::manageRanch,int(id));sy+=52;
            }
            rule(g,20,sy+2,rail-40);sy+=18;
        }
        if(hasSteps){
            const auto& route=paths[pathIndex.at(results[preview])];
            auto steps=route.pairings();
            text(g,L"配种顺序",21,sy,rail-34,15,white,true);
            text(g,std::to_wstring(steps.size())+L" 次",rail-64,sy+2,49,13,mint,true);
            sy+=31;
            int n=0;
            for(auto [a,b,child]:steps){
                auto parents=u.book.name(a)+L" × "+u.book.name(b);
                auto result=std::to_wstring(++n)+L".  "+wide(u.book.entries.at(child).rank)+L"  "+u.book.name(child);
                text(g,result,21,sy,rail-31,14,n==int(steps.size())?gold:skyBlue,true);
                text(g,parents,21,sy+23,rail-31,parents.size()>13?12:13,a==material || b==material?white:soft);
                sy+=52;
            }
            sy+=52*(3-int(steps.size()));
            rule(g,20,sy,rail-40);sy+=16;
        }
        if(hasTree){
            text(g,fromJournal?L"上次查看":L"正在查看",21,sy,rail-36,13,soft,true);sy+=27;
            shortcut(sy,u.itinerary.nodes[0].id,d.revisions.empty()?L"回到刚才的位置":L"有未保存的调整",Desk::resumeCurrent,0,true);
            sy+=77;
        }
        if(!u.storedTrail.nodes.empty() && !u.trailFixed && sy+89<height-68){
            text(g,L"已固定",21,sy,rail-36,13,gold,true);sy+=27;
            shortcut(sy,u.storedTrail.nodes.front().id,L"打开固定路线",Desk::saved,0,false);sy+=74;
        }
        if(!d.recent.empty() && sy+90<=height-74){
            text(g,L"最近查看",21,sy,rail-36,13,soft,true);sy+=27;
        }else if(group==team && sy+150<height-68){
            text(g,L"先看路线，再决定",21,sy,rail-31,15,white,true);
            text(g,L"点队员预览推荐配招，",21,sy+30,rail-31,14,soft);
            text(g,L"原来追踪的技能会保留。",21,sy+53,rail-31,14,soft);
            text(g,L"点「整队推荐」管理阵容，",21,sy+94,rail-31,13,soft);
            text(g,L"点「牧场推荐」看单体培养。",21,sy+115,rail-31,13,soft);
        }else if(!hasSteps && !hasMaterial && sy+198<height-68){
            text(g,L"想合出某只怪？",21,sy,rail-31,15,white,true);
            text(g,L"搜名字或图鉴编号，",21,sy+29,rail-31,14,soft);
            text(g,L"点卡片看双亲和配招。",21,sy+51,rail-31,14,soft);
            rule(g,21,sy+93,rail-42);
            text(g,L"手里的怪能合什么？",21,sy+116,rail-31,15,white,true);
            text(g,L"在「牧场选材」指定材料，",21,sy+145,rail-31,14,soft);
            text(g,L"或用「升阶路线」看全部。",21,sy+167,rail-31,14,soft);
        }
        d.leftMax=std::max(0,int(d.recent.size())-std::max(1,(height-80-sy)/62));
        d.leftScroll=std::clamp(d.leftScroll,0,d.leftMax);
        for(int i=d.leftScroll;i<int(d.recent.size()) && sy+60<=height-74;++i){
            const auto& s=d.recent[i];
            shortcut(sy,s.tree.nodes.front().id,!s.revisions.empty()?L"调整未保存":s.proposal?L"推荐配招":
                std::to_wstring(s.tree.nodes.size())+L" 个节点",Desk::resumeRecent,i,false);
            sy+=62;
        }
        rule(g,20,height-65,rail-40);
        text(g,u.book.activeLabel(),22,height-48,rail-42,14,skyBlue,true);
        auto footer=[&](const wchar_t* label){
            rule(g,x,height-63,w);
            text(g,label,x,height-42,w-305,13,soft);
            if(int(results.size())<=perPage)return;
            int first=row/perPage*perPage;
            if(first)d.button(g,{x+w-285,height-51,90,35},L"上一页",Desk::pickPage,-1);
            text(g,std::to_wstring(first/perPage+1)+L"  /  "+std::to_wstring((int(results.size())+perPage-1)/perPage),
                 x+w-166,height-43,75,14,white,true);
            if(first+perPage<int(results.size()))d.button(g,{x+w-90,height-51,90,35},L"下一页",Desk::pickPage,1);
        };
        if(group==team){
            if(d.finder && IsWindowVisible(d.finder))ShowWindow(d.finder,SW_HIDE);
            teams.paint(u,d,g,x,w,height,row,perPage,columns);
            footer(L"选择队员预览推荐配招   ·   不会更改追踪");
            return;
        }
        const int searchW=w-126;
        const bool focus=d.finder && GetFocus()==d.finder;
        pill(g,{x,84,searchW,46},panelBlue,focus?gold:edgeBlue);
        Pen glass{Color(focus?gold:soft),1.7f};
        g.DrawEllipse(&glass,x+15,99,13,13);g.DrawLine(&glass,x+26,110,x+32,116);
        if(d.finder && !d.progressPanel && !d.partyPanel && !d.plans.managing){
            SetWindowPos(d.finder,nullptr,int((x+43)*d.dpi),int(96*d.dpi),int((searchW-62)*d.dpi),int(25*d.dpi),
                         SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
        }else text(g,query.empty()?L"搜怪物名、图鉴编号、技能或地点":query,x+44,96,searchW-56,15,query.empty()?soft:white);
        d.button(g,{x+w-112,85,112,44},L"重置筛选",Desk::clearFind);
        if(onRanch){
            d.button(g,{x,148,110,36},L"牧场持有",Desk::pickGroup,ranch,group==ranch);
            d.button(g,{x+119,148,110,36},L"升阶路线",Desk::pickGroup,upgrades,group==upgrades);
            if(material)d.button(g,{x+240,148,w-388,36},L"用 "+u.book.name(material)+L" 升阶    ×",Desk::clearSeed);
            else if(group==ranch){
                d.button(g,{x+238,148,112,36},onlyFree?L"✓ 仅看可用":L"仅看可用",Desk::freeOnly,0,onlyFree);
                text(g,w<795?L"点卡片查双亲，升阶查后代":L"点卡片查双亲，点「用它升阶」查后代",x+365,156,w-510,13,soft);
            }else text(g,L"用现有材料配种 1～3 次",x+248,156,w-394,13,soft);
            d.button(g,{x+w-134,148,134,36},L"管理牧场  ›",Desk::manageRanch);
        }
        const int chipY=y0-50;
        static constexpr const wchar_t* ranks[]={L"全等级",L"G",L"F",L"E",L"D",L"C",L"B",L"A",L"S",L"X"};
        d.button(g,{x,chipY,82,32},ranks[0],Desk::pickRank,0,!rank);
        for(int i=1;i<=9;++i)d.button(g,{x+90+51*(i-1),chipY,44,32},ranks[i],Desk::pickRank,i,rank==i);
        text(g,std::to_wstring(results.size())+L" 个结果",x+w-96,chipY+6,96,14,mint,true);
        for(int i=start;i<stop;++i){
            auto id=results[i];const auto& e=u.book.entries.at(id);
            const auto b=card(i);
            const int px=b.x,py=b.y;
            const bool hot=d.inside(b,d.mx,d.my);
            pill(g,b,hot?0xff273c55:preview==i?0xff21344a:0xff172334,preview==i?gold:hot?skyBlue:edgeBlue);
            u.art.icon(g,id,px+12,py+13,48);
            text(g,u.book.name(id),px+72,py+11,cw-168,16,preview==i?gold:white,true);
            int free=freeCount(id);
            auto badge=group==upgrades?std::to_wstring(paths[pathIndex.at(id)].nodes.size()/2)+L" 次配种":
                group==ranch?std::to_wstring(free)+L" / "+std::to_wstring(stock.at(id))+L" 可用":
                u.pins.counts.contains(id)?std::wstring(L"已追踪"):stock.contains(id) && stock.at(id)>0?
                    L"持有 "+std::to_wstring(stock.at(id)):L"No. "+e.number;
            text(g,badge,px+cw-95,py+14,90,13,group==ranch && !free?gold:
                group==upgrades || u.pins.counts.contains(id) || group==ranch?mint:soft);
            auto sub=wide(e.rank)+L" 级  ·  "+Book::family(e.family);
            if(group==tracked && u.pins.monsterSkills.contains(id)){
                sub=wide(e.rank)+L" 级";
                for(const auto& talent:u.pins.monsterSkills.at(id))sub+=L" · "+talent;
            }else if(u.art.innateSkill.contains(id))sub+=L"  ·  "+u.art.innateSkill.at(id);
            text(g,sub,px+72,py+41,cw-(group==ranch || group==tracked?165:105),13,soft);
            d.add(b,Desk::pickTarget,int(id));
            if(group==ranch)d.button(g,{px+cw-92,py+35,82,30},free?L"用它升阶":L"查看占用",
                                     free?Desk::fromMaterial:Desk::checkStock,int(id));
            else if(group==tracked)d.button(g,{px+cw-92,py+35,82,30},L"管理  ›",Desk::managePlan,int(id));
            else text(g,L"›",px+cw-24,py+33,17,21,hot?gold:skyBlue,true);
        }
        if(results.empty()){
            const int y=y0+38;
            std::wstring title=L"没有符合条件的怪物",hint=L"试试其他等级或更短的名字，例如「蜥蜴」。";
            const bool noStock=(group==ranch || group==upgrades) && stock.empty();
            const bool noGoals=group==tracked && u.pins.counts.empty();
            const bool noPath=group==upgrades && paths.empty();
            if(noStock){
                title=L"暂时没有牧场记录";hint=L"进入游戏同步牧场后再试。也可以先在全部怪物中查配方。";
            }else if(group==ranch && onlyFree){
                title=L"没有符合条件的可用材料";hint=L"取消「仅看可用」可查看队伍保护、保留或其他目标正在占用的怪物。";
            }else if(noGoals){
                title=L"暂无规划";hint=L"打开一棵合成树，再点「加入规划」把目标放到这里。";
            }else if(noPath){
                title=materialUnavailable?u.book.name(material)+L" 暂无可用个体":L"三次配种内没有找到符合条件的升阶路线";
                hint=materialUnavailable?L"请核对库存、队伍保护、保留设置和其他目标占用的材料。":
                    L"这里只计算指定双亲或指定亲代加系别的配方。可以换一只材料，或到图鉴查配种用途。";
            }
            text(g,title,x+8,y,w-16,20,white,true);text(g,hint,x+8,y+46,w-16,15,soft);
            if(noPath && material && !noStock){
                d.button(g,{x+8,y+94,156,40},L"看全部升阶",Desk::clearFind,2,true);
                d.button(g,{x+176,y+94,156,40},L"换一只材料",Desk::pickGroup,ranch);
            }else if(noStock || noGoals || noPath){
                d.button(g,{x+8,y+94,156,40},L"查看全部怪物",Desk::clearFind,1,true);
            }else if(group==ranch && onlyFree)d.button(g,{x+8,y+94,156,40},L"查看全部持有",Desk::freeOnly,0,true);
            else d.button(g,{x+8,y+94,156,40},L"清除搜索与等级",Desk::clearFind,0,true);
        }
        footer(group==upgrades?L"仅列确定双亲或指定亲代加系别的路线":group==ranch?L"可用 / 持有   ·   已扣除保护、保留和目标占用":
               group==tracked?L"按已追踪配招打开   ·   星标保留原固定方案":L"方向键选择   ·   Enter 打开   ·   滚轮翻页");
    }
};
}
