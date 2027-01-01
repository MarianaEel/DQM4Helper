#pragma once
static void testPlanManagement(const CLSID* png=nullptr){
    using D=TrailDesk;
    Controls u;u.offline=true;u.treeIsRoot=true;
    auto& b=u.book;auto& d=u.desk;auto& t=u.itinerary;
    assert(b.load("data"));u.art.load("data");b.activeSlot=1;
    u.directory=std::filesystem::temp_directory_path()/(L"dqm4-list-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    assert(std::filesystem::create_directory(u.directory));
    u.syncTrail();u.trailView=true;
    const Species id=10132,other=10296;
    u.pins.counts={{id,2},{other,1}};u.pins.monsterSkills[id]={L"剑术",L"攻击力提升３"};
    auto before=u.pins;
    b.priority=id;b.dirty=true;u.frozen=std::make_shared<Snapshot>();
    auto& n=t.nodes.emplace_back();n.id=id;n.end=3;n.keep=u.pins.monsterSkills[id];
    for(Species sp:{10289u,10024u}){
        auto& child=t.nodes.emplace_back();child.id=sp;child.parent=0;child.depth=1;child.end=int(t.nodes.size());
    }
    t.focus=2;t.anchor=1;
    u.storedTrail=t;u.trailFixed=true;
    assert(t.save(u.trailPath) && before.save(u.directory/L"targets.txt") && before.saveSkills(u.directory/L"skills.txt"));
    auto click=[&](D::Command cmd,int i=0){d.invoke(u,{{},cmd,i,{}});};
    auto draw=[&](const wchar_t* f,int width=1366,int height=810){
        if(!png)return;
        Bitmap image(width,height);
        {Graphics g(&image);d.paint(u,g,width,height);}
        assert(image.Save(f,png)==Ok);
        for(auto& l:d.links)assert(l.rect.x+l.rect.w<=width && l.rect.y+l.rect.h<=height);
    };
    draw(L"build/tree-plans.png");
    auto original=t;
    const auto scale=d.scale,x=d.dx,y=d.dy;
    click(D::removePlan,id);assert(d.plans.managing==id && u.pins.counts.contains(id));
    draw(L"build/tree-plan-remove.png");
    click(D::removeBoth,id);assert(!d.plans.managing && !u.pins.counts.contains(id) && !u.pins.monsterSkills.contains(id));
    assert(!b.priority && !u.trailFixed && u.storedTrail.nodes.empty());
    assert(t.samePlan(original) && t.focus==2 && u.trailView && d.scale==scale && d.dx==x && d.dy==y);
    draw(L"build/tree-plan-removed.png",1024,600);
    click(D::undoPlan);
    assert(u.trailFixed && b.priority==id && u.storedTrail.samePlan(original) && t.anchor==1);
    field::Pins disk;disk.load(u.directory/L"targets.txt");disk.loadSkills(u.directory/L"skills.txt");
    Trail saved;assert(saved.load(u.trailPath,b) && saved.samePlan(original) && saved.anchor==1);
    assert(disk.counts==before.counts && disk.monsterSkills==before.monsterSkills);
    click(D::managePlan,id);click(D::planMore);assert(u.pins.counts.at(id)==3);
    click(D::planLess);assert(u.pins.counts.at(id)==2);
    click(D::planPriority);assert(!b.priority);
    click(D::removePlan,id);assert(!u.pins.counts.contains(id) && u.trailFixed && u.storedTrail.samePlan(original));
    click(D::undoPlan);assert(u.pins.counts==before.counts);
    click(D::removePlan,other);assert(!u.pins.counts.contains(other) && t.samePlan(original) && u.trailFixed);
    click(D::undoPlan);assert(u.pins.counts==before.counts);
    // Failed skill write must not remove a goal from disk or from the desk.
    assert(std::filesystem::create_directory(u.directory/L"skills.txt.new"));
    click(D::removePlan,id);click(D::removeBoth,id);
    assert(u.wishSaveError && u.trailFixed && u.pins.counts==before.counts);
    field::Pins recovered;recovered.load(u.directory/L"targets.txt");
    assert(recovered.counts==before.counts && saved.load(u.trailPath,b) && saved.samePlan(original));
    assert(std::filesystem::remove(u.directory/L"skills.txt.new"));
    click(D::back);click(D::pin);assert(!u.trailFixed);
    click(D::pin);assert(u.trailFixed && !t.anchor);click(D::pinBranch,2);assert(t.anchor==2);
    for(auto file:{L"targets.txt",L"skills.txt",L"route.ini",L"trail-slot1.txt"})std::filesystem::remove(u.directory/file);
    assert(std::filesystem::remove(u.directory));
    std::cout<<"In-tree plan removal, independent pin scope, undo, priority and failure rollback OK\n";
}
