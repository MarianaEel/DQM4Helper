#pragma once
static void testPractice(const CLSID* png=nullptr){
    Controls u;u.offline=true;u.trailView=true;u.treeIsRoot=true;
    auto& b=u.book;assert(b.load("data"));b.activeSlot=1;
    u.art.load("data");auto& ctx=u.art.skillCtx;auto& d=u.desk;auto& t=u.itinerary;
    auto snap=std::make_shared<Snapshot>();u.frozen=snap;
    for(auto& [id,e]:b.entries)snap->inventory[id]={Record::seen,0};
    auto add=[&](Species id,uint32_t uid,int points,std::vector<LearnedSkill> skills){
        auto& unit=b.units.emplace_back();unit.species=id;unit.uid=uid;unit.level=13;unit.party=3;
        unit.synced=true;unit.unspentSp=points;unit.skills=std::move(skills);
        auto& row=snap->inventory[id];row.record=Record::recruited;row.owned=row.owned.value_or(0)+1;
    };
    const Species sailor=10296;
    const std::wstring bang=L"爆炸之心",evolved=L"爆炸之精髓",wisdom=L"智力提升１",mp=L"ＭＰ提升１";
    auto& wanted=u.pins.monsterSkills[sailor];wanted={evolved};
    u.pins.counts[sailor]=1;
    add(sailor,101,30,{{bang,48},{wisdom,0}});
    auto& ex=u.trailSettings();ex.manual=true;ex.breeding=true;ex.open.insert(L"原木地区 · 盛夏海岸");
    auto access=u.trailAccess();assert(access.places.contains(sailor));
    auto plan=[&](bool twins){return t.practicePlan(b,*snap,u.pins,ctx,access,sailor,wanted,twins);};
    auto states=[&](){return t.check(b,*snap,u.pins,access,&ctx);};
    auto work=[&](){TrailWork w;w.refresh(b,u.art,t,states(),access);return w;};
    auto draw=[&](const wchar_t* name){
        if(!png)return;
        Bitmap image(1366,810);
        {Graphics g(&image);d.paint(u,g,1366,810);}
        assert(image.Save(name,png)==Ok);
    };
    using D=TrailDesk;
    auto click=[&](D::Command cmd){d.invoke(u,{{},cmd,0,{}});};
    assert(plan(true) && t.nodes.size()==3 && t.nodes.front().practice());
    assert(states()[1].uid==101 && states()[2].catchable() && !states()[0].materials);
    assert(t.practiceMate(2) && !t.practiceMate(1) && work().cost.hunts==1);
    access.estimated=true;assert(!plan(true));access.estimated=false;
    add(sailor,102,4,{{bang,18}});
    assert(plan(true));
    auto pair=states();assert(pair[1].uid!=pair[2].uid && pair[1].uid && pair[2].uid);
    assert(!pair[0].invalid && !pair[0].unverified && pair[0].points.at(evolved).find(L"66/100")!=std::wstring::npos);
    assert(work().sp==34 && !work().earn && !pair[0].materials);
    b.units[0].skills[0].sp=82;assert(states()[0].materials);
    b.units[0].skills[0].sp=48;
    b.units[0].reserved=true;b.units[1].party=1;access.places.clear();
    assert(!plan(true) && !states()[0].materials);
    b.units[0].reserved=false;b.units[1].party=3;access=u.trailAccess();
    add(10180,103,30,{{mp,20}});add(10138,104,24,{{wisdom,5}});
    wanted={evolved,L"智力提升３",L"ＭＰ提升２"};
    t.build(b,*snap,u.pins,ctx,access,sailor);
    assert(t.nodes.front().practice() && t.nodes.front().keep==wanted && t.nodes.size()==5);
    assert(t.nodes[1].practice() && t.nodes[1].end==4 && !states()[0].unverified && !states()[1].unverified);
    auto step=states();std::set<uint32_t> ids;
    for(auto& s:step)if(s.uid)assert(ids.insert(s.uid).second);
    assert(ids.size()==3 && work().cost.pairs==2 && !work().cost.hunts);
    draw(L"build/tree-sailor.png");
    const auto original=t;
    click(D::practiceTwins);
    assert(d.pendingEdit && d.pendingEdit->barrier.empty() && !d.pendingEdit->estimate.empty());
    assert(d.pendingEdit->route.nodes[2].id==sailor && d.pendingEdit->route.nodes[3].id==sailor);
    draw(L"build/tree-sailor-compare.png");
    click(D::applyPreview);assert(!d.pendingEdit && !d.revisions.empty());
    auto file=std::filesystem::temp_directory_path()/(L"dqm4-practice-"+std::to_wstring(GetCurrentProcessId())+L".txt");
    Trail restored;assert(t.save(file) && restored.load(file,b) && restored.samePlan(t));
    assert(std::filesystem::remove(file));
    click(D::undo);assert(t.samePlan(original));
    // Remove an intermediate prerequisite, inspect its downstream impact,
    // cancel, then apply and undo without changing the tracked build.
    t.focus=1;d.checks.clear();
    auto edit=[&](D::Command cmd,const std::wstring& key=L""){d.invoke(u,{{},cmd,1,key});};
    edit(D::editKeep);assert(d.page.tab==9);
    const std::wstring second=L"智力提升２";
    assert(std::find(d.page.selection.begin(),d.page.selection.end(),second)!=d.page.selection.end());
    draw(L"build/tree-keep.png");
    edit(D::toggleKeep,second);edit(D::reviewKeep);
    assert(d.pendingEdit && d.pendingEdit->impact.find(L"智力提升３")!=std::wstring::npos && t.samePlan(original));
    draw(L"build/tree-keep-warning.png");
    click(D::discardPreview);assert(d.page.tab==9 && t.samePlan(original));
    edit(D::reviewKeep);click(D::applyPreview);
    assert(!t.samePlan(original) && u.pins.monsterSkills.at(sailor)==original.loadout());
    click(D::undo);assert(t.samePlan(original));
    b.units[0].party=1;t.focus=0;
    d.invoke(u,{{},D::practiceHere,101,{}});
    assert(d.pendingEdit && d.pendingEdit->impact.find(L"#101")!=std::wstring::npos && d.pendingEdit->barrier.empty());
    assert(t.samePlan(original) && b.units[0].party==1);
    b.units[0].reserved=true;
    click(D::applyPreview);assert(d.pendingEdit && !d.pendingEdit->barrier.empty() && b.units[0].party==1);
    click(D::discardPreview);
    b.units[0].reserved=false;d.invoke(u,{{},D::practiceHere,101,{}});
    click(D::applyPreview);assert(!d.pendingEdit && b.units[0].party==1 && states()[2].uid==101);
    std::cout<<"Practice: different individuals, same-species pair, 66/100 SP, protected roster and full three-talent route OK\n";
}
