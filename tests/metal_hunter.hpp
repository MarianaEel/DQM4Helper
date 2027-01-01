#pragma once
#include "tree_pan.hpp"
// A saved tree can still show the ancestors of a material already in stock.
// Model a single branch of the Metal Hunter route with synthetic identifiers.
static void testMetalHunter(const CLSID* png=nullptr,bool measure=false){
    Controls u;u.offline=true;u.trailView=true;u.treeIsRoot=true;u.trailFixed=true;
    u.directory=std::filesystem::temp_directory_path()/(L"dqm4-branch-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    assert(std::filesystem::create_directory(u.directory));
    auto file=u.directory/L"trail-slot1.txt";
    u.trailPath=file;
    auto& b=u.book;auto& t=u.itinerary;auto& d=u.desk;
    using D=TrailDesk;
    assert(b.load("data"));b.activeSlot=1;
    u.art.load("data");
    auto& ctx=u.art.skillCtx;
    const std::wstring one=L"攻击力提升１",two=L"攻击力提升２",three=L"攻击力提升３";
    assert(ctx.talents.at(two).requiredSp==85 && ctx.talents.at(three).requiredSp==200);
    auto snap=std::make_shared<Snapshot>();u.frozen=snap;
    for(auto& [id,entry]:b.entries)snap->inventory[id]={Record::seen,0};
    auto stock=[&](Species id,uint32_t uid,int sp=-1){
        auto& unit=b.units.emplace_back();
        unit.species=id;unit.uid=uid;unit.level=9;unit.party=3;unit.synced=true;unit.unspentSp=10;
        if(sp>=0)unit.skills.push_back({one,sp});
        auto& item=snap->inventory[id];item.record=Record::recruited;item.owned=item.owned.value_or(0)+1;
    };
    stock(10126,21,28);stock(10247,79,30);stock(10259,81);
    stock(10008,88);stock(10137,71);stock(10004,40);stock(10019,19,12);
    auto node=[&](Species id,int parent,int end,std::wstring key=L""){
        auto& n=t.nodes.emplace_back();n.id=id;n.parent=parent;n.end=end;
        n.depth=parent<0?0:t.nodes[parent].depth+1;
        if(!key.empty())n.keep.push_back(key);
    };
    node(10132,-1,9,three);node(10289,0,2);
    node(10024,0,9,two);node(10109,2,8);node(10126,3,7);
    node(10137,4,6);node(10004,4,7);node(10259,3,8);node(10247,2,9,one);
    t.focus=6;u.storedTrail=t;
    u.pins.counts[10132]=1;u.pins.monsterSkills[10132]={three};
    const auto old=t;
    auto states=[&](){return t.check(b,*snap,u.pins,u.trailAccess(),&ctx);};
    auto offers=[&](){return t.jointSkills(b,ctx,states());};
    auto click=[&](D::Command cmd,int index=0,std::wstring key=L""){d.invoke(u,{{},cmd,index,key});};
    auto draw=[&](const wchar_t* file,int w=1366,int h=810){
        if(!png)return;
        Bitmap bmp(w,h);
        {Graphics g(&bmp);d.paint(u,g,w,h);}
        assert(bmp.Save(file,png)==Ok);
    };
    assert(states()[4].uid==21 && states()[6].covered && states()[8].uid==79);
    assert(t.flexibleSlot(b,6) && t.compatible(b,6,10008) && t.compatible(b,6,10030));
    assert(!t.compatible(b,6,10001) && !t.flexibleSlot(b,4));
    auto plan=offers();assert(plan.size()==1);
    assert(plan[0].node==2 && plan[0].existing==30 && plan[0].total()==44 && plan[0].goal==85);
    b.units[0].skills[0].sp=46;b.units[1].skills[0].sp=48;
    assert(offers().front().total()==71 && offers().front().spare==20);
    // No speculative SP from unknown, protected, extra slots or hidden copies.
    b.units[0].reserved=true;assert(offers().empty());b.units[0].reserved=false;
    b.units[0].party=1;assert(offers().empty());
    auto mainTeam=t.jointSkills(b,ctx,states(),true);
    assert(mainTeam.size()==1 && mainTeam[0].protectedSource && !t.carryTogether(mainTeam.front()));
    b.units[0].party=3;
    b.units[0].skills[0].sp=-1;assert(offers().empty());b.units[0].skills[0].sp=46;
    t.nodes[3].keep={L"A",L"B",L"C"};assert(offers().empty());t=old;
    auto choices=t.alternatives(b,*snap,u.pins,ctx,u.trailAccess(),states());
    assert(!choices.empty() && choices.front().uid==19 && choices.front().points==12);
    b.units.back().reserved=true;
    choices=t.alternatives(b,*snap,u.pins,ctx,u.trailAccess(),states());
    assert(choices.front().uid==88);
    b.units.back().reserved=false;
    if(png || measure)testTreePan(u,measure);
    // A skipped ancestor can be edited locally. Do not consume the already
    // owned intermediate or change the saved tree before explicit adoption.
    b.findUnit(40)->skills={{one,22}};
    click(D::editKeep,6);click(D::toggleKeep,6,one);click(D::reviewKeep,6);
    assert(d.pendingEdit && !d.pendingEdit->impact.empty() && d.pendingEdit->barrier.empty());
    assert(d.pendingEdit->route.nodes[4].remakeCount==1 && d.pendingEdit->states[6].uid==40);
    assert(d.pendingEdit->route.nodes[6].keep==std::vector<std::wstring>{one} && t.samePlan(old));
    click(D::discardPreview);click(D::back);b.findUnit(40)->skills.clear();
    draw(L"build/tree-joint-material.png");
    if(png)assert(std::any_of(d.links.begin(),d.links.end(),[](const auto& link){return link.cmd==D::swapList && link.index==6;}));
    click(D::swapList,6);assert(d.page.tab==6);
    draw(L"build/tree-joint-swap.png");
    click(D::swapParent,10008);
    assert(d.pendingEdit && d.pendingEdit->barrier.empty() && t.samePlan(old));
    auto& preview=*d.pendingEdit;
    assert(preview.route.nodes[6].id==10008 && preview.route.nodes[5].id==10137);
    assert(preview.route.nodes[4].remakeCount==1 && !preview.states[4].ready && !preview.states[6].covered);
    assert(preview.states[6].uid==88 && preview.states[8].uid==79);
    draw(L"build/tree-joint-swap-review.png");
    click(D::applyPreview);assert(!u.trailFixed && !states()[4].ready && !states()[6].covered);
    assert(t.save(file));Trail reloaded;assert(reloaded.load(file,b) && reloaded.samePlan(t));
    assert(std::filesystem::remove(file));
    stock(10126,22,33);assert(states()[4].uid==22 && states()[6].covered);
    b.units.back().reserved=true;assert(!states()[4].ready);
    b.units.pop_back();snap->inventory[10126].owned=1;
    click(D::undo);assert(t.samePlan(old) && u.trailFixed);
    t.focus=2;d.resetView=true;
    draw(L"build/tree-joint-points.png");
    click(D::shareSkill,2,two);
    assert(d.pendingEdit && d.pendingEdit->barrier.empty() && !d.pendingEdit->estimate.empty());
    draw(L"build/tree-joint-review.png",1024,600);
    b.units[0].reserved=true;click(D::applyPreview);
    assert(d.pendingEdit && !d.pendingEdit->barrier.empty() && t.samePlan(old));
    b.units[0].reserved=false;click(D::discardPreview);
    click(D::shareSkill,2,two);click(D::applyPreview);
    assert(!u.trailFixed && t.nodes[3].keep==std::vector<std::wstring>{one} && t.nodes[4].keep==t.nodes[3].keep);
    assert(u.storedTrail.samePlan(old) && offers()[0].total()==71 && !offers()[0].suggested());
    assert(states()[2].inputs.at(two).size()==2 && !states()[2].materials);
    auto both=t;
    click(D::undo);assert(t.samePlan(old) && u.trailFixed);
    t.joinAvailable(b,*snap,u.pins,ctx,u.trailAccess());
    assert(t.samePlan(both));
    t=old;t.focus=8;click(D::expandParents);
    assert(d.pendingEdit && d.pendingEdit->route.nodes[8].end>9 && !d.pendingEdit->states[8].ready);
    assert(d.pendingEdit->estimate.find(L"48 SP")!=std::wstring::npos);
    draw(L"build/tree-joint-skeleton.png");
    click(D::discardPreview);assert(t.samePlan(old));
    t=old;click(D::swapParent,10008);click(D::applyPreview);click(D::pin);
    assert(u.trailFixed && reloaded.load(file,b) && !reloaded.anchor && reloaded.nodes[6].id==10008);
    assert(std::filesystem::remove(file));
    t=old;t.anchor=8;assert(t.replaceBranch(4,t.branch(5)) && t.anchor==6 && t.nodes[t.anchor].id==10247);
    std::cout<<"Family replacement, pinned route, separate pairing, shared 44/85 and 71/85 SP OK\n";

    // Use the same route with an unbred material. A possible wild
    // talent is a tip, never a point contribution or a guaranteed catch.
    t=old;t.focus=5;t.nodes[5].note=L"可捕获";
    HuntAccess access;access.places[10137]=L"枯木平原 · 白天/夜晚";
    snap->inventory[10126].owned=0;snap->inventory[10137].owned=0;
    auto check=[&](){return t.check(b,*snap,u.pins,access,&ctx);};
    auto workHas=[&](TrailWork::Kind kind,const std::wstring& text){
        TrailWork w;w.refresh(b,u.art,t,check(),access);
        return std::any_of(w.tasks.begin(),w.tasks.end(),[&](auto& task){
            return task.node==5 && task.kind==kind && (task.title+task.detail).find(text)!=std::wstring::npos;
        });
    };
    auto row=check()[5];
    assert(row.catchable() && !row.tryWild && row.wildOptions==std::vector<std::wstring>{one});
    assert(workHas(TrailWork::hunt,L"留意随机技能") && offers().empty());
    t.nodes[3].keep={L"A",L"B",L"C"};assert(check()[5].wildOptions.empty());t.nodes[3].keep.clear();
    snap->inventory[10137].owned=1;assert(check()[5].ready && check()[5].actualBonus.empty() && offers().empty());
    stock(10137,72,0);row=check()[5];assert(row.uid==72 && row.actualBonus==one && row.wildOptions.empty());
    plan=offers();assert(plan.size()==1 && plan[0].suggested() && plan[0].total()==48);
    b.units.back().skills[0].sp=40;assert(offers().front().total()==58);
    b.units[1].reserved=true;plan=offers();
    assert(plan.size()==1 && plan[0].single && plan[0].total()==10 && plan[0].suggested());
    b.units[1].reserved=false;b.units.back().reserved=true;
    assert(check()[5].uid==71 && offers().empty());

    // Requiring a random skill changes the hunt and keeps verification open.
    auto& leaf=t.nodes[5];leaf.keep={one};assert(TrailWork::canTryWild(u.art,leaf));
    leaf.keep.push_back(two);assert(!TrailWork::canTryWild(u.art,leaf));leaf.keep.pop_back();
    row=check()[5];assert(row.tryWild && row.checkSkills && row.unverified && !row.ready && !check()[4].materials);
    assert(workHas(TrailWork::hunt,L"试抓带") && workHas(TrailWork::verify,one));
    access.estimated=true;assert(!check()[5].catchable() && !check()[5].tryWild);access.estimated=false;
    b.waitingForSave=true;assert(!check()[5].catchable() && offers().empty());b.waitingForSave=false;
    b.units.back().reserved=false;row=check()[5];
    assert(row.uid==72 && row.ready && !row.tryWild && !row.unverified && row.points.at(one).find(L"40")!=std::wstring::npos);
    t.nodes[2].keep={one};t.nodes[8].keep.clear();b.units[1].reserved=true;
    plan=offers();
    assert(plan.size()==1 && plan[0].direct && plan[0].suggested() && t.carryTogether(plan[0]));
    assert(!check()[2].unverified);
    // A random skill may break an equal capture-cost tie, but a cheaper
    // actual individual must not be displaced by a lottery.
    auto randomPlan=[&](bool held){
        Book catalogue;catalogue.activeSlot=1;
        for(Species id:{10126u,10004u,10011u,10137u})catalogue.entries[id]=b.entries.at(id);
        for(auto& [id,item]:catalogue.entries)if(id!=10126)item.recipes.clear();
        Snapshot empty;HuntAccess open;field::Pins goals;
        goals.counts[10126]=1;goals.monsterSkills[10126]={one};
        for(auto id:{10004u,10011u,10137u}){
            open.places[id]=L"平原 · 白天/夜晚";empty.inventory[id]={Record::seen,0};
        }
        if(held)empty.inventory[10011]={Record::recruited,1};
        Trail result;result.build(catalogue,empty,goals,ctx,open,10126,true);
        assert(result.nodes.size()==3);
        auto has=[&](Species id){return result.nodes[1].id==id || result.nodes[2].id==id;};
        assert(has(10004) && has(held?10011:10137));
    };
    randomPlan(false);randomPlan(true);
    assert(std::filesystem::remove(u.directory));
    std::cout<<"Optional vs required wild talent, live confirmation, 0 SP and two-generation inheritance OK\n";
}
