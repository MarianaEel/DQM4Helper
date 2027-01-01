#pragma once

// A finished intermediate is progress. A remembered recipe for that
// intermediate should only be needed again when the stock copy is gone.
static void testTeamUpgrade(const CLSID* png=nullptr){
    using D=TrailDesk;
    Controls u;u.offline=u.trailView=u.treeIsRoot=true;
    auto& b=u.book;auto& t=u.itinerary;auto& d=u.desk;
    assert(b.load("data"));b.activeSlot=1;u.art.load("data");auto& ctx=u.art.skillCtx;
    auto snap=std::make_shared<Snapshot>();u.frozen=snap;
    auto& ex=u.trailSettings();ex.manual=ex.breeding=true;
    for(auto& [id,e]:b.entries)snap->inventory[id]={Record::seen,0};
    constexpr Species hunter=10132,killer=10029,armor=10208,proto=10271;
    const std::wstring sword=L"剑术",atk=L"攻击力提升３",hp=L"ＨＰ提升３";
    const std::vector<std::wstring> skills{sword,atk,hp};
    auto& p=u.pins;p.counts[killer]=1;p.monsterSkills[killer]=skills;
    auto add=[&](Species species,uint32_t uid,int party,std::vector<LearnedSkill> trees){
        auto& v=b.units.emplace_back();
        v.species=species;v.uid=uid;v.synced=true;v.party=party;v.level=16;v.size=1;
        v.skills=std::move(trees);v.unspentSp=54;
        auto& held=snap->inventory[species];held.record=Record::recruited;held.owned=held.owned.value_or(0)+1;
    };
    add(hunter,77,1,{{sword,20},{atk,100},{L"ＨＰ提升１",12}});
    b.chosen[hunter]=0;
    auto build=[&](){
        b.dirty=true;b.refresh(*snap,p,&ctx);
        t.build(b,*snap,p,ctx,u.trailAccess(),killer);
        return t.check(b,*snap,p,u.trailAccess(),&ctx);
    };
    TeamJourney journey;
    journey.saved=TeamBuild::preset(0,2,u.art);
    b.findUnit(77)->guard=Individual::Guard::lock;build();journey.observe(b,u.art,100);
    b.findUnit(77)->guard=Individual::Guard::standard;
    auto check=[&](){
        auto st=build();
        assert(t.nodes.size()>=3 && t.nodes[1].id==hunter && t.nodes[t.nodes[1].end].id==armor);
        assert(st[1].ready && st[1].uid==77 && !st[1].candidate);
        assert(st[0].inputs.at(atk).front().first==1 && st[0].inputs.at(atk).front().second==atk);
        assert(st[0].inputs.at(sword).front().first==1 && !st[0].unresolved.contains(atk));
        assert(!b.plan.missing.contains(hunter) && b.goalRoutes.at(killer).at(atk).sources.at(atk).picks.front().uid==77);
        assert(b.plan.actions.back().result==killer && b.plan.actions.back().uid[0]==77);
        TeamWorkshop preview;preview.use(TeamBuild::preset(0,2,u.art));preview.refreshBuild(b,u.art);
        auto& supply=preview.supplies;
        assert(preview.draft.slots[0].species==killer);
        assert(supply.first==0);
        for(int j:{0,1}){
            auto& task=supply.rows[0][j];
            assert(task.state==TeamMaterials::Task::donor && task.source.first==77);
            preview.part=j+1;preview.forge.start(task.source.key);preview.refreshForge(b,u.art,0);
            assert(preview.forge.page.current.first==77 && preview.forge.page.current.usable());
        }
        assert(supply.directRows.at(77)==0);
        for(int r=1;r<4;++r)for(auto& task:supply.rows[r])if(task.supplied())assert(task.source.first!=77 && task.source.other!=77);
        assert(std::none_of(t.nodes.begin(),t.nodes.end(),[](const auto& n){return n.id==10271;}));
        assert(b.chosen.at(hunter)==0 && !b.chosen.contains(killer));
    };
    const auto stock=b.units;
    check();assert(b.units==stock && b.findUnit(77)->needsConsent());
    journey.observe(b,u.art,200);
    assert(journey.event.find(atk)!=std::wstring::npos && journey.event.find(sword)!=std::wstring::npos);
    for(auto& [id,label]:journey.ingredients)assert(label.find(L"攻击力提升１")==std::wstring::npos);
    b.findUnit(77)->guard=Individual::Guard::allow;check();
    auto draw=[&](int w,int h,const wchar_t* file){
        d.resetView=true;d.checks.clear();
        Bitmap canvas(w,h);{Graphics g(&canvas);d.paint(u,g,w,h);}
        if(png)assert(canvas.Save(file,png)==Ok);
    };
    if(t.nodes.size()>4)t.focus=4;
    draw(1366,810,L"build/upgrade-path.png");
    draw(1024,600,L"build/upgrade-small.png");
    auto parents=TrailWork::parents(b,t,d.checks);
    assert(parents[0].node==1 && parents[0].name.find(L"#77")!=std::wstring::npos);
    assert(parents[0].transfer.find(atk)!=std::wstring::npos && parents[0].transfer.find(L"ＨＰ提升１")==std::wstring::npos);
    const auto sent=TrailWork::handoffs(t,d.checks,1,b.findUnit(77));
    assert(sent.size()==2 && sent[0].label()==sword && sent[1].label()==atk);
    for(auto& parent:parents){
        auto link=std::find_if(d.links.begin(),d.links.end(),[&](auto& l){
            return l.cmd==D::locate && l.index==parent.node && l.rect.y>106 && l.rect.y<d.view.y;
        });
        assert(link!=d.links.end());
        auto pos=link->rect;
        assert(d.hit(pos.x+pos.w/2,pos.y+pos.h/2)==&*link);
        auto click=*link;d.invoke(u,click);
        assert(t.focus==parent.node);
        draw(1366,810,parent.node==1?L"build/upgrade-inherit.png":L"build/upgrade-other.png");
    }
    {
        TeamWorkshop plan;plan.use(*journey.saved);plan.refreshBuild(b,u.art);
        plan.open(u,0,2);
        const auto& keep=u.itinerary.nodes[0].keep;
        assert(keep.size()==2 && keep[0]==sword && keep[1]==atk);
        plan.open(u,0,4);
        assert(u.itinerary.nodes[0].keep==skills && u.itinerary.nodes[1].id==hunter);
        assert(plan.draft.slots[3].species==killer);
        plan.open(u,3,4);
        assert(u.itinerary.team.keep.contains(77));
        for(auto& st:u.itinerary.check(b,*snap,p,u.trailAccess(),&ctx))assert(st.source()!=77);
    }
    // Even a body-only preview should show the immediate upgrade path.
    p.monsterSkills.erase(killer);auto noSkills=build();
    assert(t.nodes[1].id==hunter && noSkills[1].uid==77);
    // A direct recipe choice on the *result* still wins.
    p.monsterSkills[killer]=skills;b.chosen[killer]=1;build();
    assert(t.nodes[1].id==proto && t.nodes[t.nodes[1].end].id==proto);
    b.chosen.erase(killer);
    auto absent=[&](){
        auto state=build();
        for(const auto& st:state)assert(st.source()!=77);
        for(const auto& step:b.plan.actions)for(auto id:step.uid)assert(id!=77);
    };
    b.findUnit(77)->guard=Individual::Guard::lock;absent();
    b.findUnit(77)->guard=Individual::Guard::standard;b.reserves[hunter]=1;absent();
    b.reserves.clear();b.findUnit(77)->reserved=true;absent();
    b.findUnit(77)->reserved=false;
    add(armor,78,3,{{L"ＨＰ提升２",200}});
    auto ready=build();
    assert(ready[1].uid==77 && ready[2].uid==78 && ready[0].materials);
    assert(ready[0].inputs.at(atk).front().second==atk && ready[0].inputs.at(hp).front().second==L"ＨＰ提升２");
    auto evolution=TrailWork::handoffs(t,ready,2,b.findUnit(78));
    assert(evolution.size()==1 && evolution.front().label()==L"ＨＰ提升２ → ３");
    // A numeric reserve is a floor across the whole plan. It may be
    // satisfied by another copy, which must not become a second donor.
    add(hunter,79,3,{{atk,11}});
    b.reserves[hunter]=1;b.chosen[killer]=0;
    auto minimum=build();
    assert(minimum[1].uid==77 && b.plan.upgrades.contains(77) && b.plan.used.at(hunter)==2);
    assert(!b.parentAllocations[killer].contains(hunter));
    assert(TeamStock(b,{}).free(*b.findUnit(79))==0);
    b.findUnit(79)->party=1;p.counts[killer]=2;
    build();assert(b.plan.upgrades.size()==1 && b.plan.upgrades.contains(77));
    TeamWorkshop two;two.use(*journey.saved);two.refreshBuild(b,u.art);
    assert(two.supplies.directRows.contains(77) && !two.supplies.directRows.contains(79));
    // The same limit applies within a repeated-ingredient recipe.
    add(proto,80,1,{{atk,100}});add(proto,81,1,{{atk,10}});
    p.counts[killer]=1;b.chosen[killer]=1;b.reserves[proto]=1;
    auto one=build();
    assert(b.plan.upgrades.size()==1 && b.plan.upgrades.contains(80));
    assert(std::count_if(one.begin(),one.end(),[](auto& r){return r.uid==80 || r.uid==81;})==1);
    std::cout<<"Active parent upgrade, skill continuity, prior recipe, explicit locks and body-only route OK\n";
}
