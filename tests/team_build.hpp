#pragma once

static void testTeamBuild(const std::filesystem::path& root,const CLSID* png=nullptr){
    using D=TrailDesk;
    Controls u;u.offline=true;u.treeIsRoot=true;u.directory=root/L"team-build";
    assert(std::filesystem::create_directory(u.directory));
    auto& b=u.book;auto& d=u.desk;auto& p=d.picker;auto& team=p.teams;
    assert(b.load("data"));b.activeSlot=1;u.art.load("data");
    auto& a=u.art;
    auto& ctx=a.skillCtx;
    auto snap=std::make_shared<Snapshot>();u.frozen=snap;
    auto& ex=u.trailSettings();ex.manual=true;ex.breeding=true;
    auto unit=[&](uint32_t id,Species species,int party,int spare,std::vector<LearnedSkill> skills,int size=1){
        auto& v=b.units.emplace_back();
        v.uid=id;v.species=species;v.party=party;v.level=18;v.size=size;v.synced=true;
        v.unspentSp=spare;v.skills=std::move(skills);
        auto count=snap->lookup(species).owned.value_or(0);
        snap->inventory[species]={Record::recruited,count+1};
    };
    auto draw=[&](const wchar_t* file=nullptr,int width=1366,int height=810){
        Bitmap image(width,height);{Graphics g(&image);d.paint(u,g,width,height);}
        if(png && file)assert(image.Save(file,png)==Ok);
        if(p.active)for(auto& link:d.links){
            auto r=link.rect;
            assert(r.x>=0 && r.y>=0 && r.x+r.w<=width && r.y+r.h<=height && r.w>0 && r.h>0);
            assert(d.hit(r.x+r.w/2,r.y+r.h/2)==&link);
        }
    };
    auto click=[&](D::Command c,int index=0){d.invoke(u,{{},c,index,{}});};
    auto visible=[&](D::Command c){return std::any_of(d.links.begin(),d.links.end(),[&](auto& l){return l.cmd==c;});};
    auto compact=[&](const wchar_t* path=nullptr){draw(path,1024,600);};
    for(int style=0;style<4;++style)for(int tier=0;tier<4;++tier){
        auto plan=TeamBuild::preset(style,tier,a);assert(plan.valid(b,a));
        assert(plan.front()==(style==2?3:4));
        for(auto& slot:plan.slots)for(int k=0;k<3;++k){
            assert(slot.threshold(k)>0 && slot.threshold(k)<=200);
            assert(!TeamWorkshop::moveAt(a,slot,k).empty());
        }
    }
    auto build=TeamBuild::preset(0,0,a);
    auto& s=build.slots[0];assert(s.species==10006 && s.sp==3);
    unit(11,s.species,1,30,{{s.trees[0],0},{s.trees[1],170},{s.trees[2],190}});
    unit(12,10263,1,5,{{L"气息",3}});
    unit(13,10129,1,3,{{L"全体恢复",27}});
    unit(14,10004,1,0,{{L"暗之心",3}});
    unit(15,10012,2,4,{{L"ＨＰ恢复",70}});
    unit(16,10021,2,9,{{L"攻击力提升１",40}});
    unit(17,10041,2,25,{{L"攻击力提升１",36}});
    unit(18,10015,3,6,{{L"攻击力提升１",85}});
    b.units.back().reserved=true;
    unit(19,s.species,3,42,{{s.trees[0],3},{s.trees[1],200},{s.trees[2],200}},2);
    assert(!TeamBuild::preset(0,0,a).slots[0].trees[1].empty());
    auto now=TeamProgress::evaluate(build,b);
    assert(now.first==0 && now.members[0].uid==11 && !now.members[0].ready() && now.cores==1);
    assert(now.members[2].uid==15 && !now.members[2].has[0] && !now.members[2].core);
    assert(now.bodies==4 && now.skills==4 && !now.trained);
    auto order=TeamProgress::pointsPlan(s,now.members[0]);
    assert(order[0].now==3 && order[1].now==27 && order[1].later==3 && order[2].now==0);
    order=TeamProgress::pointsPlan(s,now.members[0],2);
    assert(order[2].now==10 && order[0].now==3 && order[1].now==17);
    auto duplicate=build;duplicate.slots[1].species=s.species;
    auto both=TeamProgress::evaluate(duplicate,b);
    assert(both.members[0].uid==11 && !both.members[1].uid && both.members[1].duplicate);
    duplicate.slots[1].size=2;both=TeamProgress::evaluate(duplicate,b);
    assert(both.members[0].uid==11 && both.members[1].uid==19 && !both.members[1].core);
    duplicate.slots[0].size=2;assert(duplicate.valid(b,a) && duplicate.front()==2 && duplicate.starts(1));
    for(int shape=0;shape<16;++shape){
        int frontCells=0,backCells=0;
        for(int i=0;i<4;++i)duplicate.slots[i].size=1+((shape>>i)&1);
        for(int i=0;i<4;++i)(duplicate.starts(i)?frontCells:backCells)+=duplicate.slots[i].size;
        assert(frontCells==4 && backCells<=4);
    }
    auto other=build;other.slots[1].trees[1]=other.slots[1].trees[0];assert(!other.valid(b,a));
    other=build;other.slots[1].sp+=1;assert(!other.valid(b,a));
    other=build;other.slots[1].extra[1]=201;assert(!other.valid(b,a));
    // Two distinct unlocked parents may contribute to a points evolution.
    auto pair=TeamForge::carriers(b,{},L"攻击力提升１",85,true);
    assert(pair.first==16 && pair.other==17 && pair.paid==76 && pair.gap()==9 && !pair.train());
    assert(pair.split.used[0]==5 && pair.split.used[1]==4 && !pair.split.remaining());
    assert(TeamForge::splitHint(pair).find(L"#17")!=std::wstring::npos);
    auto one=TeamForge::carriers(b,{{16,10021}},L"攻击力提升１",85,true);
    assert(one.first==17 && !one.other && one.gap()==49 && one.train());
    {
        auto stock=b;stock.findUnit(17)->species=10021;
        auto check=[&]{return TeamForge::carriers(stock,{},L"攻击力提升１",85,true);};
        stock.reserves[10021]=1;
        auto only=check();assert(only.first==16 && !only.other && only.eligible==1 && only.paid==40);
        stock.reserves[10021]=2;assert(!check().usable());
        stock.reserves.clear();stock.previousCounts[10021]=1;
        stock.previousBindings[10021]={L"攻击力提升１"};assert(check().first==17 && !check().other);
        stock.previousCounts.clear();stock.previousBindings.clear();
        stock.parentAllocations[10044][10021]=1;stock.parentIds[{10044,10021}]={16};
        assert(check().first==17 && !check().other);
        stock.skillRoutes[L"强化"].sources[L"攻击力提升１"].picks.push_back({10021,0,17,36,1,false});
        assert(!check().usable());
        stock.skillRoutes.clear();stock.parentAllocations.clear();stock.parentIds.clear();
        stock.reserves[10021]=1;stock.findUnit(18)->reserved=false;stock.findUnit(18)->skills.front().sp=30;
        auto alternate=check();assert(alternate.first==16 && alternate.other==18 && alternate.paid==70);
    }
    assert(TeamWorkshop::distance(ctx,L"攻击力提升１",L"攻击力提升４")==3);
    assert(TeamWorkshop::distance(ctx,L"全体恢复",L"超恢复ＳＰ")==1);
    assert(TeamWorkshop::distance(ctx,L"攻击力提升４",L"攻击力提升１")==100);
    TeamForge recipe;recipe.start(L"超恢复ＳＰ");recipe.refresh(b,a,{},120);
    assert(recipe.page.inputs.size()==3 && recipe.page.preferred==0 && recipe.page.inputs[0].key==L"全体恢复");
    recipe.start(L"黑暗爆炎ＳＰ");recipe.refresh(b,a,{},200);
    assert(recipe.page.inputs.size()==4);
    u.populate();u.openPage(Controls::openTreeTeam);draw();
    click(D::teamStyle,0);click(D::teamTier,0);draw(L"build/team-build.png");
    assert(team.draft==build && p.row==0 && team.part==1 && visible(D::buildPoints));
    compact(L"build/team-compact.png");
    // A single healer knowing revive cannot bring itself back. A targeted
    // group heal must be an actual immediate group action, not a passive.
    using T=TeamTactics;
    assert(!T::roleMask(a.abilities.at(L"治愈之雨"),L"治愈之雨"));
    assert(!T::roleMask(a.abilities.at(L"振奋之舞"),L"振奋之舞"));
    assert(!T::roleMask(a.abilities.at(L"里扎奥拉尔"),L"里扎奥拉尔"));
    assert(!T::roleMask(a.abilities.at(L"美加扎尔"),L"美加扎尔"));
    auto originals=b.units;
    click(D::teamMode,2);compact();auto& check=team.tactics;
    assert(!team.stage && team.testing && check.topic==T::groupHeal && check.isCovered(T::healing));
    assert(check.active() && check.active()->id==13 && check.active()->due==3 && !check.active()->later());
    assert(!check.active()->removed && check.active()->move==L"贝霍玛拉");
    assert(!check.isCovered(T::recovery));
    click(D::testRole,T::recovery);draw(L"build/team-trial.png");
    assert(check.active() && check.active()->id==15 && !check.active()->due);
    int oldRemove=check.active()->removed;
    assert(oldRemove && !(oldRemove&T::bit(2)));
    for(int j=0;j<4;++j)if(oldRemove&T::bit(j)){click(D::testLock,j);compact();}
    assert(!check.locks.empty() && check.active() && !(check.active()->removed&oldRemove));
    click(D::testUse,1);compact();assert(team.stage && team.draft!=build && b.units==originals && !u.journey.saved);
    for(int i=0;i<4;++i)assert(team.draft.slots[i].trees==build.slots[i].trees);
    click(D::buildUndo);compact();assert(team.draft==build);
    click(D::teamMode,2);compact();
    for(int j=0;j<4;++j)if(!check.locks.contains(check.main[j].id)){click(D::testLock,j);compact();}
    assert(!check.active());click(D::testLock,-1);compact();assert(check.active());
    b.findUnit(15)->size=2;p.invalidate();compact();
    assert(check.active() && check.active()->cells==4 && check.active()->lineup.size()==3);
    b.units=originals;p.invalidate();compact();click(D::teamMode,1);compact();
    click(D::buildPoints,0);compact(L"build/team-points.png");click(D::buildPoints,2);draw();
    click(D::back);compact();assert(team.spend==-1 && p.active);
    click(D::buildGrowth,4);compact(L"build/team-growth.png");assert(team.growth==1);
    click(D::buildApply,0);compact();
    assert(team.draft.slots[0].species==10132 && team.draft.slots[0].trees==s.trees && team.draft.slots[1]==build.slots[1]);
    click(D::buildUndo);compact();assert(team.draft==build);
    click(D::buildRow,0);click(D::buildPart,0);click(D::buildSize);compact();assert(team.progress.members[0].uid==19);
    click(D::buildRow,1);click(D::buildSize);compact();assert(team.draft.slots[1].size==2 && team.draft.front()==2);
    click(D::buildUndo);compact();assert(team.draft.slots[1].size==1);
    click(D::buildUndo);compact();assert(team.draft==build);
    click(D::buildEdit,0);compact(L"build/team-bodies.png");
    click(D::buildFilter,1);compact();assert(team.ranking==1 && team.choices.size()==b.entries.size());
    for(int i=1;i<int(team.choices.size());++i){
        auto id=team.choices[i].id,prev=team.choices[i-1].id;
        assert(a.profiles.at(prev).cap[2]>=a.profiles.at(id).cap[2]);
    }
    click(D::buildFilter,4);compact();
    for(auto& option:team.choices)assert(option.owned);
    assert(TeamWorkshop::compare(a,10132,10029).find(L"攻击 -50")!=std::wstring::npos);
    click(D::buildFilter,0);
    assert(team.draft.slots[p.row].size==1);
    team.query=L"火之破防大";team.catalogue(u,p.row);
    assert(team.choices.size()==24 && std::none_of(team.choices.begin(),team.choices.end(),[](auto& o){return o.id==10263;}));
    team.query=L"2次行动";team.catalogue(u,p.row);assert(team.choices.empty());
    team.query=L"微笑蜥蜴";team.catalogue(u,p.row);compact();
    assert(!team.choices.empty() && team.choices[0].id==10263);click(D::buildEdit,-1);
    click(D::buildRow,0);click(D::buildEdit,1);
    click(D::buildFilter,3);compact();
    assert(!team.choices.empty());
    for(auto& option:team.choices){
        auto step=std::find_if(a.talentInfo.at(option.key).steps.begin(),a.talentInfo.at(option.key).steps.end(),[&](auto& v){return v.sp==option.sp;});
        assert(step!=a.talentInfo.at(option.key).steps.end() && a.abilities.at(step->effect).tags.contains(L"回血"));
    }
    team.query=L"贝霍玛拉";team.catalogue(u,p.row);compact(L"build/team-search.png");
    assert(!team.choices.empty() && team.choices.front().sp>0);click(D::buildSelect,0);compact();
    assert(team.draft.slots[0].move==L"贝霍玛拉" && team.draft.valid(b,a));
    click(D::buildEdit,4);draw();assert(!team.choices.empty());click(D::buildSelect,0);compact();
    assert(team.draft.valid(b,a) && team.draft.slots[0].sp==team.choices.front().sp);
    click(D::buildCommit);compact();auto custom=team.draft;
    assert(u.journey.saved==custom && u.pins.counts.empty() && u.pins.monsterSkills.empty());
    TeamJourney same;
    same.load(b,a,u.directory);assert(same.saved==custom && !same.bad && !same.canUndo);
    click(D::buildEditing,0);compact();
    auto competing=same;
    assert(competing.commit(b,a,u.directory,build));
    u.refreshTeamFile(100,true);
    assert(u.journey.saved==build && team.draft==build && !u.journey.canUndo);
    team.editing=true;
    assert(!same.commit(b,a,u.directory,custom) && same.saved==build);
    assert(competing.commit(b,a,u.directory,custom));
    u.refreshTeamFile(1200);
    assert(u.journey.saved==custom && team.draft==build && team.editing);
    team.editing=false;team.use(custom);
    {std::ofstream broken(competing.file);broken<<"incomplete";}
    u.refreshTeamFile(2400);
    assert(u.journey.bad && u.journey.saved==custom && !u.journey.commit(b,a,u.directory,build));
    assert(TeamBuild::write(competing.file,custom));
    u.refreshTeamFile(3500);assert(!u.journey.bad && u.journey.saved==custom);
    assert(competing.commit(b,a,u.directory,std::nullopt));u.refreshTeamFile(4700);
    assert(!u.journey.saved && !u.journey.previousStock && u.journey.bodies.empty());
    assert(competing.commit(b,a,u.directory,custom));u.refreshTeamFile(5900);
    assert(u.journey.saved==custom);
    auto nextSave=b;nextSave.activeSlot=2;same.load(nextSave,a,u.directory);assert(!same.saved && !same.bad);
    assert(!same.commit(b,a,u.directory,custom));
    click(D::teamTier,3);draw();assert(u.journey.saved==custom);
    click(D::buildSupply);draw(L"build/team-materials.png");compact();
    assert(team.shopping && team.supplies.first>=0 && team.supplies.precursors>0 && visible(D::supplyItem));
    std::map<uint32_t,int> used;
    for(int i=0;i<4;++i)for(auto& task:team.supplies.rows[i])if(task.supplied()){
        if(task.source.onBody){assert(team.progress.members[i].uid==task.source.first);continue;}
        auto [pos,fresh]=used.emplace(task.source.first,i);
        assert(fresh || (pos->second==i && task.state==TeamMaterials::Task::donor));
        if(task.source.other)assert(used.emplace(task.source.other,i).second);
        assert(!b.findUnit(task.source.first)->locked());
    }
    click(D::supplyItem,team.supplies.first);compact();assert(team.forge.active());
    click(D::forgeBack,1);compact();assert(team.shopping);click(D::back);compact();assert(!team.shopping);
    click(D::buildRow,2);click(D::buildPart,1);click(D::buildSource);compact(L"build/team-forge.png");
    assert(team.forge.active() && team.forge.page.key==L"超恢复ＳＰ");
    click(D::forgePick,0);compact();assert(team.forge.path.size()==2 && !team.forge.page.owners.empty());
    click(D::forgePick,0);draw();assert(!p.active && d.proposal && !u.itinerary.nodes.empty());
    assert(u.itinerary.team.carrier && !TrailWork::goal(a,u.itinerary).sp);
    auto savedIngredient=u.directory/L"ingredient.txt";
    Trail copy;assert(u.itinerary.save(savedIngredient) && copy.load(savedIngredient,b) && copy.team==u.itinerary.team);
    click(D::back);compact();assert(p.active && team.forge.path.size()==2);
    click(D::forgeBack);compact();assert(team.forge.path.size()==1);
    click(D::forgeBack,1);click(D::buildCommit);compact();assert(u.journey.saved!=custom);
    click(D::buildCommit,2);compact();assert(team.draft==custom && u.journey.saved==custom);
    click(D::teamTier,0);compact();click(D::buildCommit);compact();
    assert(*u.journey.saved==build && u.journey.event.empty());
    click(D::buildRow,1);click(D::buildPart,2);compact();click(D::buildRoute,2);draw();
    auto& t=u.itinerary;assert(t.team.size==1 && t.team.keep.contains(11) && t.team.keep.size()==3);
    assert(t.nodes[0].keep.size()==2 && t.nodes[0].keep[0]==L"气息" && t.nodes[0].keep[1]==L"敏捷提升２");
    assert(!b.findUnit(11)->reserved && u.pins.monsterSkills.empty() && !u.trailFixed);
    Trail saved;auto route=u.directory/L"team-test-route.txt";
    assert(t.save(route) && saved.load(route,b) && saved.team==t.team);
    click(D::redo);draw();assert(t.team==saved.team && t.aim==saved.aim && d.picker.returnable);
    click(D::back);compact();assert(p.active && p.row==1);
    click(D::buildRow,0);click(D::buildRoute,0);draw();
    auto state=t.check(b,*snap,u.pins,u.trailAccess(),&ctx);
    assert(state[0].ready && state[0].uid==11);
    auto guard=t;guard.team.keep[11]=s.species;
    state=guard.check(b,*snap,u.pins,u.trailAccess(),&ctx);assert(!state[0].ready && !state[0].uid);
    assert(guard.save(route) && saved.load(route,b) && saved.team==guard.team);
    d.material(u,{{},D::pickUnit,19,{}},0);assert(!d.pendingEdit && d.message.find(L"体型")!=std::wstring::npos);
    auto access=u.trailAccess();access.estimated=false;access.places[10006]=L"测试地点";
    Trail random;
    std::wstring key=L"攻击力提升１";
    random.buildTeam(b,*snap,u.pins,ctx,access,10006,{key},{0,{},true},false);
    random.aim={Trail::complete,{key},key,{},0};
    assert(random.nodes.size()==1 && random.nodes[0].keep.front()==key && !TrailWork::goal(a,random).sp);
    auto checkRandom=[&]{return random.check(b,*snap,u.pins,access,&ctx).front();};
    assert(!checkRandom().ready && checkRandom().tryWild);
    b.findUnit(19)->skills[1]={key,0};
    assert(checkRandom().ready && checkRandom().uid==19);
    b.reserves[s.species]=2;assert(!checkRandom().ready);b.reserves.clear();
    b.parentIds[{s.species,s.species}]={19};assert(!checkRandom().ready);b.parentIds.clear();
    random.team.keep[19]=s.species;assert(!checkRandom().ready);
    b.findUnit(19)->skills[1]={s.trees[1],200};
    click(D::back);compact();assert(p.active && p.row==0 && team.stage);
    // A synced milestone is shown once. Changing a profile starts a new baseline.
    b.findUnit(11)->skills[0].sp=3;++b.revision;
    u.journey.observe(b,a,100);
    assert(!u.journey.event.empty() && u.journey.until==7100 && u.journey.previousStock->members[0].ready());
    ++b.revision;u.journey.observe(b,a,300);assert(u.journey.until==7100);
    b.findUnit(11)->skills[1].sp=200;b.findUnit(11)->skills[2].sp=200;++b.revision;
    u.journey.observe(b,a,500);assert(u.journey.until==7500 && u.journey.previousStock->trained==1);
    b.findUnit(11)->skills[0].sp=0;b.findUnit(11)->unspentSp=1;++b.revision;
    p.invalidate();draw();click(D::buildRow,0);click(D::buildPart,1);compact();
    assert(team.progress.members[0].uid==11 && team.progress.members[0].paid[0]==0 && team.progress.members[0].spare==1);
    assert(team.part==1 && p.row==0 && team.draft==build);assert(visible(D::buildQueue));
    click(D::buildQueue);assert(u.trainer.manualTrainees.size()==1 && u.trainer.manualTrainees[0].uid==11);
    click(D::buildQueue);assert(u.trainer.manualTrainees.size()==1);
    assert(same.file!=u.journey.file);
    u.refreshWorkshop=[&](){u.stockStamp=L"测试快照";b.findUnit(11)->unspentSp=82;return true;};
    click(D::refreshTeam);compact();
    assert(visible(D::refreshTeam) && team.progress.members[0].spare==82);
    {std::ofstream bad(same.file);bad<<"DQM4-TEAM-1 1\n0 1\n0";}
    TeamJourney corrupt;corrupt.load(nextSave,a,u.directory);
    assert(corrupt.bad && !corrupt.saved && !corrupt.commit(nextSave,a,u.directory,build));
    assert(!TeamBuild::write(u.directory/L"missing"/L"x",build));
    u.journey.load(nextSave,a,u.directory);assert(u.journey.event.empty() && !u.journey.previousStock);
    for(const auto& f:std::filesystem::directory_iterator(u.directory)){
        assert(f.is_regular_file());std::filesystem::remove(f.path());
    }
    std::filesystem::remove(u.directory);
    std::cout<<"Team targets, UID assignment, skill recipes, stage growth, point budget, practice swaps, training and profile isolation OK\n";
}
