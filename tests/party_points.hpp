#pragma once

static void testPartyPoints(const std::filesystem::path& root,const CLSID* png=nullptr){
    using D=TrailDesk;
    Controls u;u.offline=true;u.treeIsRoot=true;u.directory=root/L"party-points";
    assert(std::filesystem::create_directory(u.directory));
    auto& b=u.book;auto& d=u.desk;auto& t=u.itinerary;
    assert(b.load("data"));b.activeSlot=1;u.art.load("data");
    const auto& ctx=u.art.skillCtx;
    auto snap=std::make_shared<Snapshot>();u.frozen=snap;
    auto& ex=u.trailSettings();ex.manual=true;ex.breeding=true;
    constexpr Species hunter=10132,armor=10024,spear=10109,snake=10449;
    const std::wstring attack=L"攻击力提升２",hp=L"ＨＰ提升１",higher=L"攻击力提升３",health=L"ＨＰ提升２";
    auto add=[&](Species id,uint32_t uid,int team,unsigned mask,int spare,std::vector<LearnedSkill> skills){
        auto& unit=b.units.emplace_back();
        unit.species=id;unit.uid=uid;unit.party=team;unit.slotMask=mask;unit.synced=true;
        unit.level=10;unit.unspentSp=spare;unit.skills=std::move(skills);
        snap->inventory[id]={Record::recruited,1};
    };
    add(spear,3136,1,0,11,{{attack,75},{hp,34}});
    add(snake,3181,1,0,19,{{attack,75},{hp,1}});
    b.units[1].level=9;
    add(10050,1845,3,0,0,{});add(10203,1343,3,0,0,{});
    for(auto id:{hunter,armor,10289u})snap->inventory[id]={Record::seen,0};
    u.pins.counts[hunter]=1;u.pins.monsterSkills[hunter]={L"剑术",higher,health};
    u.populate();u.makeTrail(hunter);u.trailView=true;
    auto act=[&](D::Command cmd,int i=0){d.invoke(u,{{},cmd,i,{}});};
    auto draw=[&](const wchar_t* path=nullptr){
        int w=1024,h=600;
        Bitmap image(w,h);{Graphics g(&image);d.paint(u,g,w,h);}
        if(png && path)assert(image.Save(path,png)==Ok);
        for(auto& l:d.links)if(l.rect.w>0 && l.rect.h>0)
            assert(l.rect.x>=0 && l.rect.y>=0 && l.rect.x+l.rect.w<=w && l.rect.y+l.rect.h<=h);
    };
    auto visible=[&](D::Command cmd){return std::any_of(d.links.begin(),d.links.end(),[&](const auto& l){return l.cmd==cmd;});};
    const auto file=b.partyPath(u.directory);
    draw();assert(visible(D::myParty) && visible(D::skillPlan));
    act(D::myParty);assert(d.partyPanel && d.partyPanel->byMember);draw();
    act(D::partyToggle,0);act(D::cancelParty);
    assert(!d.partyPanel && b.units[0].needsConsent() && !std::filesystem::exists(file));
    act(D::myParty);act(D::partyToggle,0);act(D::partyToggle,1);
    b.activeSlot=2;act(D::applyParty);
    assert(d.partyPanel && !std::filesystem::exists(file) && !std::filesystem::exists(b.partyPath(u.directory)));
    b.activeSlot=1;act(D::applyParty);
    assert(!d.partyPanel && !b.units[0].protectedParent() && !b.units[1].protectedParent());
    PartyPolicy persisted;assert(persisted.load(file) && persisted==b.partyPolicy);
    auto copy=b.units[0];copy.uid=9001;assert(persisted.rule(copy)==Individual::Guard::standard);
    // An older snapshot's two per-UID releases do not unlock the first two slots.
    b.units[0].slotMask=4;b.units[1].slotMask=2;
    add(10001,10,1,1,0,{});add(10002,20,2,3,0,{});
    b.applyPartyPolicy();assert(b.units[0].needsConsent() && b.units[1].needsConsent());
    act(D::myParty);assert(!d.partyPanel->byMember && d.partyPanel->roster.placed[0]==10);
    act(D::partyToggle,4);act(D::applyParty);
    assert(persisted.load(file) && persisted.rule(*b.findUnit(10))==Individual::Guard::standard);
    assert(b.units[0].needsConsent() && b.units[1].needsConsent() && b.findUnit(20)->locked());
    auto large=*b.findUnit(10);large.slotMask=3;
    persisted.toggle(0);assert(persisted.rule(large)==Individual::Guard::standard);
    persisted.toggle(0);assert(persisted.rule(large)==Individual::Guard::lock);
    act(D::myParty);act(D::partyDefault);act(D::applyParty);act(D::myParty);
    act(D::partyToggle,2);std::swap(b.units[0].slotMask,b.units[1].slotMask);act(D::applyParty);
    assert(d.partyPanel && !d.partyPanel->matches(u));act(D::cancelParty);
    std::swap(b.units[0].slotMask,b.units[1].slotMask);
    act(D::myParty);act(D::partyToggle,2);act(D::partyToggle,1);act(D::partyToggle,4);
    draw(L"build/tree-slot-protection.png");act(D::applyParty);
    assert(!d.partyPanel && persisted.load(file) && persisted.slots==25);
    assert(b.findUnit(10)->needsConsent() && b.findUnit(20)->locked());
    assert(!b.units[0].protectedParent() && !b.units[1].protectedParent());
    std::swap(b.units[0].slotMask,b.findUnit(10)->slotMask);b.applyPartyPolicy();
    assert(b.units[0].needsConsent() && !b.findUnit(10)->protectedParent());
    std::swap(b.units[0].slotMask,b.findUnit(10)->slotMask);b.units[0].reserved=true;b.applyPartyPolicy();
    assert(b.units[0].locked());b.units[0].reserved=false;
    // Remove the two test stand-ins before comparing the two-generation route.
    b.units.resize(4);snap->inventory[10001].owned=0;snap->inventory[10002].owned=0;
    b.dirty=true;u.populate();u.makeTrail(hunter);d.reset();
    act(D::skillPlan);draw(L"build/tree-split-budget.png");
    assert(d.page.tab==10 && t.nodes.size()==7 && !d.earlier);
    auto& work=d.planWork;
    assert(work.sp==115 && work.earn==85 && !work.unknownSp && work.payments.size()==2);
    int mid=work.payments[0].node;
    assert(t.nodes[mid].id==armor && d.checks[mid].inputs.at(higher).size()==2 && d.checks[mid].inputs.at(health).size()==2);
    assert(d.checks[0].inputs.at(higher).front().second==higher);
    assert(!d.checks[mid].materials && !d.checks[mid].unverified);
    auto& first=work.payments[0];auto& second=work.payments[1];
    assert(first.skill==attack && first.paid==150 && first.target==200 && second.paid==35);
    assert(first.shares[0].add()==21 && first.shares[1].add()==29);
    assert(second.shares[0].add()==33 && second.shares[1].add()==32);
    assert(work.trainable.at(3136).extra.at(hp)==67 && work.trainable.at(3181).minimumLevel==10);
    act(D::queueTraining);assert(u.trainer.manualTrainees.size()==2);
    auto stored=u.trainer;stored.loadFile(b,u.directory);assert(!stored.error && stored.manualTrainees.size()==2);
    for(auto& g:stored.manualTrainees){
        auto unit=*b.findUnit(g.uid);
        assert(g.grouped() && !g.graduated(unit) && g.remaining(unit)==(g.uid==3136?43:42));
        unit.unspentSp+=g.remaining(unit);
        assert(g.graduated(unit)==(g.uid==3136));unit.level=10;assert(g.graduated(unit));
        unit.skills[0].sp+=1;unit.unspentSp-=1;assert(g.graduated(unit));
        unit.skills[0].sp-=1;assert(!g.graduated(unit));
    }
    const auto early=t;
    // A pin made under the old policy retains its shape until the preview is accepted.
    t.nodes[mid].keep={attack,hp};u.storedTrail=t;u.trailFixed=true;d.reset();
    act(D::skillPlan);draw();assert(d.earlier && visible(D::earlyUpgrade));
    act(D::earlyUpgrade);assert(d.pendingEdit && d.pendingEdit->barrier.empty() && t.samePlan(u.storedTrail));
    b.units[0].reserved=true;act(D::applyPreview);assert(d.pendingEdit && !d.pendingEdit->barrier.empty());
    act(D::discardPreview);b.units[0].reserved=false;d.checks.clear();draw();
    act(D::earlyUpgrade);act(D::applyPreview);
    assert(t.samePlan(early) && !u.trailFixed && d.page.tab==10);
    act(D::undo);assert(u.trailFixed && t.samePlan(u.storedTrail));
    // A previously approved UID must not bypass an explicit slot protection.
    t=early;t.nodes[mid+1].choose(b.units[0]);
    assert(t.check(b,*snap,u.pins,u.trailAccess(),&ctx)[mid+1].uid==3136);
    act(D::myParty);act(D::partyToggle,2);act(D::applyParty);
    assert(b.units[0].locked() && !t.check(b,*snap,u.pins,u.trailAccess(),&ctx)[mid+1].source());
    act(D::myParty);act(D::partyDefault);act(D::applyParty);assert(b.units[0].needsConsent());
    assert(std::filesystem::remove(file));
    {std::ofstream out(file);out<<"TEAM1 15 0\n";}
    assert(persisted.load(file) && persisted.rule(b.units[0])==Individual::Guard::lock);
    {std::ofstream out(file);out<<"TEAM1 256 0\n";}
    assert(!persisted.load(file));b.partyPolicyError=true;b.applyPartyPolicy();assert(b.units[0].locked());
    assert(std::filesystem::remove(file));
    assert(std::filesystem::remove(stored.file));
    assert(std::filesystem::remove(u.directory));
    std::cout<<"Team slot guards, legacy fallback, stale edits, early SP sharing, queue, pin and undo OK\n";
}

static void testParentBudgets(){
    ParentPoints pool(22,17);
    auto single=pool.spend(32,1);
    assert(single.used[0]==22 && single.earn[0]==10 && !single.add(1));
    auto shared=pool.spend(42,3);
    assert(!shared.used[0] && shared.used[1]==17 && pool.total()==35 && pool.peak()==18);
    for(int x=0;x<10;++x)for(int y=0;y<10;++y)for(int need=0;need<=25;++need){
        ParentPoints trial(x,y);
        auto amount=trial.spend(need,3);
        assert(amount.add(0)+amount.add(1)==need && amount.used[0]<=x && amount.used[1]<=y);
        assert(trial.total()==std::max(0,need-x-y) && trial.peak()==(trial.total()+1)/2);
    }
    Controls ui;auto& b=ui.book;auto& art=ui.art;
    assert(b.load("data"));art.load("data");b.activeSlot=1;
    constexpr Species armor=10024,spear=10109,snake=10449;
    const std::wstring attack=L"攻击力提升２",higher=L"攻击力提升３",hp=L"ＨＰ提升１",health=L"ＨＰ提升２";
    Individual a,best,other;
    a.uid=7;a.species=spear;a.level=12;a.party=3;a.unspentSp=30;a.synced=true;a.skills={{attack,100},{hp,50}};
    best=a;best.species=snake;best.uid=8;best.skills={{attack,0}};best.unspentSp=65;
    other=best;other.uid=9;other.skills={{attack,40}};other.unspentSp=0;
    b.units={a,other,best};
    Snapshot snap{};snap.inventory[spear]={Record::recruited,1};
    snap.inventory[snake]={Record::recruited,2};snap.inventory[armor]={Record::seen,0};
    HuntAccess access;access.breeding=true;
    auto& pins=ui.pins;pins.counts[armor]=1;pins.monsterSkills[armor]={higher,health};
    Trail t;TrailWork work;
    auto calculate=[&](){
        auto state=t.check(b,snap,pins,access,&art.skillCtx);
        work.refresh(b,art,t,state,access);return state;
    };
    t.build(b,snap,pins,art.skillCtx,access,armor,true);
    auto st=calculate();
    assert(t.nodes.size()==3 && st[1].uid==7 && st[2].uid==8);
    assert(st[0].inputs.at(higher).size()==2 && !st[0].materials);
    assert(work.sp==150 && work.earn==55 && work.budgets.at(1).used==30 && work.budgets.at(2).used==65);
    assert(work.budgets.at(1).earn==28 && work.budgets.at(2).earn==27);
    b.units[2].unspentSp=-1;st=calculate();assert(work.unknownSp && !st[0].materials);
    b.units[2].skills[0].sp=-1;st=calculate();
    assert(!st[0].materials && st[0].points.at(higher).find(L"核对 SP")!=std::wstring::npos);
    b.units[2].skills={{higher,0}};b.units[2].unspentSp=65;
    t.build(b,snap,pins,art.skillCtx,access,armor,true);st=calculate();
    assert(st[2].uid==8 && st[0].inputs.at(higher).front().second==higher && work.sp==50);
    b.units[2].skills={{L"攻击力提升１",85}};b.units[1].reserved=true;
    t.build(b,snap,pins,art.skillCtx,access,armor,true);st=calculate();
    assert(st[0].inputs.at(higher).size()==1 && work.sp==150 && work.earn==120 && !work.budgets.contains(2));
    // Keep an existing pin, and look specifically for a second copy carrying
    // the right tier, including another individual of the current species.
    ui.frozen=std::make_shared<Snapshot>(snap);ui.itinerary=t;ui.storedTrail=t;ui.trailFixed=true;
    auto& desk=ui.desk;
    auto click=[&](TrailDesk::Command cmd,int index=0,const std::wstring& key=L""){desk.invoke(ui,{{},cmd,index,key});};
    click(TrailDesk::skillPlan);click(TrailDesk::swapList,2,attack);
    assert(desk.page.tab==6 && desk.page.partnerSkill==attack);
    auto partners=[&](){return ui.itinerary.alternatives(b,snap,pins,art.skillCtx,access,st,attack);};
    assert(partners().empty());b.units[1].reserved=false;
    assert(partners().size()==1 && partners().front().uid==9);
    click(TrailDesk::swapParent,snake);
    assert(desk.pendingEdit && desk.pendingEdit->barrier.empty() && desk.pendingEdit->states[2].uid==9);
    assert(desk.pendingEdit->estimate.find(L"140/200")!=std::wstring::npos);
    b.units[1].reserved=true;click(TrailDesk::applyPreview);
    assert(desk.pendingEdit && !desk.pendingEdit->barrier.empty() && ui.itinerary.samePlan(t));
    click(TrailDesk::discardPreview);b.units[1].reserved=false;
    click(TrailDesk::swapParent,snake);click(TrailDesk::applyPreview);
    assert(desk.page.tab==10 && ui.itinerary.nodes[2].preferred==9 && ui.storedTrail.samePlan(t));
    b.units[1].reserved=true;
    // The compact wish list can share a standalone evolution but cannot take
    // a parent from a protected slot or reserve it twice for other wishes.
    b.units[2].skills={{attack,75}};pins={};pins.skills={higher};
    assert(StageGuide::trackSkillAsset(higher,L"属性",b,art,armor).compareParents);
    auto refresh=[&](){b.dirty=true;b.refresh(snap,pins,&art.skillCtx);};
    refresh();
    auto& route=b.skillRoutes.at(higher);
    assert(route.joint.at(higher).total==175 && route.joint.at(higher).gap()==25);
    assert(route.nextTraining.find(L"175/200")!=std::wstring::npos && route.sources.at(attack).picks.size()==2);
    b.units[2].guard=Individual::Guard::lock;refresh();
    assert(!StageGuide::trackSkillAsset(higher,L"属性",b,art,armor).compareParents);
    assert(b.skillRoutes.at(higher).joint.empty() && b.skillRoutes.at(higher).sources.at(attack).picks.size()==1);
    b.units[2].guard=Individual::Guard::allow;
    pins={};pins.counts[armor]=1;pins.monsterSkills[armor]={higher};refresh();
    assert(b.goalRoutes.at(armor).at(higher).joint.at(higher).total==175);
    std::cout<<"Exclusive first, 0 SP donor, unknown points, higher tier, legal pairs and wishlist budgets OK\n";
}
