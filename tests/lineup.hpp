#pragma once
static void testLineup(const std::filesystem::path& root,const CLSID* png=nullptr){
    using L=LineupPage;using D=TrailDesk;
    Controls u;u.directory=root/L"lineup";u.offline=u.treeIsRoot=true;
    assert(std::filesystem::create_directory(u.directory));
    auto& b=u.book;auto& d=u.desk;auto& page=d.lineup;
    assert(b.load("data"));b.activeSlot=1;u.art.load("data");
    auto snap=std::make_shared<Snapshot>();u.frozen=snap;
    for(auto& [id,e]:b.entries)snap->inventory[id]={Record::seen,0};
    auto add=[&](uint32_t id,Species species,int size,int party,std::vector<LearnedSkill> skills,int level=30){
        Individual v;
        v.synced=true;v.uid=id;v.species=species;v.size=size;v.party=party;v.level=level;
        v.skills=std::move(skills);v.unspentSp=12;v.plus=10;
        b.units.push_back(v);auto& item=snap->inventory[species];item.record=Record::recruited;++*item.owned;
    };
    auto consume=[&](uint32_t id){
        --*snap->inventory[b.findUnit(id)->species].owned;
        std::erase_if(b.units,[&](auto& v){return v.uid==id;});
    };
    auto sync=[&](){b.applyPartyPolicy();b.dirty=true;u.populate();};
    const std::wstring breath=L"吐息至尊",speed=L"敏捷提升２",sword=L"剑术",cure=L"全体恢复";
    add(10,10263,2,1,{{breath,140},{speed,50}});
    add(11,10132,1,1,{{sword,70}});
    add(12,10012,1,1,{{cure,20}});
    add(13,10445,1,3,{{L"火之心",30}});
    add(14,10448,1,3,{{L"魔术",30}},7);
    add(15,10208,1,3,{{L"领袖",10}});
    add(16,10004,1,3,{{L"炽焰",30}});
    sync();u.trailSettings().manual=u.trailSettings().breeding=true;
    auto draw=[&](const wchar_t* path=nullptr,int w=1024,int h=600){
        Bitmap image(w,h);{Graphics g(&image);d.paint(u,g,w,h);}
        if(png && path)assert(image.Save(path,png)==Ok);
        for(auto& link:d.links)if(link.cmd==D::journal){
            auto r=link.rect;
            assert(r.x>=0 && r.y>=0 && r.w>0 && r.h>0 && r.x+r.w<=w && r.y+r.h<=h);
            assert(d.hit(r.x+r.w/2,r.y+r.h/2)==&link);
        }
    };
    auto click=[&](int action){
        auto hit=std::find_if(d.links.begin(),d.links.end(),[&](auto& link){return link.cmd==D::journal && link.index==action;});
        assert(hit!=d.links.end());
        d.invoke(u,*hit);draw();
    };
    u.openPage(u.openLineup);draw(L"build/lineup-start.png",1180,698);
    click(L::openLive);click(L::back);assert(page.rows.empty());
    click(L::change);assert(page.page==L::roster);
    page.query=L"吐息至尊";draw();assert(!page.shown.empty());
    click(L::back);click(L::back);assert(page.rows.empty());
    click(L::loadParty);
    assert(page.rows.size()==3 && page.cells(page.rows)==4 && b.findUnit(10)->locked());
    assert(page.rows[0].role==L::clear && page.rows[1].role==L::strike && page.rows[2].role==L::heal);
    assert(page.rows[0].who.uid==10 && b.planningKeep(10263)==1);
    b.findUnit(10)->party=3;b.findUnit(13)->party=1;b.findUnit(14)->party=1;
    sync();draw(L"build/lineup-live.png",1230,740);
    assert(page.rows[0].who.uid==10 && b.findUnit(10)->locked());
    auto flame=[&](int kind){
        auto& offers=page.offers[0];
        return std::find_if(offers.begin(),offers.end(),[&](auto& o){return o.plan.id==10320 && o.plan.kind==kind;});
    };
    assert(flame(L::prepare)!=page.offers[0].end() && flame(L::prepare)->partyMaterial);
    // An external source for the same talent can spare the entire main unit.
    b.findUnit(13)->skills.push_back({breath,75});sync();draw();
    auto spare=flame(L::independent);
    assert(spare!=page.offers[0].end() && spare->inherit==37 && !spare->plan.spends() && spare->consent());
    click(L::choose);click(L::allOffers);page.query=L"火焰怪";draw();
    assert(page.total==2);click(L::category+3);click(L::pick);
    assert(page.offers[0][page.option].plan.id==10320);
    bool spends=page.offers[0][page.option].plan.spends();
    click(L::compareOther);
    assert(page.offers[0][page.option].plan.id==10320 && page.offers[0][page.option].plan.spends()!=spends);
    click(L::savePlan);assert(page.page==L::confirm && !page.jobs());
    click(L::back);click(L::back);
    b.findUnit(13)->skills.pop_back();sync();draw();
    click(L::openLive);click(L::partyGuard);assert(d.partyPanel);
    d.invoke(u,{{},D::cancelParty,0,{}});draw();assert(!d.partyPanel && page.page==L::live);
    click(L::back);
    for(int key:{L::dex,L::bag,L::fieldMenu,L::training}){
        click(key);assert(u.progressOrigin && !u.trailView);
        if(key==L::training)assert(u.trainingView);
        u.act(u.trailHome);draw();assert(page.visible && u.trailView && !u.progressOrigin);
    }
    b.findUnit(13)->party=b.findUnit(14)->party=3;sync();draw();
    assert(page.offers[2].front().plan.move==L"贝霍玛拉");
    click(L::choose+2);click(L::savePlan);assert(page.jobs()==1);
    assert(!page.step(u,2).result);
    b.findUnit(12)->skills[0].sp=30;sync();draw();
    click(L::reviewMember+2);click(L::confirmMember);assert(page.jobs()==0);
    click(L::choose);click(L::lock+2);
    for(auto& a:page.offers[0])assert(a.plan.kind==L::study);
    click(L::lock+1);assert(page.rows[0].style==L"吐息");
    for(auto& a:page.offers[0])assert(u.art.abilities.at(a.plan.move).kind==L"吐息");
    click(L::lock);
    auto choose=[&](int i,Species target,int kind){
        auto& options=page.offers[i];
        auto it=std::find_if(options.begin(),options.end(),[&](auto& o){return o.plan.id==target && o.plan.kind==kind;});
        assert(it!=options.end());
        if(page.option!=int(it-options.begin())){
            click(L::allOffers);page.query=b.name(target);draw();
            auto pos=std::find(page.choices.begin(),page.choices.end(),int(it-options.begin()));
            assert(pos!=page.choices.end());
            click(L::pick+int(pos-page.choices.begin()));
        }
        assert(options[page.option].plan.id==target);
    };
    choose(0,10320,L::prepare);
    assert(page.offers[0][page.option].inherit==70);
    draw(L"build/lineup-compare.png",1220,710);draw(L"build/lineup-small.png");
    click(L::savePlan);assert(!page.jobs());click(L::approve);
    assert(page.jobs()==1 && page.rows[0].plan.keep.size()==2 && b.findUnit(13)->locked());
    auto step=page.step(u,0);
    assert(step.tree.nodes.size()==5 && step.tree.nodes[4].preferred==10 && step.tree.nodes[0].practice());
    assert(step.work.trainable.contains(14));
    click(L::train);
    assert(!page.visible && !u.trainer.manualTrainees.empty() && u.trainer.manualTrainees[0].uid==14);
    d.invoke(u,{{},D::returnResults,0,{}});draw();
    assert(page.visible && page.page==L::plans);
    auto routeFile=u.directory/L"saved-route.txt";
    Trail pinned;
    assert(step.tree.save(routeFile) && pinned.load(routeFile,b) && pinned.nodes[4].succession());
    click(L::home);click(L::choose+1);choose(1,10029,L::direct);click(L::savePlan);click(L::approve);
    assert(page.jobs()==2 && page.rows[1].plan.a.uid==15);
    draw(L"build/lineup-plans.png",1220,710);
    auto first=page.step(u,1);
    auto check=first.tree.check(b,*snap,u.pins,u.trailAccess(),&u.art.skillCtx);
    assert(check[1].uid==11 && check[2].uid==15 && check[0].materials);
    b.findUnit(11)->reserved=true;
    assert(!first.tree.check(b,*snap,u.pins,u.trailAccess(),&u.art.skillCtx)[1].ready);
    b.findUnit(11)->reserved=false;
    auto other=first.tree;other.nodes[1].note=L"选用主力个体";
    assert(!other.check(b,*snap,u.pins,u.trailAccess(),&u.art.skillCtx)[1].ready);
    click(L::openRoute);assert(!page.visible && !d.picker.active && d.picker.returnable);
    d.invoke(u,{{},D::returnResults,0,{}});draw();assert(page.visible && page.page==L::plans);
    auto remembered=page.rows;
    b.activeSlot=2;u.syncTrail();assert(page.rows.empty() && !b.findUnit(10)->locked());
    b.activeSlot=1;u.syncTrail();sync();u.openPage(u.openPlans);draw();
    assert(page.rows==remembered && b.findUnit(10)->locked());
    consume(13);consume(14);add(31,10320,2,3,{{L"玩火",0}},10);sync();
    auto second=page.step(u,0);
    auto after=second.tree.check(b,*snap,u.pins,u.trailAccess(),&u.art.skillCtx);
    assert(after[1].uid==31 && after[4].uid==10 && after[0].materials && !second.result);
    consume(10);consume(31);add(32,10320,2,3,{{breath,70},{speed,25}},1);
    sync();draw();assert(!page.step(u,0).result && page.rows[0].who.uid==10 && b.findUnit(32)->locked());
    b.findUnit(32)->skills[0].sp=160;sync();draw();
    assert(!page.step(u,0).result && page.step(u,0).work.trainable.at(32).value==20);
    b.findUnit(32)->level=20;sync();draw();
    assert(page.step(u,0).result);
    click(L::reviewMember);click(L::confirmMember);assert(page.rows[0].who.uid==32 && b.findUnit(32)->locked());
    click(L::tasks);click(L::stop+1);click(L::clearPlan);
    assert(!page.jobs() && !b.findUnit(15)->locked() && b.findUnit(11)->locked());
    // Rehearse an S party with no partner yet. The last generation must
    // still use the main UID, and only after a separate confirmation.
    consume(32);consume(15);add(33,10263,1,1,{{breath,100}});
    b.findUnit(11)->skills[0].sp=20;b.findUnit(11)->unspentSp=72;
    sync();draw();click(L::home);click(L::edit);click(L::loadParty);click(L::loadParty);
    auto lizard=int(std::find_if(page.rows.begin(),page.rows.end(),[](auto& v){return v.who.uid==33;})-page.rows.begin());
    auto hunter=int(std::find_if(page.rows.begin(),page.rows.end(),[](auto& v){return v.who.uid==11;})-page.rows.begin());
    assert(page.offers[hunter][0].plan.move==L"隼斩");
    click(L::choose+lizard);click(L::allOffers);click(L::category+4);page.query=L"烈焰怪";draw();
    assert(page.total==1);draw(L"build/lineup-search.png",1180,700);click(L::pick);
    auto& later=page.offers[lizard][page.option];
    assert(later.plan.kind==L::seekBody && later.inherit==50);
    draw(L"build/lineup-later.png",1150,690);
    click(L::savePlan);click(L::approve);
    auto future=page.step(u,lizard);
    assert(future.tree.nodes.size()>=3 && future.tree.nodes[0].practice() && future.tree.nodes.back().preferred==33);
    assert(future.tree.nodes[1].id==10320 && future.tree.nodes[1].parent==0 && !future.result);
    assert(future.tree.save(routeFile) && pinned.load(routeFile,b));
    click(L::home);click(L::choose+hunter);click(L::allOffers);page.query=L"杀戮机器";draw();
    assert(page.total>0);click(L::pick);choose(hunter,10029,L::seekMate);
    click(L::savePlan);click(L::approve);
    auto futureHunt=page.step(u,hunter);
    assert(futureHunt.tree.nodes[1].id==10208 && futureHunt.tree.nodes.back().preferred==11);
    add(34,10208,1,3,{{L"领袖",10}});sync();draw();
    auto ready=page.step(u,hunter);auto matched=ready.tree.check(b,*snap,u.pins,u.trailAccess(),&u.art.skillCtx);
    assert(matched[1].uid==34 && matched.back().uid==11 && matched[0].materials);
    click(L::stop+hunter);click(L::clearPlan);click(L::stop+lizard);click(L::clearPlan);
    click(L::home);click(L::edit);click(L::change);draw();click(L::back);
    Lineup peer;assert(peer.sync(b,u.art,u.directory) && peer.rows==page.rows);
    auto copy=page.rows;
    copy[0].role=Lineup::assist;
    assert(page.commit(b,u.art,u.directory,copy));
    assert(!peer.commit(b,u.art,u.directory,{}) && peer.rows==page.rows);
    auto saved=page.rows;
    std::ofstream(page.file)<<"bad";
    assert(page.sync(b,u.art,u.directory,true) && page.bad && page.rows==saved);
    assert(!page.commit(b,u.art,u.directory,{}));
    std::filesystem::remove_all(u.directory);
    std::cout<<"Lineup: main and temporary party, protection, alternatives, inheritance, training, confirmation, saves and stale edits OK\n";
}
