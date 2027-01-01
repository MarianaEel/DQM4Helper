#pragma once
// A saved armor recipe and the live roster can disagree. Ownership, skill
// eligibility, consent to use a party member and actual readiness are distinct.
static void testTrailStock(const CLSID* png=nullptr){
    using D=TrailDesk;
    Controls u;u.offline=true;u.treeIsRoot=u.trailView=true;
    auto& b=u.book;auto& d=u.desk;auto& t=u.itinerary;auto& ctx=u.art.skillCtx;
    assert(b.load("data"));b.activeSlot=1;u.art.load("data");
    auto snap=std::make_shared<Snapshot>();u.frozen=snap;
    auto& exploration=u.trailSettings();exploration.manual=true;exploration.breeding=true;
    auto access=u.trailAccess();assert(access.breeding);
    constexpr Species armor=10024,spear=10109,snake=10449,bones=10247,wing=10139;
    const std::wstring one=L"攻击力提升１",two=L"攻击力提升２";
    u.pins.counts[armor]=1;u.pins.monsterSkills[armor]={two};
    auto add=[&](Species id,uint32_t uid,std::vector<LearnedSkill> skills){
        auto& unit=b.units.emplace_back();
        unit.species=id;unit.uid=uid;unit.level=10;unit.party=1;unit.synced=true;unit.skills=std::move(skills);
        snap->inventory[id]={Record::recruited,1};
    };
    add(spear,2211,{{one,50}});add(snake,2715,{{two,0},{one,50}});
    snap->inventory[armor]={Record::seen,0};
    auto node=[&](Species id,int parent,int end){
        auto& n=t.nodes.emplace_back();n.id=id;n.parent=parent;n.end=end;
        n.depth=parent<0?0:t.nodes[parent].depth+1;n.note=end==int(t.nodes.size())?L"使用牧场个体":L"配种";
    };
    node(armor,-1,5);node(spear,0,2);node(snake,0,5);node(bones,2,4);node(wing,2,5);
    t.nodes[0].keep={two};t.focus=2;
    auto check=[&](){return t.check(b,*snap,u.pins,access,&ctx);};
    auto click=[&](D::Command cmd,int i=0,std::wstring key=L""){d.invoke(u,{{},cmd,i,key});};
    auto draw=[&](const wchar_t* name){
        if(!png)return;
        Bitmap canvas(1280,760);{Graphics g(&canvas);d.paint(u,g,1280,760);}
        assert(canvas.Save(name,png)==Ok);
    };
    const auto original=t;
    auto st=check();assert(st[2].candidate==2715 && st[1].candidate==2211 && !st[2].uid);
    assert(st[2].label(true).find(L"已持有")!=std::wstring::npos && st[2].actualBonus==two);
    assert(st[3].covered && st[3].deferred && st[4].covered && !st[0].materials);
    assert(!st[0].unverified && st[0].sources.at(two).find(L"直接继承")!=std::wstring::npos);
    assert(TrailWork::role(b,t,st,2)==L"传技能");
    TrailWork work;work.refresh(b,u.art,t,st,access);
    assert(work.cost.pairs==1 && work.cost.decisions==2 && !work.cost.hunts && !work.cost.stock);
    assert(work.tasks.size()==2 && work.counts[TrailWork::verify]==2 && !work.sp);
    assert(st[0].choosePair && t.nextIndex(st)==0);
    // Keep the viewport fixed across the optional 1280 x 760 screenshot.
    // A real resize deliberately recenters the entire canvas by half the delta.
    d.view={184,111,1280-184-370,760-184};d.layout(t);d.scale=.84f;d.dx=-37;d.dy=18;d.autoFit=d.resetView=false;
    auto prior=d.card(0);
    click(D::selectPair,0,L"2211/2715");
    assert(d.pendingEdit && d.pendingEdit->states[0].materials && d.pendingEdit->work.cost.stock==2);
    assert(d.pendingEdit->impact.find(L"2715")!=std::wstring::npos && d.pendingEdit->impact.find(L"2211")!=std::wstring::npos);
    draw(L"build/tree-pair-consent.png");
    click(D::applyPreview);assert(check()[0].materials && !d.resetView && d.scale==.84f);
    assert(d.card(0).x==prior.x && d.card(0).y==prior.y);
    d.dx-=47;d.scale=1.2f;click(D::undo);
    assert(t.samePlan(original) && !d.resetView && d.dx==-37 && d.dy==18 && d.scale==.84f);
    d.resetView=true;
    draw(L"build/tree-party.png");
    if(png)assert(std::any_of(d.links.begin(),d.links.end(),[](auto& l){return l.cmd==D::selectHeld && l.key==L"2715";}));
    if(png){
        d.page.tab=2;draw(L"build/tree-party-talents.png");
        assert(std::any_of(d.links.begin(),d.links.end(),[&](auto& l){return l.cmd==D::skill && l.key==two;}));
        d.page.tab=0;
    }
    // A preview clears the tree's hit boxes. It must schedule its own paint
    // even when the filter is hidden and the mouse never moves again.
    d.window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"",WS_POPUP|WS_VISIBLE,
                            -32000,-32000,32,32,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(d.window && ValidateRect(d.window,nullptr) && !GetUpdateRect(d.window,nullptr,FALSE));
    click(D::selectHeld,2,L"2715");
    assert(GetUpdateRect(d.window,nullptr,FALSE));
    assert(DestroyWindow(d.window));d.window=nullptr;
    assert(d.pendingEdit && d.pendingEdit->impact.find(L"2715")!=std::wstring::npos && !check()[2].ready);
    b.units[1].reserved=true;click(D::applyPreview);
    assert(d.pendingEdit && !d.pendingEdit->barrier.empty() && !check()[2].candidate);
    click(D::discardPreview);b.units[1].reserved=false;
    click(D::selectHeld,2,L"2715");click(D::applyPreview);
    assert(check()[2].uid==2715 && !check()[0].materials && t.nodes[2].mainAllowed());
    click(D::selectHeld,1,L"2211");click(D::applyPreview);
    st=check();assert(st[1].uid==2211 && st[2].uid==2715 && st[0].materials && st[0].investments.empty());
    assert(st[2].actualBonus==two);
    assert(b.units[0].party==1 && b.units[1].party==1);
    auto file=std::filesystem::temp_directory_path()/(L"dqm4-party-"+std::to_wstring(GetCurrentProcessId())+L".txt");
    assert(t.save(file));Trail reloaded;assert(reloaded.load(file,b) && reloaded.samePlan(t));
    assert(reloaded.check(b,*snap,u.pins,access,&ctx)[0].materials && std::filesystem::remove(file));
    click(D::releaseUnit,1);click(D::applyPreview);
    assert(check()[1].candidate==2211 && check()[2].uid==2715 && !check()[0].materials);
    click(D::undo);assert(check()[0].materials);
    b.units[1].level=9;assert(!check()[0].materials && check()[2].levelGoal==10);b.units[1].level=10;
    b.reserves[snake]=1;assert(!check()[0].materials && !check()[2].uid);b.reserves.clear();
    b.parentIds[{10001,snake}]={2715};assert(!check()[2].uid);b.parentIds.clear();
    b.units[1].uid=777;assert(!check()[2].ready && !check()[0].materials);b.units[1].uid=2715;
    b.waitingForSave=true;assert(!check()[2].source() && !check()[0].materials);b.waitingForSave=false;
    t=original;d.reset();
    click(D::editKeep,2);click(D::editKeep,0);
    assert(t.focus==0 && d.page.tab==9 && d.page.selection==t.nodes[0].keep);
    t=original;d.reset();
    b.units[1].party=3;st=check();assert(st[2].uid==2715 && st[3].covered && !st[3].deferred);
    b.units[1].party=1;
    // Another copy meets only the species requirement. The direct tier on
    // the party member remains visible, without ever auto-consuming it.
    add(snake,2716,{});b.units.back().party=3;snap->inventory[snake].owned=2;
    assert(check()[2].uid==2716);
    auto other=StockShortcut::find(t,b,*snap,u.pins,ctx,check());
    assert(other.at(2).uid==2715 && other.at(2).species==snake);
    b.units.pop_back();snap->inventory[snake].owned=1;
    t.nodes[2].keep={one};b.units[1].skills={{two,0}};
    other=StockShortcut::find(t,b,*snap,u.pins,ctx,check());
    assert(other.at(2).uid==2715 && other.at(2).keep==std::vector<std::wstring>{two});
    t=original;b.units[1].skills={{two,0},{one,50}};
    t.build(b,*snap,u.pins,ctx,access,armor,true);
    st=check();
    assert(t.nodes.size()==3 && t.nodes[2].id==snake && st[2].candidate==2715 && !st[0].unverified);
    // Reopening a pin with an old skeleton donor offers a legal replacement
    // without rewriting the pin. A different skill cannot disappear silently.
    t=original;t.nodes.resize(3);t.nodes[0].end=3;
    auto& old=t.nodes[2];old.id=bones;old.end=3;old.preferred=65;old.keep={one};old.note=L"使用牧场个体";
    auto options=[&](){return StockShortcut::find(t,b,*snap,u.pins,ctx,check());};
    assert(options().at(2).uid==2715 && options().at(2).keep==std::vector<std::wstring>{two});
    old.keep.push_back(L"智力提升１");assert(options().empty());old.keep.pop_back();
    b.units[1].reserved=true;assert(options().empty());b.units[1].reserved=false;
    const auto pinned=t;u.storedTrail=t;u.trailFixed=true;
    draw(L"build/tree-replace-held.png");
    click(D::replaceHeld,2,L"2715");assert(d.pendingEdit && d.pendingEdit->barrier.empty());
    assert(d.pendingEdit->states[2].uid==2715 && !d.pendingEdit->states[0].unverified && t.samePlan(pinned));
    click(D::applyPreview);assert(!u.trailFixed && u.storedTrail.samePlan(pinned) && check()[2].uid==2715);
    click(D::undo);assert(u.trailFixed && t.samePlan(pinned));
    // A full three-skill hunter can sometimes avoid two extra pairings,
    // at the price of explicitly choosing another member of the main party.
    d.reset();t={};u.pins.counts.clear();u.pins.monsterSkills.clear();
    const std::wstring hp=L"ＨＰ提升１";
    b.units[0].skills.push_back({hp,25});b.units[1].skills={{two,30},{hp,2},{one,50}};
    add(10050,1845,{});b.units.back().party=3;
    add(10191,3,{{hp,0}});b.units.back().party=3;
    u.pins.counts[10132]=1;u.pins.monsterSkills[10132]={L"剑术",L"攻击力提升３",L"ＨＰ提升２"};
    node(10132,-1,11);node(10289,0,4);node(10050,1,3);node(10191,1,4);
    node(armor,0,11);node(spear,4,6);node(bones,4,11);node(10009,6,10);node(10045,7,9);
    node(10003,7,10);node(10004,6,11);
    t.nodes[0].keep=u.pins.monsterSkills[10132];t.nodes[1].keep={hp};t.nodes[3].keep={hp};
    t.nodes[4].keep={two};t.nodes[6].keep={one};u.storedTrail=t;
    auto shorter=[&](){return StockRoute::find(t,b,*snap,u.pins,ctx,access,check());};
    for(auto& row:check())assert(!row.invalid);
    auto found=shorter();assert(found.saved==2 && found.route.nodes.size()==7);
    assert(found.route.nodes.front().keep==t.nodes.front().keep && b.units[1].party==1);
    auto fast=found.route.check(b,*snap,u.pins,access,&ctx);
    assert(fast[0].availablePairs==2 && !fast[0].materials && fast[0].label(true)==L"可先配双亲 · 2 组");
    t.anchor=4;assert(!shorter().saved);t.anchor=0;
    b.units[1].reserved=true;assert(!shorter().saved);b.units[1].reserved=false;
    d.checks=check();d.checkedRevision=b.revision;d.shorter=found;d.checkedAccess=access;
    d.planWork.refresh(b,u.art,t,d.checks,access);
    click(D::shorterRoute);assert(d.pendingEdit && d.pendingEdit->barrier.empty());
    assert(d.pendingEdit->estimate.find(L"15/200")!=std::wstring::npos);
    assert(d.pendingEdit->estimate.find(L"13/100")!=std::wstring::npos);
    b.units[1].reserved=true;click(D::applyPreview);assert(d.pendingEdit && !d.pendingEdit->barrier.empty());
    click(D::discardPreview);b.units[1].reserved=false;
    click(D::shorterRoute);click(D::applyPreview);assert(!u.trailFixed && t.samePlan(found.route));
    click(D::undo);assert(u.trailFixed && t.samePlan(u.storedTrail));
    // The same spear occurs twice in this valid recipe. Once the armor is
    // acquired, its old selection must neither lock the spear nor grant
    // permission to spend it on the bird.
    t={};node(10132,-1,7);node(10289,0,4);node(10050,1,3);node(spear,1,4);
    node(armor,0,7);node(spear,4,6);node(snake,4,7);
    t.nodes[5].choose(b.units.front());
    st=check();assert(st[5].uid==2211 && !st[3].source());
    add(armor,2900,{});b.units.back().party=3;
    st=check();for(auto& row:st)assert(!row.invalid);
    assert(st[4].uid==2900 && st[5].covered && st[3].candidate==2211 && !st[3].ready);
    b.units.front().party=3;
    st=check();assert(st[3].uid==2211 && st[5].covered && !st[5].source());
    b.units.pop_back();snap->inventory[armor].owned=0;
    st=check();assert(st[5].uid==2211 && !st[3].source());
    // Both live parents now carry attack II. The pinned skeleton and sand
    // bag are gone. One plain bird branch is legal because the armor can
    // pass BOTH inputs, including HP I, to the hunter.
    b.units.pop_back();snap->inventory[10191].owned=0;
    b.units[0].uid=3136;b.units[0].skills={{two,75},{hp,34}};b.units[0].party=1;
    b.units[1].uid=3181;b.units[1].skills={{two,75},{hp,1}};b.units[1].level=9;
    add(10203,1343,{});b.units.back().party=3;
    t.nodes[0].keep=u.pins.monsterSkills[10132];t.nodes[1].keep={hp};
    t.nodes[3].id=10191;t.nodes[3].keep={hp};t.nodes[4].keep={two};
    t.nodes[5].note=L"使用牧场个体";t.nodes[5].preferred=0;
    t.nodes[6].id=bones;t.nodes[6].keep={one};t.nodes[6].preferred=65;
    st=check();assert(st[0].unverified && st[5].candidate==3136 && options().at(6).uid==3181);
    auto repair=shorter();assert(repair.offered() && !repair.saved);
    d.reset();d.checks=st;d.checkedRevision=b.revision;d.shorter=repair;d.checkedAccess=access;
    d.planWork.refresh(b,u.art,t,st,access);u.storedTrail=t;u.trailFixed=true;
    click(D::shorterRoute);
    assert(d.pendingEdit && d.pendingEdit->barrier.empty() && t.samePlan(u.storedTrail));
    assert(d.pendingEdit->estimate.find(L"75/200")!=std::wstring::npos && d.pendingEdit->estimate.find(L"17/100")!=std::wstring::npos);
    assert(d.pendingEdit->spare.find(L"3181")!=std::wstring::npos);
    click(D::applyPreview);st=check();
    assert(!st[0].unverified && st[1].materials && st[4].label(true)==L"骷髅蛇练至 Lv.10");
    assert(!st[4].materials && st[5].uid==3136 && st[6].uid==3181);
    assert(st[4].inputs.at(two).size()==2 && st[4].inputs.at(hp).size()==2);
    b.units[1].level=10;assert(check()[4].materials);
    click(D::undo);assert(u.trailFixed && t.samePlan(u.storedTrail));
    b.units[1].reserved=true;assert(!shorter().offered() && options().empty());
    std::cout<<"Party stock, direct 0-SP skill, covered branch, permission, refresh and pinned swap OK\n";
}
