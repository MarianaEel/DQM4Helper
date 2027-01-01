#pragma once

// Carry one individual from the last intermediate to a completed build.
// Use real pair recipes, synthetic IDs and an isolated test profile.
static void testTeamHome(const std::filesystem::path& root,const CLSID* png=nullptr){
    using D=TrailDesk;
    Controls u;u.offline=u.treeIsRoot=u.trailView=true;u.directory=root/L"team-home";
    assert(std::filesystem::create_directory(u.directory));
    auto& b=u.book;auto& d=u.desk;auto& p=d.picker;auto& team=p.teams;
    assert(b.load("data"));b.activeSlot=1;u.art.load("data");u.syncTrail();u.trailView=true;
    auto snap=std::make_shared<Snapshot>();u.frozen=snap;
    auto& ex=u.trailSettings();ex.manual=ex.breeding=true;
    for(auto& [id,e]:b.entries)snap->inventory[id]={Record::seen,0};
    const Species killer=10029,hunter=10132,armor=10208,restless=10024,knight=10021;
    const std::wstring sword=L"剑术",atk=L"攻击力提升３",hp=L"ＨＰ提升３",hp2=L"ＨＰ提升２",hp1=L"ＨＰ提升１";
    u.pins.counts[killer]=1;u.pins.monsterSkills[killer]={sword,atk,hp};
    auto add=[&](Species id,uint32_t uid,int party,std::vector<LearnedSkill> skills){
        auto& v=b.units.emplace_back();
        v.uid=uid;v.species=id;v.level=16;v.party=party;v.size=1;v.synced=true;
        v.unspentSp=54;v.skills=std::move(skills);
        auto& row=snap->inventory[id];row.record=Record::recruited;row.owned=row.owned.value_or(0)+1;
    };
    auto removeUnit=[&](uint32_t uid){
        auto& held=snap->inventory[b.findUnit(uid)->species];--*held.owned;
        std::erase_if(b.units,[&](const auto& v){return v.uid==uid;});
    };
    auto refresh=[&](){
        b.dirty=true;b.refresh(*snap,u.pins,&u.art.skillCtx);p.invalidate();d.checks.clear();
    };
    auto draw=[&](const wchar_t* name=nullptr,int w=1366,int h=810){
        Bitmap image(w,h);{Graphics g(&image);d.paint(u,g,w,h);}
        if(png && name)assert(image.Save(name,png)==Ok);
        if(p.active)for(auto& link:d.links){
            auto r=link.rect;
            assert(r.x>=0 && r.y>=0 && r.x+r.w<=w && r.y+r.h<=h && r.w>0 && r.h>0);
            assert(d.hit(r.x+r.w/2,r.y+r.h/2)==&link);
        }
    };
    auto click=[&](D::Command key,int index=0){
        auto it=std::find_if(d.links.begin(),d.links.end(),[&](auto& v){return v.cmd==key && v.index==index;});
        assert(it!=d.links.end());const auto rect=it->rect;
        auto hit=d.hit(rect.x+rect.w/2,rect.y+rect.h/2);assert(hit==&*it);
        auto link=*hit;d.invoke(u,link);
    };
    auto back=[&](){d.invoke(u,{{},D::back,0,{}});draw();};
    add(hunter,77,1,{{sword,20},{atk,100},{hp1,12}});
    add(knight,78,3,{{hp1,100}});add(10109,79,3,{});add(10072,80,3,{});
    add(restless,81,3,{}); // Wrong skill on a duplicate must not interrupt the recipe.
    add(10296,86,1,{{L"爆炸之心",100}});
    auto& stored=u.storedTrail;
    auto node=[&](Species id,int parent,int end,std::vector<std::wstring> goals={}){
        auto& v=stored.nodes.emplace_back();v.id=id;v.parent=parent;v.end=end;
        v.depth=parent<0?0:stored.nodes[parent].depth+1;v.keep=std::move(goals);
        v.note=end>int(stored.nodes.size())?L"配种":L"使用牧场个体";
    };
    node(killer,-1,9,{sword,atk,hp});node(hunter,0,4,{sword,atk});
    node(10289,1,3);node(restless,1,4);
    node(armor,0,9,{hp2});node(restless,4,8,{hp2});node(knight,5,7,{hp1});node(10109,5,8);node(10072,4,9);
    stored.focus=5;const auto original=stored;
    refresh();d.findTarget(u,0,TrailPicker::team);
    draw(L"build/team-home.png");draw(L"build/team-home-small.png",1024,600);
    const auto initial=team.draft;
    click(D::ranchAdvice);assert(u.inAdvisor() && !u.trainingView && !u.partyView && !u.stageView);
    u.act(Controls::back);draw(nullptr,1024,600);assert(p.active && team.draft==initial);
    click(D::buildTrainer);assert(u.inAdvisor() && u.trainingView);
    u.act(Controls::back);draw(nullptr,1024,600);assert(p.active && team.draft==initial);
    click(D::teamMode,2);draw(nullptr,1024,600);assert(team.testing);
    click(D::manageTeam);assert(u.inAdvisor() && u.partyView);
    u.act(Controls::back);draw(nullptr,1024,600);click(D::teamMode,1);draw();
    assert(p.active && team.draft==initial);
    auto& r=team.road;
    assert(team.stage && !team.stepsView && p.row==0 && team.tier==2 && r.fixed && r.current==77);
    assert(team.directCount(0)==2 && r.carried[0].exact(sword) && r.carried[1].exact(atk) && !r.carried[2].uid);
    assert(!r.done && r.steps.size()==1 && r.steps[0].ready && r.steps[0].node==5);
    assert(r.steps[0].title.find(L"#78")!=std::wstring::npos && r.steps[0].title.find(L"#79")!=std::wstring::npos);
    assert(r.steps[0].path==b.name(armor)+L" → "+b.name(killer));
    assert(team.supplies.fixedStock.contains(77) && team.supplies.fixedStock.contains(78) && !team.supplies.fixedStock.contains(81));
    assert(team.supplies.assignedTo(team.progress,77)==0 && team.supplies.assignedTo(team.progress,78)==0);
    auto other=team.makeRoute(u,3,4,u.trailAccess());
    for(const auto& st:other.check(b,*snap,u.pins,u.trailAccess(),&u.art.skillCtx))
        assert(!team.supplies.fixedStock.contains(st.source()));
    const auto* originalNodes=r.route.nodes.data();
    click(D::buildRow,1);draw();
    assert(team.visited.at(0).route.nodes.data()==originalNodes);
    assert(r.comparison && r.current==86 && team.directCount(1)==0);
    assert(!r.steps.empty() && r.steps.front().source>=0);
    const auto missing=team.draft.slots[1].trees[r.steps.front().source];
    click(D::buildDo);draw();assert(team.forge.active() && team.forge.page.key==missing);back();
    click(D::teamMode,3);draw();click(D::teamMode,1);draw();assert(p.row==1 && !team.stepsView);
    click(D::buildRow,0);draw();assert(!r.comparison && r.current==77);
    assert(r.route.nodes.data()==originalNodes && team.visited.contains(1));
    stored={};++d.pinRevision;draw();
    assert(team.visited.empty() && r.pin==d.pinRevision && !r.fixed && team.supplies.fixedStock.empty());
    stored=original;++d.pinRevision;draw();assert(r.fixed && team.supplies.fixedStock.contains(77));
    click(D::buildBenefits,1);draw(L"build/team-benefits.png");assert(team.benefits);back();
    const auto draft=team.draft;
    click(D::buildPreset,-2);draw();click(D::buildPreset,1);draw(nullptr,1024,600);
    assert(team.presets && team.draft==draft);back();assert(!team.presets && team.draft==draft);
    click(D::buildPreset,-2);draw();click(D::buildPreset,1);draw();click(D::buildPreset,8);draw();
    assert(team.draft!=draft && !u.journey.saved && team.visited.empty());click(D::buildUndo);draw();assert(team.draft==draft);
    click(D::buildRow,0);draw();click(D::buildEditing,1);draw();assert(team.editing);back();assert(!team.editing);
    click(D::teamMode,3);assert(!p.dirty);draw();assert(team.stepsView);
    click(D::buildDo);draw(L"build/team-branch.png");auto& tree=u.itinerary;
    assert(!p.active && !u.trailFixed && tree.focus==5 && d.collapsed[1] && !tree.nodes[1].folded);
    assert(std::none_of(d.links.begin(),d.links.end(),[](auto& l){return l.cmd==D::pin;}));
    assert(std::find(d.visible.begin(),d.visible.end(),2)==d.visible.end());
    d.invoke(u,{{},D::fold,1,{}});draw();assert(!d.collapsed[1] && tree.focus==1);
    d.invoke(u,{{},D::locate,2,{}});refresh();draw();assert(tree.focus==2 && !d.collapsed[1]);
    d.invoke(u,{{},D::fold,1,{}});draw();assert(d.collapsed[1] && !tree.nodes[1].folded);
    d.invoke(u,{{},D::locate,6,{}});draw();assert(tree.focus==6);
    // Spend the right ingredients. The newly available intermediate
    // replaces the focused child and opens back up when it disappears.
    removeUnit(78);removeUnit(79);add(restless,82,3,{{hp2,200}});
    refresh();draw();assert(tree.focus==5 && d.collapsed[5] && d.checks[5].uid==82);
    removeUnit(82);refresh();draw();assert(!d.collapsed[5]);
    add(restless,82,3,{{hp2,200}});refresh();draw();
    back();assert(p.active && p.row==0 && team.stepsView && r.steps.size()==1 && r.steps[0].node==4);
    assert(r.steps[0].title.find(L"#82")!=std::wstring::npos);
    // A click queued before a refresh cannot launch an obsolete pairing.
    removeUnit(80);removeUnit(82);add(armor,83,3,{{hp2,200}});refresh();
    d.invoke(u,{{},D::buildDo,0,{}});assert(p.active);draw();
    assert(r.steps.size()==1 && !r.steps[0].node && r.steps[0].ready);
    assert(r.carried[2].uid==83 && r.carried[2].tree==hp2 && team.directCount(0)==2);
    removeUnit(77);removeUnit(83);add(killer,84,1,{{sword,20},{atk,50},{hp2,100}});
    add(10001,85,3,{});refresh();draw();assert(team.progress.members[0].uid==84 && r.current==84);
    assert(r.continuing && !r.fixed && r.route.nodes[0].practice() && r.states[1].uid==84);
    assert(r.steps.size()==1 && r.steps[0].training && r.steps[0].detail.find(L"46 SP")!=std::wstring::npos);
    assert(r.steps[0].title.find(L"ＨＰ提升２ → ３")!=std::wstring::npos);
    assert(r.route.nodes[1].keep==std::vector<std::wstring>({sword,atk,hp2}));
    assert(!u.book.findUnit(84)->locked() && b.findUnit(84)->needsConsent());
    click(D::teamMode,1);draw(L"build/team-continue.png");
    b.findUnit(84)->guard=Individual::Guard::lock;refresh();draw();
    assert(!r.continuing && r.missingMate && r.steps.size()==1 && r.steps[0].source==2);
    click(D::buildDo);draw();assert(team.forge.active() && team.forge.page.key==hp);back();
    b.findUnit(84)->guard=Individual::Guard::standard;
    b.findUnit(84)->skills[2]={hp,0};refresh();draw();
    assert(!r.done && !r.missingMate && r.steps.size()==3 && r.steps[0].ready);
    assert(r.steps[1].training && r.steps[1].detail.find(L"146 SP")!=std::wstring::npos);
    assert(r.steps[2].training && r.steps[2].detail.find(L"200 SP")!=std::wstring::npos);
    click(D::buildDo);draw();assert(team.spend==0);back();
    b.findUnit(84)->skills={{sword,70},{atk,200},{hp,200}};refresh();draw(L"build/team-finished.png");
    assert(r.done && r.steps.empty() && team.status(0)==L"培养达标");
    assert(stored.samePlan(original) && stored.focus==5 && !u.journey.saved && !std::filesystem::exists(u.trailPath));
    assert(std::filesystem::is_empty(u.directory));
    assert(std::filesystem::remove(u.directory));
    std::cout<<"Team growth, ancestry, pinned stock, stale clicks, continuation and shared SP OK\n";
}
