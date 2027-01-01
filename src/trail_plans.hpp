#pragma once

namespace hud {
// A tracking goal, a saved route, and the open canvas are independent. A
// list edit must not navigate to the journal or rebuild the open draft.
struct TrailPlans {
    Species managing=0;
    std::wstring note;
    std::wstring subject;
    std::optional<Trail> removed;
    uint64_t revision=0;
    bool wasFixed=false;
    template<class UI> bool savedFor(const UI& u,Species id)const{
        return !u.storedTrail.nodes.empty() && u.storedTrail.nodes.front().id==id;
    }
    template<class UI> bool reversible(const UI& u)const{
        return u.lastWish && u.lastWish->fromTree;
    }
    template<class UI,class Desk>
    bool change(UI& u,Desk& d,int action,Species id,bool dropPin=false){
        const bool undo=action==UI::undoWish;
        if(u.directory.empty() || (undo?!reversible(u):!u.pins.counts.contains(id)))return false;
        if((action==UI::dec && u.pins.counts.at(id)<=1) || (action==UI::inc && u.pins.counts.at(id)>=999))return false;
        const bool clear=dropPin && savedFor(u,id);
        const bool restore=undo && removed && revision==d.pinRevision && u.storedTrail.nodes.empty();
        const bool pinEdit=clear || restore;
        if(pinEdit && !(clear?Trail{}:*removed).save(u.trailPath)){
            note=L"未能写入";subject=L"规划未更改";return false;
        }
        const auto saved=u.pins;const auto priority=u.book.priority;
        const auto last=u.lastWish;
        u.editWish(action,id,true);
        if(u.wishSaveError){
            // A failure writing the second file must not drop a monster while
            // its saved skills and pinned route still refer to the old list.
            if(saved.counts!=u.pins.counts)saved.save(u.directory/L"targets.txt");
            if(saved.monsterSkills!=u.pins.monsterSkills)saved.saveSkills(u.directory/L"skills.txt");
            u.pins=saved;u.lastWish=last;
            if(priority!=u.book.priority){u.book.priority=priority;u.preferences();}
            if(pinEdit && !u.storedTrail.save(u.trailPath))u.trailError=true;
            note=L"保存失败";subject=L"已恢复规划";return false;
        }
        if(clear){
            removed=std::move(u.storedTrail);wasFixed=u.trailFixed;
            u.storedTrail={};u.trailFixed=false;d.originalFixed=false;
            revision=++d.pinRevision;
        }else if(restore){
            u.storedTrail=std::move(*removed);++d.pinRevision;
            u.trailFixed=wasFixed && u.itinerary.samePlan(u.storedTrail);
            if(u.trailFixed)u.itinerary.anchor=u.storedTrail.anchor;
        }
        if(!clear)removed.reset();
        if(pinEdit)u.trailError=false;
        subject=undo?L"":u.book.name(id);
        note=undo?L"已撤销":action==UI::remove?L"已移除":action==UI::prioritize?
            (u.book.priority?L"已设优先":L"取消优先"):L"目标 × "+std::to_wstring(u.pins.counts.at(id));
        if(action==UI::remove || undo)managing=0;
        u.populate();return true;
    }
    template<class UI,class Desk>
    void feedback(UI& u,Desk& d,Graphics& g,int x,int y,int w){
        if(note.empty())return;
        const bool reset=reversible(u);
        pill(g,{x,y,w,38},0xff183237,0xff315a60);
        const int room=w-(reset?69:14);
        if(!subject.empty() && w<245){
            text(g,note,x+7,y+1,room,12,mint,true);
            text(g,subject,x+7,y+18,room,12,white);
        }else text(g,note+(subject.empty()?L"":L"  "+subject),x+8,y+9,room,13,mint,true);
        if(reset)d.button(g,{x+w-58,y+4,53,30},L"撤销",Desk::undoPlan);
        else d.add({x,y,w,38},Desk::dismissPlan);
    }
    template<class UI,class Desk>
    void paint(UI& u,Desk& d,Graphics& g,int width,int height){
        if(!managing || !u.pins.counts.contains(managing)){managing=0;return;}
        d.links.clear();
        const auto id=managing;const bool saved=savedFor(u,id);
        const int w=464,h=saved?386:337,x=(width-w)/2,y=(height-h)/2;
        SolidBrush shade{Color(0xa309101a)};g.FillRectangle(&shade,0,0,width,height);
        d.add({0,0,width,height},Desk::dismissPlan);
        pill(g,{x,y,w,h},0xff162334,0xff4d647a);
        d.add({x,y,w,h},Desk::managePlan,int(id));
        u.art.icon(g,id,x+20,y+18,49);
        text(g,u.book.name(id),x+82,y+16,282,20,white,true);
        const auto& builds=u.pins.monsterSkills;
        text(g,builds.contains(id)?TrailWork::join(builds.at(id)):L"仅追踪物种",x+82,y+47,302,13,soft);
        d.button(g,{x+w-55,y+16,36,32},L"×",Desk::dismissPlan);
        rule(g,x+20,y+82,w-40);
        text(g,L"目标数量",x+24,y+102,128,15,white,true);
        const auto count=u.pins.counts.at(id);
        d.button(g,{x+280,y+94,42,35},L"−",Desk::planLess);
        text(g,std::to_wstring(count),x+344,y+101,49,16,white,true);
        d.button(g,{x+398,y+94,42,35},L"＋",Desk::planMore);
        const bool first=u.book.priority==id;
        text(g,L"优先分配可用材料",x+24,y+150,210,14,soft);
        d.button(g,{x+280,y+141,160,35},first?L"已设为优先":L"设为优先",Desk::planPriority,0,first);
        rule(g,x+20,y+192,w-40);
        text(g,saved?L"这只怪还有固定路线，可单独保留。":L"移除后释放规划占用的材料，不会改动游戏。",x+24,y+208,w-50,14,soft);
        if(saved)d.button(g,{x+24,y+239,w-48,38},L"只取消追踪，保留固定路线",Desk::removePlan,int(id));
        d.button(g,{x+24,y+h-99,w-48,38},saved?L"移除规划并取消固定":L"移除规划",Desk::removeBoth,int(id));
        feedback(u,d,g,x+24,y+h-51,w-48);
    }
};
}
