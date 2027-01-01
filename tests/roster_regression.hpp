#pragma once

static void testRosterRegression(){
    const auto dir=std::filesystem::temp_directory_path()/(L"dqm4-roster-"+std::to_wstring(GetCurrentProcessId()));
    assert(std::filesystem::create_directory(dir));
    Book b;Profiles art;BuildAdvisor advisor;field::Pins pins;
    constexpr Species slime=10001,hunter=10132;
    b.entries[slime].label="Slime";b.entries[hunter].label="Hunter";
    b.activeSlot=1;
    Individual unit;unit.synced=true;unit.uid=1;unit.species=slime;unit.party=3;unit.size=1;unit.level=5;
    b.units={unit};
    auto manual=b.addUnit(hunter);
    assert(manual && manual!=1 && b.findUnit(manual)->species==hunter);
    b.setUnitReserved(*b.findUnit(manual),true);
    assert(b.saveReserves(dir) && b.loadReserves(dir));
    b.mergeSnapshot({unit});
    assert(b.units.size()==2 && b.findUnit(manual)->reserved && !b.findUnit(1)->reserved);
    auto collision=unit;collision.uid=manual;
    b.mergeSnapshot({unit,collision});
    auto records=b.unitsOf(hunter);
    assert(records.size()==1 && records.front()->reserved && records.front()->uid!=manual);
    assert(b.findUnit(manual)->synced && !b.findUnit(manual)->reserved);
    b.mergeSnapshot({unit,collision});assert(b.units.size()==3);
    // Going live must hide manual units, but saving a live reserve must
    // leave them intact for the next offline session.
    b.activeSlot=0;b.autoSaveHash=77;
    assert(b.saveReserves(dir) && b.loadReserves(dir));
    auto frame=std::make_unique<ranch::Frame>();
    frame->save.valid=1;frame->save.saveHash=77;
    strcpy_s(frame->save.slotName,"one");strcpy_s(frame->save.protagonist,"player");
    frame->count=1;frame->units[0]={1,3,3,1,5,0,0,{-1,-1,-1},{-1,-1,-1},""};
    b.aliases[3]=slime;bool failed=false;
    assert(b.syncLive(dir,*frame,failed) && !failed && b.liveRanch && b.units.size()==1);
    b.setUnitReserved(b.units[0],true);
    assert(b.saveReserves(dir) && b.loadReserves(dir));b.mergeSnapshot({unit});
    assert(b.unitsOf(hunter).size()==1 && b.unitsOf(hunter).front()->reserved && b.findUnit(1)->reserved);
    std::filesystem::remove(b.currentProfilePath(dir));
    b.activeSlot=1;b.autoSaveHash=0;
    b.reservedUnitKeys.clear();b.units.clear();
    for(uint32_t i=1;i<=66;++i){unit.uid=i;unit.level=i==1?80:5;b.units.push_back(unit);}
    TrainingPlanner tr;tr.sync(advisor,b,art,pins,dir);
    for(int i=1;i<=65;++i)tr.addOrUpdateTrainee(b.units[i],art);
    assert(tr.manualTrainees.size()==64 && tr.full && !tr.error);
    tr.addSpTrainee(b.units[65],L"树",50,L"测试");
    assert(tr.manualTrainees.size()==64 && tr.full);
    TrainingSlot extra;extra.trainee.uid=b.units[65].uid;extra.trainee.species=slime;
    assert(!tr.ensureManual(extra) && tr.manualTrainees.size()==64);
    tr.addSpTrainee(b.units[1],L"树",50,L"测试");
    assert(!tr.full && tr.manualTrainees.front().targetValue==50);
    TrainingPlanner fresh;fresh.sync(advisor,b,art,pins,dir);
    assert(fresh.manualTrainees.size()==64 && !fresh.error);
    fresh.monitoring=fresh.autoWishlist=false;fresh.mode=1;fresh.tier=2;fresh.carrySlots=3;fresh.persist();
    b.activeSlot=2;fresh.sync(advisor,b,art,pins,dir);
    assert(fresh.initialized && fresh.manualTrainees.empty() && fresh.monitoring && fresh.autoWishlist &&
           !fresh.mode && fresh.tier==1 && fresh.carrySlots==1);
    b.activeSlot=1;fresh.sync(advisor,b,art,pins,dir);
    assert(!fresh.monitoring && fresh.mode==1 && fresh.manualTrainees.size()==64);
    // Older versions could write a longer queue. Recover it without truncating.
    {std::ofstream out(tr.file);out<<"DQM4-training-1 0 1 1 1 1 0\n65\n";
     for(int i=1;i<=65;++i)out<<i<<" 10001 0 10 0 \"\" \"\"\n";}
    fresh.loadFile(b,dir);assert(!fresh.error && fresh.manualTrainees.size()==65);
    {std::ofstream out(tr.file);out<<"broken";}
    fresh.loadFile(b,dir);fresh.persist();assert(fresh.error && std::filesystem::file_size(tr.file)==6);
    std::filesystem::remove(tr.file);std::filesystem::remove(b.currentProfilePath(dir));
    assert(std::filesystem::remove(dir));

    b.parentAllocations[hunter][slime]=1;b.parentIds[{hunter,slime}]={2};
    TrainingPlanner automatic;automatic.sync(advisor,b,art,pins,{});
    assert(automatic.activeSlots.size()==2 && automatic.paddockSlots.empty() && automatic.activeSlots.back().uid()==2);
    b.units[1].reserved=true;automatic.sync(advisor,b,art,pins,{});
    assert(automatic.activeSlots.size()==1);
    b.units[1].reserved=false;b.parentAllocations.clear();b.parentIds.clear();
    TrainingPlanner ready;ready.sync(advisor,b,art,pins,{});
    for(int i=1;i<=8;++i)ready.addOrUpdateTrainee(b.units[i],art);
    b.units[8].level=10;ready.sync(advisor,b,art,pins,{});
    assert(ready.readyPaddock==1 && !ready.rotatable() && ready.rotateGraduated()==0);
    b.units[7].level=10;ready.sync(advisor,b,art,pins,{});
    assert(ready.rotatable()==1 && ready.rotateGraduated()==1);

    TeamBuild::Slot slot;slot.sp=50;slot.extra={50,50};
    TeamProgress::Member member;member.paid={0,0,0};member.spare=50;
    TeamMaterials::Task task;task.state=TeamMaterials::Task::invest;
    assert(task.label(b,slot,member,0)==L"可投 50 SP");
    assert(task.label(b,slot,member,1)==L"再攒 50 SP" && task.label(b,slot,member,2)==L"再攒 50 SP");
    member.spare=65;assert(task.label(b,slot,member,1)==L"可投 15 · 再攒 35 SP");
    member.spare=-1;assert(task.label(b,slot,member,0)==L"余点待核对");
}
