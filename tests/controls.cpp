#include "../src/controls.hpp"
#include "curve.hpp"
#include <cassert>
#include <iostream>
using namespace hud;
#include "metal_hunter.hpp"
#include "trail_practice.hpp"
#include "trail_plans.hpp"
#include "trail_stock.hpp"
#include "party_points.hpp"
#include "team_build.hpp"
#include "team_upgrade.hpp"
#include "team_home.hpp"
#include "lineup.hpp"
#include "field_actions.hpp"
#include "roster_regression.hpp"
static void testTrail(){
    Book b;Snapshot snap{};HuntAccess access;field::Pins pins;SkillContext ctx;
    for(Species i=1;i<=15;++i){
        b.entries[i].label=std::to_string(i);
        if(i<14){Recipe r;r.parents={i+1,15};b.entries[i].recipes.push_back(r);}
    }
    access.places={{14,L"north"},{15,L"south"}};
    Trail route;route.build(b,snap,pins,ctx,access,1);
    assert(route.nodes.size()==27 && route.nodes[13].depth==13 && route.nodes[13].place==L"north");
    route.nodes[1].folded=true;
    assert(route.visible().size()==3);
    snap.inventory[15]={Record::recruited,1};
    auto check=[&](){return route.check(b,snap,pins,access,&ctx);};
    auto state=check();
    assert(std::count_if(state.begin(),state.end(),[](auto& st){return st.ready;})==1);
    b.activeSlot=1;
    route.nodes[13].keep={L"fire"};snap.inventory[14]={Record::recruited,1};
    Individual u;u.species=14;u.uid=27;u.skills={{L"water",30}};b.units={u};
    assert(!check()[13].ready);
    b.units[0].skills={{L"fire",30}};
    assert(check()[13].ready);
    route.nodes[12].keep={L"flame"};
    ctx.talents[L"flame"].inputs={L"fire"};
    ctx.talents[L"flame"].requiredSp=85;
    Individual v;v.species=15;v.uid=28;v.level=10;v.skills={{L"fire",25}};
    b.units.push_back(v);b.units[0].level=8;route.nodes[14].keep={L"fire"};
    for(int j=15;j<27;++j)route.nodes[j].id=13;
    state=check();
    assert(!state[13].action.empty() && !state[12].materials);
    b.units[0].level=10;
    state=check();
    assert(state[13].action.find(L"30 SP")!=std::wstring::npos && !state[12].materials);
    b.units[1].skills[0].sp=-1;
    assert(!check()[12].materials);
    b.units[1].skills[0].sp=55;
    state=check();
    assert(state[12].materials && state[13].action.empty() && !route.nextStep(b,state).empty());
    // Siblings above this branch were deliberately replaced with invalid pairs.
    assert(state[route.nextIndex(state)].invalid);
    route.anchor=12;
    assert(route.nextIndex(state)==12 && state[12].sources.at(L"flame").find(L"fire")!=std::wstring::npos);
    route.anchor=0;
    b.entries[13].recipes[0].condition=L"配种后 ≥ +20";
    state=check();
    assert(!state[12].materials && state[12].condition==L"配种后 ≥ +20");
    b.entries[13].recipes[0].condition.clear();
    access.breeding=false;
    assert(!check()[12].materials && check()[12].action==L"先确认配种解锁");
    access.breeding=true;
    route.nodes[13].keep.clear();route.nodes[14].keep.clear();
    b.units[1].skills.clear();
    assert(!check()[12].materials && check()[12].points.at(L"flame").find(L"55 SP")!=std::wstring::npos);
    b.units[0].skills.clear();
    assert(!check()[12].materials && check()[12].action==L"核对继承条件");
    b.units[0].skills={{L"flame",0}};
    assert(check()[12].materials);
    b.units[0].reserved=true;assert(!check()[13].ready);
    b.units[0].reserved=false;b.units[0].party=1;assert(!check()[13].ready);
    b.units[0].party=3;pins.counts[14]=1;
    assert(!check()[13].ready);
    pins.counts.clear();b.parentAllocations[2][14]=1;b.parentIds[{2,14}]={27};
    assert(!check()[13].ready);
    snap.inventory[14].owned=2;
    assert(!check()[13].uid && !check()[12].materials);
    b.parentAllocations.clear();b.parentIds.clear();
    b.skillRoutes[L"flame"].sources[L"flame"].picks.push_back({14,2,27,0,1,false});
    assert(!check()[13].uid);
    b.skillRoutes.clear();
    snap.inventory[14].owned=0;
    assert(check()[13].catchable());
    access.estimated=true;assert(!check()[13].catchable());access.estimated=false;
    access.places.erase(14);assert(!check()[13].catchable());
    access.places[14]=L"west";
    assert(check()[13].place==L"west" && check()[13].catchable());
    b.waitingForSave=true;assert(!check()[13].catchable() && !check()[14].ready);b.waitingForSave=false;
    snap.inventory[2]={Record::recruited,1};
    assert(check()[13].covered && route.nodes.size()==27);
    access.places.erase(14);snap.inventory.clear();b.units.clear();
    Recipe cycle;cycle.parents={1,15};b.entries[14].recipes.push_back(cycle);
    route.build(b,snap,pins,ctx,access,1);
    assert(!route.limited && route.nodes.size()<28);
}
static void testSkillAllocation(){
    Book book;
    book.activeSlot=1;
    book.entries[1].label="来源怪";
    book.entries[2].label="目标甲";
    book.entries[3].label="目标乙";
    book.entries[4].label="其他来源";
    Recipe recipe;recipe.parents={1};
    book.entries[2].recipes.push_back(recipe);
    SkillContext ctx;
    for(auto key:{L"火",L"水",L"炎",L"烈焰"}){
        auto& node=ctx.talents[key];node.name=key;
        if(key==std::wstring(L"火") || key==std::wstring(L"水"))node.owners={1};
        else{
            node.kind=SkillNode::evolve;node.requirement=L"合计 85 SP";
            node.inputs={key==std::wstring(L"炎")?L"火":L"炎"};
        }
    }
    Snapshot stock{};
    stock.inventory={{1,{Record::recruited,1}},{2,{Record::unseen,0}},{3,{Record::unseen,0}}};
    field::Pins goals;
    auto refresh=[&]{book.refresh(stock,goals,&ctx);};
    auto source=[&](const wchar_t* key)->const SkillSupply&{return book.skillRoutes.at(key).sources.at(key);};
    goals.counts={{1,2},{2,1}};
    goals.toggleMonsterSkill(1,L"火");goals.toggleMonsterSkill(2,L"火");refresh();
    assert(source(L"火").innate==1 && source(L"火").missing==2);
    goals={};
    goals.counts={{2,1}};goals.skills={L"火"};
    refresh();
    assert(book.parentAllocations.at(2).at(1)==1 && source(L"火").missing==1);
    assert(book.skillSources.contains(1));
    goals.toggleMonsterSkill(2,L"火");refresh();
    assert(source(L"火").pending()==1 && source(L"火").picks.front().parent && book.skillSources.empty());
    goals.counts[3]=1;goals.toggleMonsterSkill(3,L"火");refresh();
    assert(source(L"火").pending()==1 && source(L"火").missing==1);
    stock.inventory[1].owned=2;refresh();
    assert(source(L"火").pending()==2 && book.skillSources.empty());
    goals.counts[3]=2;refresh();
    assert(book.skillRoutes.at(L"火").requested==3 && source(L"火").missing==1);
    Individual unit;unit.uid=10;unit.species=1;unit.skills={{L"火",30},{L"水",50}};
    Individual second=unit;second.uid=11;second.skills={{L"火",80}};
    book.units={unit,second};goals={};goals.skills={L"火",L"水"};refresh();
    assert(source(L"火").picks.front().uid==11 && source(L"水").picks.front().uid==10);
    {
        auto pairBook=book;
        pairBook.entries[2].recipes[0].parents={1,1};
        field::Pins pairGoals;pairGoals.counts[2]=1;
        pairGoals.toggleMonsterSkill(2,L"火");
        pairBook.refresh(stock,pairGoals,&ctx);
        const auto& ids=pairBook.parentIds.at({2,1});
        assert(ids.size()==2 && ids.front()==11 && ids.back()==10);
        const auto& step=pairBook.plan.actions.back();
        assert(pairBook.transfers(step,0).front().uid==11 && pairBook.transfers(step,1).empty());
        Recipe outer;outer.parents={2,4};
        pairBook.entries[3].recipes={outer};
        pairGoals={};pairGoals.counts[3]=1;pairGoals.toggleMonsterSkill(3,L"火");
        auto twoGen=stock;twoGen.inventory[4]={Record::recruited,1};
        pairBook.refresh(twoGen,pairGoals,&ctx);
        const auto& last=pairBook.plan.actions.back();
        assert(last.branch[0]>=0 && pairBook.transfers(last,0).front().uid==11);
        assert(pairBook.transfers(last,1).empty());
        {
            // Replay both generations against a fixed tree, without regenerating the plan.
            auto live=pairBook;auto snapshot=twoGen;
            for(auto& u:live.units)u.level=10;
            Individual mate;mate.uid=12;mate.species=4;mate.level=10;live.units.push_back(mate);
            HuntAccess allowed;Trail fixed;
            fixed.build(live,snapshot,pairGoals,ctx,allowed,3);
            auto sync=[&](){
                live.dirty=true;live.refresh(snapshot,pairGoals,&ctx);
                return fixed.check(live,snapshot,pairGoals,allowed,&ctx);
            };
            auto state=sync();
            assert(state.size()==5 && !state[0].materials && state[1].materials);
            assert(state[2].uid==11 && state[3].uid==10 && state[4].uid==12);
            Individual child;child.uid=13;child.species=2;child.level=1;
            live.units={child,mate};snapshot.inventory[1].owned=0;snapshot.inventory[2].owned=1;
            state=sync();
            assert(state[1].checkSkills && !state[0].materials && !state[2].covered);
            live.units[0].skills={{L"火",30}};state=sync();
            assert(state[2].covered && state[3].covered && !state[0].materials && state[1].action==L"练至 Lv.10");
            live.units[0].level=10;state=sync();
            assert(state[0].materials && state[1].uid==13 && state[4].uid==12);
            snapshot.inventory[2].owned=0;snapshot.inventory[4].owned=0;snapshot.inventory[3].owned=1;
            child.species=3;child.uid=14;live.units={child};state=sync();
            assert(!state[0].ready && state[0].checkSkills);
            live.units[0].skills={{L"火",10}};state=sync();
            assert(state[0].ready && state[0].uid==14 && live.training.front().complete());
            assert(std::all_of(state.begin()+1,state.end(),[](auto& row){return row.covered;}));
            auto doubles=pairGoals;doubles.counts[3]=2;snapshot.inventory[3].owned=2;
            child.uid=15;live.units.push_back(child);
            assert(!fixed.check(live,snapshot,doubles,allowed,&ctx)[0].ready);
            live.units.back().skills={{L"火",0}};
            assert(fixed.check(live,snapshot,doubles,allowed,&ctx)[0].ready);
        }
        pairBook.entries[3].recipes.front().parents={4,4};
        twoGen.inventory[4].owned=2;pairBook.dirty=true;pairBook.refresh(twoGen,pairGoals,&ctx);
        assert(!pairBook.goalRoutes.at(3).at(L"火").sources.at(L"火").picks.front().parent);
        for(int i=0;i<2;++i)assert(pairBook.transfers(pairBook.plan.actions.back(),i).empty());
    }
    stock.inventory[1].owned=1;book.units={unit};refresh();
    assert(source(L"火").confirmed()==1 && source(L"水").missing==1);
    book.reserves[1]=1;book.dirty=true;refresh();
    assert(source(L"火").missing==1 && book.sourceStock(ctx.talents.at(L"火"),stock)==0);
    book.reserves.clear();
    unit.party=1;second.reserved=true;
    book.units={unit,second};stock.inventory[1].owned=2;goals.counts[2]=1;refresh();
    assert(book.plan.missing.at(1)==1 && source(L"火").missing==1);
    assert(source(L"水").missing==1 && book.planningKeep(1)==2);
    unit.party=3;unit.skills={{L"炎",60}};
    book.units={unit,second};goals={};goals.skills={L"烈焰"};refresh();
    const auto& route=book.skillRoutes.at(L"烈焰");
    assert(route.steps.size()==1 && route.sources.at(L"炎").picks.front().sp==60);
    auto costs=book.acquisitionCosts(stock,ctx);
    assert(costs.at(L"炎").steps==0 && costs.at(L"炎").missing==0);
    assert(costs.at(L"烈焰").steps==1 && costs.at(L"烈焰").missing==0);
    assert(costs.at(L"火").missing==1 && costs.at(L"水").missing==1);
    assert(!route.sources.contains(L"火") && book.skillSources.empty());
    assert(std::any_of(book.lines.begin(),book.lines.end(),[](auto& l){return l.find(L"85 SP")!=std::wstring::npos;}));
    goals.skills={L"火"};refresh();
    assert(source(L"火").missing==1 && !source(L"火").pending());
    unit.species=2;unit.skills={{L"火",10},{L"水",20}};book.units={unit};
    stock.inventory[1].owned=0;stock.inventory[2].owned=1;
    goals.counts[2]=1;goals.monsterSkills[2]={L"火",L"水"};refresh();
    assert(source(L"火").onTarget==1 && source(L"水").onTarget==1 && book.skillSources.empty());
    assert(book.training.size()==1 && book.training.front().complete());
    second.species=2;second.party=1;second.reserved=false;
    unit.skills={{L"水",20}};book.units={unit,second};
    stock.inventory[2].owned=2;refresh();
    assert(!book.training.front().complete() && book.training.front().skill==L"水");
    unit.skills.push_back({L"火",10});book.units={unit,second};book.dirty=true;refresh();
    assert(book.training.front().complete() && book.plan.used.at(2)==2);
    assert(!source(L"火").missing && !source(L"水").missing);
    book.activeSlot=0;book.dirty=true;refresh();
    assert(!book.training.front().complete() && !source(L"水").onTarget);
    book.activeSlot=1;
    stock.inventory[2].owned=0;refresh();
    assert(!source(L"火").onTarget && source(L"火").missing==1);
    goals={};goals.skills={L"炎",L"烈焰"};ctx.talents.at(L"火").owners={1,4};refresh();
    assert(book.fieldSkillNeeds.size()==1 && book.fieldSkillNeeds.at(L"火")==2);
    assert(book.skillSources.size()==2);
    stock.inventory[1].owned=2;refresh();
    assert(book.fieldSkillNeeds.empty() && book.skillSources.empty());
    stock.inventory[1].owned=1;book.units.clear();goals={};
    goals.counts={{2,1},{3,1}};goals.monsterSkills={{2,{L"火"}},{3,{L"水"}}};
    book.entries[2].recipes.clear();refresh();
    assert(source(L"火").pending()==1 && source(L"水").missing==1);
    book.priority=3;refresh();
    assert(source(L"水").pending()==1 && source(L"火").missing==1);
    book.priority=0;goals={};goals.counts[2]=1;
    book.entries[2].recipes={recipe};book.entries[2].locations={L"原野"};refresh();
    auto lines=book.lines;
    auto choices=book.compareRoutes(stock,goals,&ctx);
    assert(choices[0].breed==1 && choices[0].missing==0);
    assert(choices[3].breed==0 && choices[3].missing==1 && book.lines==lines && book.preference==0);
    book.chosen[2]=0;
    for(const auto& option:book.compareRoutes(stock,goals,&ctx))assert(option.breed==1 && option.missing==0);
    assert(book.chosen.at(2)==0);
    stock.inventory[1].owned=std::nullopt;
    auto check=book.compareRoutes(stock,goals,&ctx);
    assert(check[0].check==1 && check[0].missing==1);
    goals.counts[2]=81;refresh();
    assert(book.plan.limited && book.plan.steps.size()==80);
    std::cout<<"Comparison isolation, locked recipes, unknown stock and per-individual training OK\n";
    std::cout<<"Shared parent and skill allocation, UID, protection, duplicate bindings, SP and replan OK\n";
}
static void testCoInheritanceAndCrossGoal(){
    // 1. Co-inheritance: one individual with multiple skills serves one monster goal without consuming a second copy.
    Book book;
    book.activeSlot=1;
    for(Species id=1;id<=12;++id)book.entries[id].label="怪"+std::to_string(id);
    SkillContext ctx;
    auto addSkill=[&](const wchar_t* name,std::vector<Species> owners){
        auto& n=ctx.talents[name];n.name=name;n.owners=std::move(owners);
    };
    addSkill(L"火",{1,4});
    addSkill(L"水",{1});
    addSkill(L"风",{5});
    addSkill(L"雷",{6});
    addSkill(L"冰",{7});
    addSkill(L"土",{8});
    // Source monster breeding recipes for acquisition cost comparison:
    // 5 (风): no field, 1-step breed from 9+10 (both owned -> 0 extra materials, 1 breed step)
    // 6 (雷): wild field location (1 material, 0 breed steps)
    // 7 (冰): no field, 1-step breed from 11+12 (missing 2 -> 2 materials, 1 breed step)
    // 8 (土): no field, 2-step breed via 7+11 (missing 3 -> 3 materials, 2 breed steps)
    book.entries[5].recipes.push_back({{9,10},"-","","",L""});
    book.entries[6].locations={L"原野"};
    book.entries[7].recipes.push_back({{11,12},"-","","",L""});
    book.entries[8].recipes.push_back({{7,11},"-","","",L""});
    Snapshot stock{};
    stock.inventory={{1,{Record::recruited,1}},{2,{Record::unseen,0}},{3,{Record::unseen,0}},
                     {4,{Record::recruited,1}},{9,{Record::recruited,1}},{10,{Record::recruited,1}}};
    // Verify acquisitionCosts incorporates source monster breeding costs.
    auto costs=book.acquisitionCosts(stock,ctx);
    assert(costs.at(L"风").missing==1 && costs.at(L"风").materials==0 && costs.at(L"风").breed==1);
    assert(costs.at(L"雷").missing==1 && costs.at(L"雷").materials==1 && costs.at(L"雷").breed==0);
    assert(costs.at(L"冰").missing==1 && costs.at(L"冰").materials==2 && costs.at(L"冰").breed==1);
    assert(costs.at(L"土").missing==1 && costs.at(L"土").materials==3 && costs.at(L"土").breed==2);
    assert(costs.at(L"风").rank()<costs.at(L"雷").rank());
    assert(costs.at(L"雷").rank()<costs.at(L"冰").rank());
    assert(costs.at(L"冰").rank()<costs.at(L"土").rank());
    assert(costs.at(L"风").note().find(L"来源配种 1 步")!=std::wstring::npos);
    assert(costs.at(L"冰").note().find(L"来源配种 1 步")!=std::wstring::npos);
    // Co-inheritance for one monster goal with two bound skills from a single carrier.
    Individual dual;dual.uid=20;dual.species=1;dual.skills={{L"火",30},{L"水",40}};
    book.units={dual};
    field::Pins goals;
    goals.counts={{2,1}};
    goals.monsterSkills={{2,{L"火",L"水"}}};
    book.dirty=true;book.refresh(stock,goals,&ctx);
    assert(book.skillRoutes.at(L"火").sources.at(L"火").confirmed()==1);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").confirmed()==1);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").picks.front().uid==20);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").picks.front().shared);
    assert(std::any_of(book.lines.begin(),book.lines.end(),[](const auto& l){return l.find(L"共同继承")!=std::wstring::npos;}));
    // Prefer the multi-skill carrier (#20) over a higher-SP single-skill carrier (#21) for the same monster goal.
    Individual single;single.uid=21;single.species=1;single.skills={{L"火",90}};
    stock.inventory[1].owned=2;book.units={dual,single};
    book.dirty=true;book.refresh(stock,goals,&ctx);
    assert(book.skillRoutes.at(L"火").sources.at(L"火").picks.front().uid==20);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").picks.front().uid==20);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").picks.front().shared);
    // Separate monster goals must NEVER share the same individual.
    stock.inventory[1].owned=1;stock.inventory[4].owned=0;book.units={dual};
    goals={};goals.counts={{2,1},{3,1}};goals.monsterSkills={{2,{L"火"}},{3,{L"水"}}};
    book.dirty=true;book.refresh(stock,goals,&ctx);
    assert(book.skillRoutes.at(L"火").sources.at(L"火").confirmed()==1);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").missing==1);
    // When species #4 is available as an alternate owner for 火, cross-goal reordering puts goal 3 first so both skills are covered.
    stock.inventory[4].owned=1;
    book.dirty=true;book.refresh(stock,goals,&ctx);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").confirmed()==1 && book.skillRoutes.at(L"水").sources.at(L"水").picks.front().uid==20);
    assert(book.skillRoutes.at(L"火").sources.at(L"火").missing==0 && book.skillRoutes.at(L"火").sources.at(L"火").pending()==1);
    // 2. Cross-goal individual conflict avoidance: even if #20 has higher 火 SP, assign #21 to 火 and keep #20 for 水.
    dual.skills={{L"火",95},{L"水",40}};
    single.skills={{L"火",30}};
    stock.inventory[1].owned=2;book.units={dual,single};
    goals={};goals.skills={L"火",L"水"};
    book.dirty=true;book.refresh(stock,goals,&ctx);
    assert(book.skillRoutes.at(L"火").sources.at(L"火").picks.front().uid==21);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").picks.front().uid==20);
    // 3. Cross-goal unknown-unit owner demand avoidance: 火={1,4}, 水={1}; stock has 1x#1 and 1x#4 -> assign #4 to 火, #1 to 水.
    book.units.clear();stock.inventory[1].owned=1;stock.inventory[4].owned=1;
    book.dirty=true;book.refresh(stock,goals,&ctx);
    assert(book.skillRoutes.at(L"火").sources.at(L"火").missing==0 && book.skillRoutes.at(L"火").sources.at(L"火").picks.front().species==4);
    assert(book.skillRoutes.at(L"水").sources.at(L"水").missing==0 && book.skillRoutes.at(L"水").sources.at(L"水").picks.front().species==1);
    // 4. Cross-goal monster recipe contention optimization:
    // Goal 2 has two recipes: (1x9) or (4x10). Goal 3 only has (1x11).
    // Stock has 1, 4, 9, 10, 11 (each x1). Default order solves 2 first; optimizer reorders so both succeed with 0 missing!
    Book cross;
    for(Species id=1;id<=12;++id)cross.entries[id].label="M"+std::to_string(id);
    cross.entries[2].recipes.push_back({{1,9},"-","","",L""});
    cross.entries[2].recipes.push_back({{4,10},"-","","",L""});
    cross.entries[3].recipes.push_back({{1,11},"-","","",L""});
    Snapshot cstock{};
    for(Species id:{1u,4u,9u,10u,11u})cstock.inventory[id]={Record::recruited,1};
    field::Pins cgoals;cgoals.counts={{2,1},{3,1}};
    cross.dirty=true;cross.refresh(cstock,cgoals);
    assert(cross.plan.unmet==0 && cross.plan.missing.empty() && cross.plan.steps.size()==2);
    std::cout<<"Source breeding cost, multi-skill co-inheritance and cross-goal optimization OK\n";
}
static void testRanchAdvice(){
    Controls c;
    c.art.load("data");
    c.offline=true;c.tab=Controls::nearby;
    c.act(Controls::showAdvisor);
    assert(c.advisorOpen && c.choosingOption());
    c.act(Controls::showAdvisor);
    assert(c.advisorOpen);
    c.act(Controls::showRanch);
    assert(!c.advisorOpen);
    auto& b=c.book;
    b.autoSaveHash=42;
    Individual u;
    u.synced=true;u.species=10001;u.uid=3;u.party=1;u.unspentSp=2;
    u.skills={{L"史莱姆源力",5},{L"爆炸之心",1}};
    b.units.push_back(u);
    auto rows=ranchAdvice(b,c.art);
    assert(rows[0].move==L"霍伊米" && rows[0].invest==5 && rows[0].missing()==3);
    assert(rows[1].move==L"伊奥" && rows[1].invest==2 && !rows[1].missing());
    assert(!rows[2].unit && rows[3].covered);
    u.uid=6;u.party=3;u.skills={{L"史莱姆源力",10}};
    b.units.push_back(u);
    rows=ranchAdvice(b,c.art);
    assert(rows[0].unit->uid==6 && !rows[0].covered);
    b.units[0].skills[0].sp=10;
    assert(ranchAdvice(b,c.art)[0].covered);
    b.units[0].skills[0].sp=-1;b.units[1].synced=false;
    assert(!ranchAdvice(b,c.art)[0].unit);
    b.waitingForSave=true;
    assert(!ranchAdvice(b,c.art)[1].unit);
    b.waitingForSave=false;b.autoSaveHash=0;
    assert(!ranchAdvice(b,c.art)[1].unit);
}
static void testBuildFit(){
    Book book;Profiles art;
    assert(book.load("data"));art.load("data");book.activeSlot=1;
    HuntAccess hunt;hunt.breeding=false;
    BuildAdvisor advisor;
    Individual u;u.uid=1;u.synced=true;u.size=1;u.party=3;u.level=10;u.unspentSp=30;
    for(auto id:{10263,10026})for(auto tree:{L"智力提升１",L"攻击力提升１"}){
        u.species=id;u.skills={{L"气息",10},{tree,0}};
        book.units={u};advisor.update(book,art,true,hunt);
        auto b=advisor.current();
        assert(b && art.abilities.at(b->moves.front().move).kind==L"吐息");
        // The MP/HP side nodes must not smuggle the entire wrong stat tree into a wish.
        for(const auto& m:b->moves)assert(m.tree!=tree);
    }
    assert(PartyPlanner::treeMask(art,L"暗之精髓",10)==(4|16|32));
    assert(PartyPlanner::treeMask(art,L"火之精髓",10)==(4|2));
    for(auto debuff:{L"鲁卡南",L"鲁卡尼"}){
        const auto& a=art.abilities.at(debuff);
        assert(!a.tags.contains(L"攻击") && a.tags.contains(L"降防"));
        assert(!StageGuide::fitsRole(1,a) && !StageGuide::fitsRole(2,a));
        assert(rateMove(art.profiles.at(10004),a,{10,debuff},{L"暗之精髓",10},false).role==4);
    }
    assert(StageGuide::fitsRole(2,art.abilities.at(L"裂盔斩")));
    assert(MoveFit::scaling(art.abilities.at(L"黑暗打击"))==MoveFit::Stat::neutral);
    assert(MoveFit::scaling(art.abilities.at(L"蝶翼乱舞"))==MoveFit::Stat::agility);
    assert(MoveFit::scaling(art.abilities.at(L"玛达恩乔"))==MoveFit::Stat::mp);
    auto mpStats=art.profiles.at(10004);
    auto spellScore=[&](){return rateMove(mpStats,art.abilities.at(L"玛达恩乔"),
                                            {50,L"玛达恩乔"},{L"光之心",50},false).value;};
    int mpScore=spellScore();
    mpStats.cap[5]+=900;assert(spellScore()==mpScore);
    mpStats.cap[1]+=900;assert(spellScore()>mpScore);
    assert(MoveFit::scaling(art.abilities.at(L"冰封之刃"))==MoveFit::Stat::attack);
    assert(MoveFit::scaling(art.abilities.at(L"贝霍玛拉"))==MoveFit::Stat::wisdom);
    assert(rateMove(art.profiles.at(10460),art.abilities.at(L"暗黑斩"),{60,L"暗黑斩"},
                   {L"暗之精髓",60},false).trait==L"黑暗秘诀");

    auto slot=StageGuide::archetypes()[0].slots[1];
    auto checked=[&](){return StageGuide::loadout(slot,0,art);};
    slot.coreSkill[0]=L"火之精髓";slot.statSkill[0]=L"智力提升２";
    slot.primaryMove[0]=L"美拉米"; // A single-target spell cannot justify wisdom for clearing.
    auto old=checked();
    assert(old.adjusted && old.skills[0]==L"气息" && old.skills[1]==L"敏捷提升２");
    assert(old.move==L"火之气息" && old.sp==3);
    auto warning=MoveFit::groupHint(art,{L"火之精髓",L"智力提升２",L"ＭＰ提升２"});
    assert(warning.find(L"美拉米")!=std::wstring::npos && warning.find(L"群攻")!=std::wstring::npos);
    assert(MoveFit::groupHint(art,{L"气息",L"攻击力提升３"}).find(L"火之气息")!=std::wstring::npos);
    assert(MoveFit::groupHint(art,{L"冰结之精髓",L"智力提升２"}).empty());
    assert(MoveFit::groupHint(art,{L"全体恢复",L"智力提升２"}).empty());
    assert(MoveFit::groupHint(art,old.wish()).empty());
    auto status=[&](){return StageGuide::trackSkillAsset(L"气息",L"核心",book,art,10263,3);};
    assert(book.units.front().species==10026 && status().carrierUid==0);
    assert(status().summary.find(L"目标固有")!=std::wstring::npos);
    u.uid=2;u.species=10263;u.skills={{L"气息",1}};
    book.units.push_back(u);
    assert(status().carrierUid==2 && status().summary.find(L"还需投入 2 SP")!=std::wstring::npos);
    book.units.back().skills[0].sp=-1;
    assert(status().summary.find(L"待确认")!=std::wstring::npos);
    book.units.back().skills[0].sp=3;
    assert(status().summary.find(L"已学会")!=std::wstring::npos);
    for(int size:{1,2}){
        u.size=size;
        u.skills={{L"火之精髓",10},{L"智力提升２",0},{size==1?L"ＭＰ提升２":L"ＨＰ提升２",0}};
        book.units={u};advisor.update(book,art,true,hunt);
        const auto* b=advisor.current();
        assert(b && b->moves.front().move==L"火焰气息");
        assert((b->moves.front().trait==L"火之破防大")==(size==2));
        for(const auto& m:b->moves)assert(m.tree!=L"智力提升２");
        assert(!advisor.partyPool.empty());
        for(const auto& member:advisor.partyPool)
            for(const auto& m:member.moves)assert(m.tree!=L"智力提升２");
        assert(book.units.front().skills==u.skills);
    }
    u.size=1;
    slot.primaryMove[0]=L"火焰气息"; // Even a valid mixed tree should filter its stat and utility.
    slot.utilSkill[0]=L"攻击力提升２";
    auto mixed=checked();
    assert(mixed.adjusted && mixed.skills[0]==L"火之精髓" && mixed.sp==10);
    assert(mixed.skills[1]==L"敏捷提升２" && mixed.skills[2]==L"ＨＰ提升２");
    slot.roleKinds[0]=2;slot.primaryMove[0]=L"美拉米";slot.utilSkill[0]=L"ＭＰ提升２";
    assert(!checked().adjusted && checked().skills[1]==L"智力提升２");
    slot.roleKinds[0]=1;slot.primaryMove[0]=L"灼热斩";slot.statSkill[0]=L"攻击力提升２";
    assert(!checked().adjusted && checked().sp==60);

    // Direct advice and the party search share a recommendation, including its secondary trees.
    std::set<std::wstring> kinds;
    auto exercise=[&](Species id,const std::wstring& core){
        u.species=id;u.skills={{core,200},{L"智力提升１",0},{L"攻击力提升１",0}};
        book.units={u};advisor.update(book,art,true,hunt);
        auto inspect=[&](const RanchBuild& b){
            const auto& primary=art.abilities.at(b.moves.front().move);
            kinds.insert(primary.kind);
            for(const auto& m:b.moves){
                if(primary.kind==L"吐息" || primary.description.find(L"等级越高")!=std::wstring::npos ||
                   primary.description.find(L"MP 越多")!=std::wstring::npos ||
                   primary.description.find(L"敏捷越高")!=std::wstring::npos){
                    assert(!m.tree.starts_with(L"攻击力提升") && !m.tree.starts_with(L"智力提升"));
                    assert(!m.move.starts_with(L"攻击力+") && !m.move.starts_with(L"智力+"));
                }
                if(primary.kind==L"咒文")assert(!m.tree.starts_with(L"攻击力提升"));
                if(primary.kind==L"斩击" || primary.kind==L"打击")assert(!m.tree.starts_with(L"智力提升"));
            }
        };
        if(auto b=advisor.current())inspect(*b);
        for(const auto& b:advisor.partyPool)inspect(b);
    };
    for(const auto& [id,tree]:art.innateSkill)exercise(id,tree);
    for(const auto& [name,tree]:art.talentInfo)exercise(10263,name);
    assert(kinds.contains(L"吐息") && kinds.contains(L"斩击") && kinds.contains(L"咒文"));
    auto includes=[&](const wchar_t* tree){
        const auto* b=advisor.current();
        return b && std::any_of(b->moves.begin(),b->moves.end(),[&](const auto& m){return m.tree==tree;});
    };
    exercise(10004,L"暗之心");assert(includes(L"智力提升１"));
    exercise(10012,L"全体恢复");assert(includes(L"智力提升１"));
    exercise(10132,L"剑术");assert(includes(L"攻击力提升１"));
    std::cout<<art.innateSkill.size()<<" innate builds and "<<art.talentInfo.size()<<" talent trees checked for stat fit\n";
}
static void testShortBuilds(){
    Book book;Profiles art;
    assert(book.load("data"));art.load("data");
    BuildAdvisor a;
    book.autoSaveHash=48;book.liveRanch=true;
    auto addUnit=[&](Species id,uint32_t uid){
        Individual u;u.synced=true;u.uid=uid;u.species=id;u.party=3;u.size=1;u.level=8;u.unspentSp=12;
        u.skills={{art.innateSkill.at(id),0}};
        book.units.push_back(u);
    };
    addUnit(10007,11);addUnit(10204,12);
    a.update(book,art,false);
    auto has=[&](int depth,Species species){
        for(const auto& b:a.lists[depth+1])if(b.target==species)return true;
        return false;
    };
    assert(has(1,10043) && !has(2,10073));
    addUnit(10280,13);
    a.update(book,art,false);
    assert(has(2,10073));
    for(const auto& list:a.lists){
        assert(list.size()<=3);
        for(const auto& b:list){
            std::set<uint32_t> used;
            for(const auto& parent:b.stock)assert(used.insert(parent.uid).second);
            std::set<std::wstring> trees;
            int sum=0;
            for(const auto& m:b.moves){assert(trees.insert(m.tree).second);sum+=m.need;}
            assert(sum==b.sp && trees.size()<=3 && !trees.empty());
            if(b.target==10073)assert(b.mid==10043);
        }
    }
    a.filter=3;a.lock();assert(a.locked);
    book.units[0].reserved=true;a.update(book,art,false);
    assert(!has(1,10043) && !has(2,10073) && a.changed);
    a.lock();assert(!a.locked);
    book.units[0].reserved=false;book.units[0].party=1;a.update(book,art,false);
    assert(!has(2,10073));
    book.units[0].party=3;book.reserves[10007]=1;a.update(book,art,false);
    assert(!has(2,10073));
    addUnit(10007,14);a.update(book,art,false);assert(has(2,10073));
    book.units.erase(book.units.begin()+1);a.update(book,art,false);assert(!has(2,10073));
    a.filter=0;book.units.clear();addUnit(10003,15);
    book.units[0].skills={{L"史莱姆源力",3},{L"爆炸之心",0}};
    book.units[0].unspentSp=3;a.update(book,art,false);
    assert(a.current() && !a.current()->gap() && a.current()->sp<=3);
    a.lock();book.units[0].unspentSp=0;a.update(book,art,false);assert(a.changed);
    ++book.autoSaveHash;a.update(book,art,false);assert(!a.locked);
    book.liveRanch=false;a.update(book,art,false);assert(!a.current());
    a.update(book,art,true);assert(a.current());
    book.waitingForSave=true;a.update(book,art,true);assert(!a.current());
    book.waitingForSave=false;book.units.clear();
    auto species=book.entries.begin();
    for(uint32_t i=0;i<1024;++i){
        addUnit(species->first,i+1);
        if(++species==book.entries.end())species=book.entries.begin();
    }
    auto start=GetTickCount64();a.update(book,art,true);auto end=GetTickCount64();
    assert(a.current());
    PartyPlanner large;large.sync(a,book,art);assert(large.plan().full());
    std::cout<<"Full party search "<<GetTickCount64()-end<<"ms\n";
    auto cached=GetTickCount64();
    for(int i=0;i<100;++i)a.update(book,art,true);
    std::cout<<"1024 ranch units: refresh "<<end-start<<"ms, 100 cached reads "<<GetTickCount64()-cached<<"ms\n";
}
static void testParties(){
    Book b;Profiles a;BuildAdvisor adv;PartyPlanner p;
    assert(b.load("data"));a.load("data");b.autoSaveHash=12;b.liveRanch=true;
    auto add=[&](Species id,int size,int party,const wchar_t* tree,int sp){
        Individual u;u.uid=uint32_t(b.units.size()+1);u.species=id;u.size=size;u.party=party;
        u.synced=true;u.level=10;u.unspentSp=12;u.skills={{tree,sp}};
        b.units.push_back(u);
    };
    auto sync=[&](){adv.update(b,a,false);p.sync(adv,b,a);};
    auto check=[&](){
        auto& team=p.plan();
        std::set<uint32_t> ids;
        int slots[2]{},steps=0;
        for(int i=0;i<int(team.members.size());++i){
            auto& m=team.members[i];steps+=m.depth();slots[i>=team.front]+=PartyPlanner::size(m);
            for(auto& u:m.stock){
                assert(ids.insert(u.uid).second);
                if(m.depth())assert(!u.reserved && u.party!=1);
                else assert(m.sp<=u.unspentSp);
            }
        }
        assert(slots[0]<=4 && slots[1]<=4 && steps==team.steps && steps<=p.budget);
    };
    add(10003,2,1,L"史莱姆源力",10);
    add(10003,2,3,L"史莱姆源力",3);
    for(int i=0;i<3;++i)add(10027,1,3,L"妖精",0);
    add(10027,0,3,L"妖精",0);
    sync();check();assert(!p.plan().full() && p.plan().canAdopt());
    p.adopt();assert(p.adopted && p.plan().slots[0]==4 && p.plan().slots[1]==3);
    p.undo();assert(!p.adopted);
    add(10027,1,3,L"妖精",0);
    sync();check();assert(p.plan().full() && p.plan().members.size()==6);
    assert(PartyPlanner::treeMask(a,L"妖精",10)==3);
    assert(PartyPlanner::treeMask(a,L"妖精",3)==1);
    p.adopt();assert(p.viewing && p.adopted);
    add(10159,1,3,L"风之心",0);sync();
    assert(p.viewing && !p.changed && p.plan().members.size()==6);
    b.units[0].skills[0].sp=20;sync();assert(p.changed);
    p.viewing=false;sync();p.adopt();p.undo();assert(p.adopted);p.undo();assert(!p.adopted);
    b.units.clear();
    add(10027,1,1,L"妖精",10);add(10159,1,3,L"风之心",0);
    add(10005,1,3,L"野兽之道",0);add(10202,1,3,L"滑溜溜",0);
    add(10160,1,3,L"妖精",0);add(10046,1,3,L"干扰",0);
    add(10003,1,2,L"史莱姆源力",3);add(10006,1,2,L"大力士",10);
    add(10137,1,2,L"坚硬脑袋",10);add(10041,1,2,L"史莱姆源力",10);
    add(10009,1,3,L"不死",0);add(10205,1,3,L"弱化者",0);
    b.units[5].reserved=true;
    for(int mode=0;mode<3;++mode)for(int cost=0;cost<3;++cost){
        p.scene=mode;p.budget=cost;sync();check();assert(p.plan().full());
        for(int i=0;i<int(p.plan().members.size());++i)assert(!p.nextAction(b,i).empty());
    }
    p.adopt();++b.autoSaveHash;sync();assert(!p.adopted);
    b.waitingForSave=true;sync();assert(p.plan().members.empty());
}
static void testRegionalWildSkills(){
    Book book;Profiles art;
    assert(book.load("data"));art.load("data");book.activeSlot=1;
    constexpr Species metal=10063;
    const auto& ctx=art.skillCtx;
    assert(art.innateSkill.at(metal)==L"火之心" && art.randomSkills.at(metal).size()==4);
    assert(!Trail::randomSource(ctx,10045,L"智力提升１")); // A starter isn't a wild encounter.
    size_t total=0;
    for(const auto& [id,keys]:art.randomSkills){
        assert(std::set<std::wstring>(keys.begin(),keys.end()).size()==keys.size());
        for(const auto& key:keys)assert(Trail::randomSource(ctx,id,key));
        total+=keys.size();
    }
    assert(total==419);
    Exploration e;e.catalog(book);e.manual=true;
    e.open={L"枯木地区 · 枯木平原",L"原木地区 · 盛夏海岸"};
    auto open=e.access(true);
    assert(open.placeFor(metal,{L"弱化防护"}).empty());
    assert(open.placeFor(metal,{L"休息防护"}).starts_with(L"原木地区"));
    assert(open.placeFor(metal,{L"电击防护"}).empty());
    assert(!open.placeFor(metal,{L"ＨＰ提升１"}).empty());
    Snapshot stock{};stock.inventory[metal]={Record::recruited,0};field::Pins pins;
    Trail route;auto& leaf=route.nodes.emplace_back();leaf.id=metal;leaf.end=1;
    leaf.note=L"手动试抓";leaf.keep={L"弱化防护"};
    auto check=[&]{return route.check(book,stock,pins,open,&ctx);};
    auto before=check();assert(!before[0].catchable() && !before[0].tryWild);
    e.logCleared=true;e.open.insert(L"树冰地区 · 僵冷雪原");open=e.access(true);
    auto after=check();
    assert(after[0].tryWild && after[0].catchable() && !after[0].ready && after[0].place.starts_with(L"枯木地区"));
    TrailHud hud;stock.visible={{metal,"",.5f,.5f}};
    hud.refresh(book,art,route,stock,pins,open,1);
    assert(hud.panel(book,art,route,stock,6).clue==after[0].place);
    InheritanceMenu choices(route,book,art,after,0,&open);
    assert(choices.includes(L"弱化防护") && choices.includes(L"电击防护") && choices.includes(L"休息防护"));
    leaf.keep={L"ＨＰ提升１"};
    hud.refresh(book,art,route,stock,pins,open,2);
    assert(hud.panel(book,art,route,stock,6).action==L"先抓附近的材料");
    leaf.keep={L"火之心",L"电击防护"};
    assert(check()[0].tryWild && check()[0].place.starts_with(L"树冰地区"));
    leaf.keep={L"休息防护",L"弱化防护"};
    assert(!check()[0].tryWild);
    leaf.keep={L"弱化防护"};e.logCleared=false;open=e.access(true);
    assert(open.placeFor(metal,leaf.keep).empty());
    Individual u;u.uid=1;u.species=metal;u.synced=true;u.party=3;u.level=18;
    u.skills={{L"火之心",0},{L"电击防护",0}};book.units={u};stock.inventory[metal].owned=1;
    assert(!check()[0].ready && !check()[0].tryWild);
    book.units[0].skills[1].name=L"弱化防护";
    assert(check()[0].ready && check()[0].uid==1 && !check()[0].tryWild);
}
static void testHunting(){
    Book book;Profiles art;BuildAdvisor builds;PartyPlanner party;
    assert(book.load("data"));art.load("data");book.activeSlot=1;
    auto dir=std::filesystem::temp_directory_path()/(L"dqm4-hunting-"+std::to_wstring(GetCurrentProcessId()));
    assert(std::filesystem::create_directory(dir));
    Exploration e;e.sync(book,dir);
    assert(e.access().places.empty() && !e.breeding);
    e.manual=true;e.open={L"枯木地区 · 干巴荒野",L"枯木地区 · 枯木平原"};
    auto allowed=e.access();
    auto flexible=e.access(true);
    assert(flexible.places.contains(10004) && flexible.places.at(10004).ends_with(L"夜晚"));
    assert(flexible.places.contains(10069) && flexible.places.at(10069).ends_with(L"白天"));
    using H=HuntAccess::Hint;
    auto hints=e.access(true).hints;
    assert(hints.at(10003).state==H::open && hints.at(10063).state==H::story);
    assert(hints.at(10004).state==H::limited && hints.at(10129).state==H::zone);
    assert(hints.at(10262).state==H::limited && hints.at(10262).condition==L"仅限草丛");
    e.manual=false;
    assert(e.access(true).hints.at(10003).state==H::unconfirmed);
    e.manual=true;
    e.limit=0;assert(e.access().places.empty() && e.access(true).places==flexible.places);e.limit=2;
    assert(allowed.places.contains(10054) && allowed.places.at(10262).ends_with(L"仅限草丛"));
    for(Species no:{10069u,10004u,10063u,10099u,10012u,10203u})assert(!allowed.places.contains(no));
    e.time=1;assert(e.access().places.contains(10069) && !e.access().places.contains(10004));
    assert(e.access(true).hints.at(10004).state==H::timeWindow && !e.access(true).places.contains(10004));
    e.time=2;assert(!e.access().places.contains(10069) && e.access().places.contains(10004));
    e.logCleared=true;assert(e.access().places.contains(10063));e.logCleared=false;
    e.open.insert(L"枯木地区 · 沉默祠堂·地下1楼");
    e.limit=1;e.persist();assert(!e.error);
    Exploration reloaded;reloaded.sync(book,dir);
    assert(reloaded.open==e.open && reloaded.limit==1 && !reloaded.time && reloaded.manual);
    book.activeSlot=2;reloaded.sync(book,dir);assert(reloaded.open.empty());
    book.activeSlot=1;
    auto add=[&](Species id,int pos){
        Individual u;u.uid=uint32_t(book.units.size()+1);u.species=id;u.synced=true;
        u.level=10;u.size=1;u.party=pos;u.unspentSp=12;u.skills={{art.innateSkill.at(id),0}};
        book.units.push_back(u);
    };
    add(10084,3);add(10203,1);add(10041,2);
    for(int i=0;i<6;++i)add(10003,3);
    e.time=1;
    builds.update(book,art,true,e.access());
    assert(!builds.lists[4].empty() && builds.lists[2].empty() && builds.lists[3].empty());
    party.sync(builds,book,art);
    assert(!party.budget && !party.withCatch && party.plan().catches.empty());
    party.withCatch=true;party.sync(builds,book,art);
    assert(party.plan().canAdopt() && !party.plan().steps && party.plan().catches.size()<=1);
    for(int i=party.plan().front;i<int(party.plan().members.size());++i)assert(!party.plan().members[i].catches());
    party.withCatch=false;party.sync(builds,book,art);
    assert(party.plan().catches.empty());
    auto inventory=book.units;
    book.units.resize(3);builds.update(book,art,true,e.access());
    party.withCatch=true;party.sync(builds,book,art);
    assert(party.plan().canAdopt() && party.plan().catches.size()==1);
    party.adopt();auto needed=party.plan().missing(book);
    assert(needed.size()==1 && needed.begin()->second==1);
    add(needed.begin()->first,3);assert(party.plan().missing(book).empty());
    book.units=inventory;
    e.breeding=true;
    HuntAccess one=e.access();one.places={{10203,L"沉默祠堂"}};
    builds.update(book,art,true,one);
    bool two=false;
    for(auto& b:builds.partyPool){
        assert(b.catches()<=1);
        for(auto& u:b.stock)if(b.depth())assert(u.party!=1 && !u.reserved);
        if(b.target==10246 && b.mid && b.catches()==1)two=true;
    }
    assert(two);
    e.limit=0;builds.update(book,art,true,e.access());assert(builds.lists[4].empty());
    PartyPlan twoCopies;twoCopies.catches[10203]=2;
    for(auto& u:book.units)twoCopies.original.insert(u.uid);
    assert(twoCopies.missing(book).at(10203)==2);
    add(10203,3);assert(twoCopies.missing(book).at(10203)==1);
    add(10203,3);assert(twoCopies.missing(book).empty());
    std::filesystem::remove(e.file);std::filesystem::remove(dir);
}
static void testTraitData(){
    Controls ui;
    auto& book=ui.book;auto& art=ui.art;
    assert(book.load("data"));art.load("data");
    assert(art.profiles.size()==580 && art.traitDesc.size()==139);
    std::map<std::wstring,int> holders;
    for(const auto& [id,entry]:book.entries){
        const auto& st=art.profiles.at(id);
        std::set<std::wstring> seen;
        for(const auto& t:st.traits){
            assert(!art.traitDesc.at(t).empty() && seen.insert(t).second);
            ++holders[t];
        }
    }
    assert(holders.size()==art.traitDesc.size() && holders.at(L"火之破防大")==47);
    for(const auto& [trait,count]:holders){
        int total=0;
        for(const auto& [key,e]:book.entries){
            const auto& t=art.profiles.at(key).traits;
            const bool base=std::find(t,t+3,trait)!=t+3;
            const bool either=base || std::find(t+3,t+6,trait)!=t+6;
            assert(ui.fits(key,e,trait)==either);
            assert(ui.fits(key,e,trait,1)==base);
            assert(ui.fits(key,e,trait,2)==either);
            total+=either;
        }
        assert(total==count);
    }
    constexpr Species id=Book::offset+263;
    assert(book.name(id)==L"微笑蜥蜴" && art.catalogNumbers.at(id)==L"084" && art.innateSkill.at(id)==L"气息");
    const auto& st=art.profiles.at(id);
    assert(ui.fits(id,book.entries.at(id),L"２次行动") && !ui.fits(id,book.entries.at(id),L"火之破防",1));
    const wchar_t* expected[]={L"连续×4",L"狂战士",L"带电体质",L"2次行动",L"火之破防大",L"全体攻击"};
    for(int j=0;j<6;++j)assert(st.traits[j]==expected[j]);
    assert(st.cap[4]==630 && art.traitDesc.at(L"狂战士").find(L"混乱")!=std::wstring::npos);
    assert(art.traitDesc.at(L"带电体质").find(L"自身麻痹")!=std::wstring::npos);
    auto fire=[&](const Profiles::Stats& stats,bool large,int level){
        return rateMove(stats,art.abilities.at(L"火焰气息"),{85,L"火焰气息"},{L"气息",85},large,level).trait;
    };
    assert(fire(st,false,99).empty() && fire(st,true,1)==L"火之破防大");
    Profiles::Stats sample{};
    sample.traits[1]=L"火之破防大";sample.traits[5]=L"火之秘诀";
    assert(fire(sample,false,19).empty() && fire(sample,false,20)==L"火之破防大");
    sample.traits[1].clear();
    assert(fire(sample,true,59).empty() && fire(sample,true,60)==L"火之秘诀");
    for(auto t:{L"医术师",L"神圣疗愈",L"款待",L"恢复秘诀"}){
        sample.traits[0]=t;
        auto heal=rateMove(sample,art.abilities.at(L"贝霍玛拉"),{1,L"贝霍玛拉"},{L"全体恢复",1},false);
        assert(heal.role==0 && heal.trait==(sample.traits[0]==L"恢复秘诀"?L"恢复秘诀":L""));
    }
}
static void testRankedTrees(){
    Book b;assert(b.load("data"));b.activeSlot=1;
    constexpr Species target=10263,dragon=10015,slime=10003,bird=10054,fSlime=10021,fDragon=10044;
    const auto& recipes=b.entries.at(target).recipes;
    assert(recipes.size()==3 && !b.matches(recipes[0],dragon,slime));
    assert(b.matches(recipes[0],dragon,fSlime) && b.matches(recipes[0],slime,fDragon));
    assert(b.matches(recipes[1],10160,10046) && b.matches(recipes[2],dragon,bird));
    int families=0;
    for(const auto& [id,e]:b.entries)for(const auto& r:e.recipes)if(r.parents.empty()){
        auto [a,c]=b.familyPair(r,[&](Species x,Species){return x==id?INT_MIN:1;});
        assert(a && c && b.matches(r,a,c));
        assert(b.entries.at(a).rank==r.rank || b.entries.at(c).rank==r.rank);
        ++families;
    }
    assert(families==252);
    Snapshot stock{};field::Pins wishes;wishes.counts[target]=1;HuntAccess access;SkillContext ctx;
    for(const auto& [id,e]:b.entries)stock.inventory[id]={Record::unseen,0};
    for(auto id:{slime,dragon})stock.inventory[id].owned=1;
    b.chosen[target]=0;b.refresh(stock,wishes,&ctx);
    assert(!b.plan.actions.back().stocked && b.plan.unmet && b.plan.familyRanks.size()==1);
    assert(b.availability(recipes[0],&stock).find(L"F")!=std::wstring::npos);
    Trail tree;tree.build(b,stock,wishes,ctx,access,target);
    // Two G parents cannot produce the target directly. An F intermediate is legal.
    assert(!tree.check(b,stock,wishes,access,&ctx)[0].materials);
    if(tree.nodes.size()>1){
        assert(tree.nodes.size()>3);
        assert(b.matches(recipes[0],tree.nodes[1].id,tree.nodes[tree.nodes[1].end].id));
    }
    stock.inventory[fSlime].owned=1;b.refresh(stock,wishes,&ctx);
    assert(b.plan.actions.back().stocked && b.plan.actions.back().right==fSlime);
    tree.build(b,stock,wishes,ctx,access,target);
    assert(tree.nodes.size()==3 && tree.nodes[2].id==fSlime);
    tree.nodes[2].id=slime; // A bad pre-fix pin must never prompt this pairing.
    auto old=tree.check(b,stock,wishes,access,&ctx);
    assert(!old[0].materials && old[0].action.find(L"配方不符")!=std::wstring::npos);
    b.chosen.clear();stock.inventory[fSlime].owned=0;stock.inventory[bird].owned=1;
    b.dirty=true;b.refresh(stock,wishes,&ctx);
    assert(b.plan.actions.back().recipe==2 && b.plan.actions.back().stocked);
    tree.build(b,stock,wishes,ctx,access,target);
    assert(tree.nodes.size()==3 && tree.nodes[1].id==dragon && tree.nodes[2].id==bird);
    Individual u;u.uid=31;u.species=dragon;u.level=10;u.skills={{L"a",100}};
    auto v=u;v.uid=32;v.species=bird;v.skills={{L"b",99}};b.units={u,v};
    ctx.talents[L"ab"].kind=SkillNode::combine;ctx.talents[L"ab"].inputs={L"a",L"b"};
    ctx.talents[L"a"].maxSp=100;ctx.talents[L"b"].maxSp=100;
    tree.nodes[0].keep={L"ab"};
    auto state=tree.check(b,stock,wishes,access,&ctx);
    assert(!state[0].materials && state[0].points.at(L"ab").find(L"差 1 SP")!=std::wstring::npos);
    b.units[1].skills[0].sp=100;assert(tree.check(b,stock,wishes,access,&ctx)[0].materials);
    assert(tree.follow(b,ctx,target,0,b.units,{L"a",L"b"}));
    assert(tree.nodes[1].preferred==31 && tree.nodes[2].keep.front()==L"b");
    auto extra=v;extra.species=10014;extra.uid=33;extra.skills={{L"a",100}};
    stock.inventory[10014].owned=1;b.units.push_back(extra);
    wishes.monsterSkills[target]={L"ab"};
    tree.build(b,stock,wishes,ctx,access,target);
    assert(tree.nodes.size()==3 && tree.nodes[2].preferred==32 && tree.nodes[1].keep.front()==L"a");
    assert(tree.check(b,stock,wishes,access,&ctx)[0].materials);
    b.units.back().skills={{L"ab",0}};tree.build(b,stock,wishes,ctx,access,target);
    assert(tree.nodes[2].preferred==33 && tree.nodes[2].keep.front()==L"ab");
    b.units.back().reserved=true;tree.build(b,stock,wishes,ctx,access,target);
    assert(tree.nodes[2].preferred==32);
    {
        Book real;Profiles profiles;assert(real.load("data"));profiles.load("data");real.activeSlot=1;
        Snapshot inventory{};field::Pins build;build.counts[target]=1;
        build.monsterSkills[target]={L"火之精髓",L"智力提升２",L"ＭＰ提升２"};
        auto seed=[&](Species id,const wchar_t* key){
            Individual copy;copy.uid=id;copy.level=10;copy.species=id;copy.synced=true;copy.party=3;
            copy.skills={{key,0}};real.units.push_back(copy);inventory.inventory[id]={Record::recruited,1};
        };
        seed(10045,L"智力提升１");seed(10203,L"火之心");seed(10027,L"妖精");seed(10160,L"ＭＰ提升１");
        Trail selected;
        selected.build(real,inventory,build,profiles.skillCtx,access,target);
        assert(selected.nodes.size()==7 && selected.nodes[0].keep==build.monsterSkills.at(target));
        std::set<std::wstring> sources;
        for(int j=0;j<7;++j){
            const auto& n=selected.nodes[j];
            if(n.end==j+1)sources.insert(n.keep.begin(),n.keep.end());
            else{
                const auto& ways=real.entries.at(n.id).recipes;
                assert(std::any_of(ways.begin(),ways.end(),[&](const Recipe& r){
                    return real.matches(r,selected.nodes[j+1].id,selected.nodes[selected.nodes[j+1].end].id);
                }));
            }
        }
        assert(sources.size()==3 && sources.contains(L"火之心") && sources.contains(L"智力提升１") && sources.contains(L"ＭＰ提升１"));
        real.units.clear();inventory.inventory.clear();
        seed(10084,L"防御");seed(10003,L"史莱姆源力");seed(10157,L"ＭＰ提升１");
        seed(10045,L"智力提升１");seed(10203,L"火之心");
        selected.build(real,inventory,build,profiles.skillCtx,access,target);
        auto checked=selected.check(real,inventory,build,access,&profiles.skillCtx);
        assert(selected.nodes.size()==9 && checked[0].sources.size()==3);
        assert(std::none_of(checked.begin(),checked.end(),[](auto& row){return row.invalid || row.unverified;}));
        assert(checked[selected.nextIndex(checked)].materials);
        real.chosen[target]=1;
        access.places={{10160,L"east"},{10046,L"west"}};
        selected.build(real,inventory,build,profiles.skillCtx,access,target);
        checked=selected.check(real,inventory,build,access,&profiles.skillCtx);
        assert(checked[0].unverified && !checked[0].materials && selected.nodes.size()==3);
        Controls ui;ui.itinerary=selected;ui.book=real;ui.pins=build;ui.frozen=std::make_shared<Snapshot>(inventory);
        ui.art.skillCtx=profiles.skillCtx;
        auto compare=[&](){ui.desk.invoke(ui,{{},TrailDesk::matchSkills,0,{}});};
        ui.book.parentIds[{10132,10045}]={10045};compare();
        assert(ui.desk.noMatch && ui.itinerary.nodes.size()==3 && !ui.desk.alternative);
        ui.book.parentIds.clear();compare();
        assert(ui.desk.alternative && ui.itinerary.nodes.size()==9 && ui.book.chosen==real.chosen);
        assert(!ui.trailFixed && ui.pins.monsterSkills==build.monsterSkills && !ui.trailTrial);
        int variants=0;
        for(auto& arch:StageGuide::archetypes())for(auto& slot:arch.slots)if(slot.speciesAt(0)==target){
            ++variants;
            auto names=slot.skillsAt(0);
            assert(std::wstring(names[0])==L"气息" && !std::wstring(names[1]).starts_with(L"智力"));
        }
        assert(variants==3);
        auto stats=profiles.profiles.at(target);
        auto breath=[&](bool large){
            return rateMove(stats,profiles.abilities.at(L"火焰气息"),{85,L"火焰气息"},{L"气息",85},large);
        };
        int value=breath(false).value;
        stats.cap[5]+=900;
        assert(breath(false).value==value && breath(false).trait.empty() && breath(true).trait==L"火之破防大");
        using D=TrailDesk;
        auto edit=[&](D::Command cmd,int index=0,const std::wstring& key=L""){ui.desk.invoke(ui,{{},cmd,index,key});};
        ui.art.talentInfo=profiles.talentInfo;
        edit(D::changeSkill,0,L"智力提升２");edit(D::changeSkill,0,L"气息");
        assert(ui.pins.monsterSkills==build.monsterSkills && ui.itinerary.nodes[0].keep.back()==L"气息");
        edit(D::undo);edit(D::undo);assert(ui.itinerary.nodes.size()==9);
        edit(D::chooseRecipe,1);
        assert(ui.desk.pendingEdit && ui.itinerary.nodes.size()==9);
        edit(D::discardPreview);
        assert(!ui.desk.pendingEdit && ui.itinerary.nodes.size()==9);
        edit(D::chooseRecipe,1);edit(D::applyPreview);
        assert(ui.itinerary.nodes.size()>=3 && ui.itinerary.nodes[1].id==10160 &&
               ui.itinerary.nodes.at(ui.itinerary.nodes[1].end).id==10046);
        edit(D::undo);
        ui.itinerary.focus=1;
        assert(ui.itinerary.compatible(real,1,10015));
        auto other=ui.itinerary.nodes[ui.itinerary.nodes[1].end].id;
        edit(D::swapParent,10015);
        assert(ui.desk.pendingEdit && ui.itinerary.nodes[1].id!=10015);
        edit(D::applyPreview);
        assert(ui.itinerary.nodes[1].id==10015 && ui.itinerary.nodes[ui.itinerary.nodes[1].end].id==other);
        assert(ui.itinerary.nodes[0].end==int(ui.itinerary.nodes.size()));
        edit(D::undo);assert(ui.itinerary.nodes.size()==9 && !ui.desk.changed(ui));
    }
    Book synth;Snapshot s{};synth.activeSlot=1;
    for(Species id=1;id<=7;++id){
        synth.entries[id].rank=id<=4?"E":id<7?"D":"C";
        s.inventory[id]={Record::recruited,id<=4?1:0};
    }
    auto pair=[&](Species id,Species a,Species c){Recipe r;r.parents={a,c};synth.entries[id].recipes.push_back(r);};
    pair(5,1,2);pair(6,3,4);pair(7,5,6);
    auto results=Trail::upgrades(synth,s,{});
    assert(results.size()==3 && results[0].nodes.front().id==7 && results[0].nodes.size()==7);
    assert(results[0].nodes[1].end==4 && results[0].nodes[4].end==7);
    synth.reserves[4]=1;assert(Trail::upgrades(synth,s,{}).size()==1);
    synth.reserves.clear();synth.entries[6].recipes[0].parents={1,3};
    assert(Trail::upgrades(synth,s,{}).size()==2);
    s.inventory[1].owned=2;assert(Trail::upgrades(synth,s,{}).size()==3);
    std::cout<<"252 ranked recipes, Raptile, skill caps and three-pair upgrades OK\n";
}
static void testScarceMaterials(){
    Book b;Profiles art;assert(b.load("data"));art.load("data");b.activeSlot=1;
    for(Species id:{10023u,10033u,10063u,10106u})assert(b.precious(id));
    for(Species id:{10132u,10133u,10401u})assert(!b.precious(id));
    Snapshot s{};field::Pins goals;HuntAccess access;
    for(Species id:{10003u,10004u,10043u,10084u,10137u}){
        Individual u;u.uid=id;u.species=id;u.synced=true;u.party=3;u.level=10;u.size=1;
        u.skills={{art.innateSkill.at(id),0}};b.units.push_back(u);
        s.inventory[id]={Record::recruited,1};
    }
    for(Species id:{10012u,10063u,10084u,10139u,10273u})access.places[id]=L"已开放";
    goals.counts[10073]=1;goals.monsterSkills[10073]={L"全体恢复",L"智力提升３",L"神圣"};
    b.chosen[10073]=0;
    Trail t;
    auto build=[&](Species root){
        b.dirty=true;b.refresh(s,goals,&art.skillCtx);
        t.build(b,s,goals,art.skillCtx,access,root,true);
        assert(t.nodes.size()>1);
        auto state=t.check(b,s,goals,access,&art.skillCtx);
        for(const auto& check:state)assert(!check.invalid);
    };
    // Unknown, absent, and held metal slimes must all lose to an ordinary route.
    for(int copies:{-1,0,1,2}){
        if(copies>=0)s.inventory[10063]={Record::recruited,copies};
        build(10073);
        assert(t.nodes[0].keep==goals.monsterSkills.at(10073));
        auto use=t.remaining(b,t.check(b,s,goals,access,&art.skillCtx));
        assert(!use.rare && use.pairs==7 && use.stock==5 && use.unknown==3 && !use.hunts);
        for(const auto& n:t.nodes)assert(!b.precious(n.id));
        for(Species member:{10280u,10015u,10129u}){
            auto it=std::find_if(t.nodes.begin(),t.nodes.end(),[&](const auto& n){return n.id==member;});
            assert(it!=t.nodes.end() && std::find(it->keep.begin(),it->keep.end(),L"全体恢复")!=it->keep.end());
            if(member==10129)assert(it->note.find(L"技能未接入")==std::wstring::npos);
        }
        build(10129);
        for(const auto& n:t.nodes)assert(!b.precious(n.id));
    }
    // One known, non-party carrier joins a long mixed wild/stock route. Keep
    // the original pairing and all three skills, including the innate one.
    {
        auto addUnit=[&](Species id,uint32_t uid,int party,std::wstring skill,int points){
            Individual u;u.uid=uid;u.species=id;u.synced=true;u.party=party;u.level=11;u.size=1;
            u.skills={{std::move(skill),points}};b.units.push_back(u);
            s.inventory[id]={Record::recruited,s.lookup(id).owned.value_or(0)+1};
        };
        addUnit(10027,45,3,L"妖精",10);
        addUnit(10045,1,3,L"智力提升１",0);
        addUnit(10041,1340,1,L"智力提升２",200);
        access.breeding=true;
        build(10073);
        const auto& ctx=art.skillCtx;
        auto checks=[&](){return t.check(b,s,goals,access,&ctx);};
        auto pos=[&](Species id){
            auto it=std::find_if(t.nodes.begin(),t.nodes.end(),[&](const auto& n){return n.id==id;});
            assert(it!=t.nodes.end());return int(it-t.nodes.begin());
        };
        auto st=checks();
        auto use=t.remaining(b,st);
        assert(use.pairs==8 && !use.rare && use.stock==6 && use.unknown==3);
        assert(st.front().sources.at(L"神圣")==L"本种固有技能" && !st.front().unverified);
        for(auto& row:st)assert(!row.invalid && !row.unverified && row.uid!=1340);
        assert(t.nodes[1].id==10043 && t.nodes[t.nodes[1].end].id==10280);
        for(Species id:{10129u,10015u,10280u}){
            auto& keep=t.nodes[pos(id)].keep;
            assert(keep.size()==2 && std::find(keep.begin(),keep.end(),L"智力提升２")!=keep.end() &&
                std::find(keep.begin(),keep.end(),L"全体恢复")!=keep.end());
        }
        int bubble=pos(10041),candle=pos(10045),plant=pos(10027);
        auto chain=t.trace(st,0,L"智力提升３");
        assert(chain.contains(candle) && chain.contains(bubble) && chain.contains(pos(10129)) && !chain.contains(plant));
        auto healing=t.trace(st,0,L"全体恢复");
        assert(healing.contains(pos(10129)) && !healing.contains(candle) && !healing.contains(bubble));
        assert(t.trace(st,0,L"神圣")==std::set<int>{0});
        b.findUnit(1)->unspentSp=14;
        TrailWork tasks;tasks.refresh(b,art,t,st,access);
        assert(tasks.sp==85 && tasks.earn==71 && tasks.counts[TrailWork::invest]==1);
        assert(tasks.counts[TrailWork::verify]>=3 && tasks.counts[TrailWork::hunt]==0);
        assert(st[candle].uid==1 && st[plant].uid==45 && !st[bubble].ready && !st[bubble].materials);
        assert(st[candle].action==L"差 85 SP");
        // Both UIDs still exist, but a protected individual is no longer
        // available. Recheck the actual pair, not just the saved IDs.
        assert(st[bubble].alternative==1340);
        b.findUnit(45)->reserved=true;st=checks();
        assert(st[bubble].candidate==1340 && st[candle].deferred && st[plant].deferred);
        b.findUnit(45)->reserved=false;
        b.findUnit(1)->skills[0].sp=85;
        st=checks();assert(st[bubble].materials);
        // The same fixed tree must advance if the new individual actually carries the skill.
        auto oldUnits=b.units;auto oldStock=s;
        std::erase_if(b.units,[](const auto& u){return u.uid==1 || u.uid==45;});
        s.inventory[10045].owned=s.inventory[10027].owned=0;
        addUnit(10041,2000,3,L"智力提升２",0);
        st=checks();use=t.remaining(b,st);
        assert(st[bubble].uid==2000 && st[candle].covered && st[plant].covered && use.pairs==7);
        b.findUnit(2000)->skills.clear();st=checks();
        // Both planned parents disappeared. The party still has the exact
        // talent, so do not send the player back to catch those parents.
        assert(st[bubble].candidate==1340 && !st[bubble].ready && st[candle].deferred && st[plant].deferred);
        b.findUnit(1340)->reserved=true;st=checks();
        assert(!st[bubble].ready && st[bubble].checkSkills && !st[candle].covered && !st[plant].covered);
        b.findUnit(1340)->reserved=false;
        addUnit(10280,2001,3,L"智力提升２",190);
        b.findUnit(2001)->skills.push_back({L"全体恢复",0});
        st=checks();
        assert(st[bubble].covered && !st[0].materials && st[pos(10280)].action==L"差 10 SP");
        b.findUnit(2001)->skills[0].sp=200;
        st=checks();assert(st[0].materials && st[pos(10280)].action.empty());
        b.units=std::move(oldUnits);s=std::move(oldStock);
        b.findUnit(1)->reserved=true;
        build(10073);st=checks();
        assert(st[0].unresolved.contains(L"智力提升３") && !st[0].unresolved.contains(L"神圣"));
        assert(st[0].unresolved.at(L"智力提升３")==pos(10012) &&
               st[pos(10012)].unresolved.contains(L"智力提升１"));
        for(auto& row:st)assert(row.uid!=1 && row.uid!=1340);
    }
    // A deliberately requested metal child still needs both copies.
    build(10023);assert(t.nodes.size()==3 && t.nodes[1].id==10063 && t.nodes[2].id==10063);
    s.inventory[10063].owned=1;
    auto checked=t.check(b,s,goals,access,&art.skillCtx);
    assert(checked[1].ready!=checked[2].ready);
    auto use=t.remaining(b,checked);
    assert(use.pairs==1 && use.stock==1 && use.rare==2 && use.firstRare==1 && use.hunts==1 && !use.unknown);
    s.inventory[10063].owned=0;
    TrailWork duplicate;duplicate.refresh(b,art,t,t.check(b,s,goals,access,&art.skillCtx),access);
    assert(duplicate.cost.hunts==2 && duplicate.tasks.size()==1 && duplicate.tasks.front().quantity==2);
    // Two unconfirmed occurrences of the same species must remain distinguishable.
    auto pending=t.check(b,s,goals,access,&art.skillCtx);
    pending[1].unknown=pending[2].unknown=true;
    duplicate.refresh(b,art,t,pending,access);
    assert(duplicate.counts[TrailWork::verify]==2 && duplicate.tasks.size()==2);
    assert(duplicate.tasks[0].node==1 && duplicate.tasks[1].node==2);
    assert(duplicate.tasks[0].title.ends_with(L"1/2") && duplicate.tasks[1].title.ends_with(L"2/2"));
    assert(duplicate.tasks[0].detail.ends_with(b.name(10023)));
    s.inventory[10063].owned=1;
    s.inventory[10023]={Record::recruited,1};
    use=t.remaining(b,t.check(b,s,goals,access,&art.skillCtx));
    assert(!use.pairs && !use.stock && !use.rare && !use.hunts);
    s.inventory.erase(10023);
    // Species-bound recipes including rare parents remain selectable.
    b.chosen[10401]=1;build(10401);
    assert(t.nodes[1].id==10021 && t.nodes[t.nodes[1].end].id==10063);
    assert(b.chosen.at(10073)==0 && b.chosen.at(10401)==1);
    std::cout<<"Common ingredients, inherited healing, scarce copies and explicit metal goals OK\n";
}
static void testBreedLevels(){
    using P=BreedLevels;
    assert(P::bonus(20)==1 && P::bonus(29)==1 && P::bonus(30)==2 && P::bonus(39)==2 && P::bonus(40)==3);
    assert(P::minimum(2)==30 && P::minimum(3)==40 && P::minimum(5)==60 && P::minimum(20)==200);
    assert(P::minimum(10,true)==100 && P::minimum(10)==110 && P::minimum(17)==180);
    assert(P::plan(3,true,20,0,20,0).phase==P::met && P::plan(3,true,25,0,15,0).phase==P::met);
    assert(P::plan(3,true,10,1,10,1).phase==P::training); // max(+1,+1), not their sum
    assert(P::plan(3,true,15,1,15,0).phase==P::met && P::plan(3,true,10,0,10,2).phase==P::met);
    assert(P::plan(3,true,10,-1,10,0).phase==P::incomplete && P::plan(3,true,20,-1,20,0).phase==P::met);
    assert(P::plan(3,true,1,3,100,0).missing==9);
    assert(P::plan(20,true,50,10,50,0).phase==P::preview && P::plan(20,true,50,10,60,0).phase==P::met);
    for(int target:{2,3,5,20})for(int base=0;base<=target;++base)
        for(int a=1;a<=100;++a)for(int b=1;b<=100;++b){
            const auto p=P::plan(target,true,a,base,b,0);
            const auto rev=P::plan(target,true,b,0,a,base);
            assert(p.phase==rev.phase && p.left==rev.right && p.right==rev.left);
            const bool met=std::min(a,b)>=10 && base+P::bonus(a+b)>=target;
            assert((p.phase==P::met)==met);
            if(p.phase==P::training){
                assert(p.left>=std::max(10,a) && p.right>=std::max(10,b) && std::max(p.left,p.right)<=100);
                assert(p.left+p.right==std::max(p.first,std::max(a,10)+std::max(b,10)));
                assert(p.left+p.right-a-b==p.missing && p.missing>0);
            }
        }
    std::cout<<"Same-species plus levels, unknowns, disputed high-level thresholds and balanced level goals OK\n";
}
static void testTreeWorkbench(const std::filesystem::path& root,const CLSID& png,bool pictures=true){
    Controls ui;ui.offline=true;ui.directory=root/L"workbench";
    assert(std::filesystem::create_directory(ui.directory));
    auto& b=ui.book;
    assert(b.load("data"));ui.art.load("data");b.activeSlot=1;
    auto snap=std::make_shared<Snapshot>();ui.frozen=snap;
    for(auto id:{10073u,10280u,10015u,10012u,10027u,10004u})snap->inventory[id]={Record::seen,0};
    auto& ex=ui.exploration;ex.sync(b,ui.directory);ex.manual=true;ex.breeding=true;ex.time=2;
    ex.open={L"大树地区 · 拧拧台地",L"原木地区 · 盛夏海岸",L"枯木地区 · 干巴荒野"};
    auto& d=ui.desk;auto& t=ui.itinerary;
    using D=TrailDesk;
    auto draw=[&](const wchar_t* save=nullptr,int width=1024,int height=600){
        Bitmap screen(width,height);
        {Graphics g(&screen);d.paint(ui,g,width,height);}
        if(save && pictures)assert(screen.Save(save,&png)==Ok);
        for(auto& link:d.links)if(link.rect.w>0 && link.rect.h>0){
            assert(link.rect.x>=0 && link.rect.y>=0 && link.rect.x+link.rect.w<=width && link.rect.y+link.rect.h<=height);
        }
        for(auto i:d.visible)for(auto j:d.visible)if(i<j && t.nodes[i].depth==t.nodes[j].depth)
            assert(std::abs(d.points[i].Y-d.points[j].Y)>=D::cardH);
    };
    auto invoke=[&](D::Command cmd,int i=0,std::wstring key=L""){d.invoke(ui,{{},cmd,i,key});draw();};
    auto visible=[&](D::Command cmd){return std::any_of(d.links.begin(),d.links.end(),[&](auto& l){return l.cmd==cmd;});};
    auto append=[](Trail& tree,Species id,int parent,int end){
        auto& n=tree.nodes.emplace_back();n.id=id;n.parent=parent;n.end=end;
        if(parent>=0)n.depth=tree.nodes[parent].depth+1;
        n.note=L"配种";
    };
    const std::vector<std::wstring> full={L"全体恢复",L"智力提升３",L"神圣"};
    ui.pins.counts[10073]=1;ui.pins.monsterSkills[10073]=full;
    ui.populate();ui.act(Controls::trailOpen,10073);draw();
    assert(t.loadout()==full && t.depth()==Trail::complete && visible(D::aimMenu));
    // The first screen of a deep plan must show the goal and both parents
    // without zooming the entire tree down to unreadable card sizes.
    assert(t.nodes.size()>2 && t.nodes[t.nodes[1].end].end==int(t.nodes.size()));
    for(int i:{0,1,t.nodes[1].end}){
        auto box=d.card(i);
        assert(box.y>=d.view.y && box.y+box.h<=d.view.y+d.view.h);
    }
    auto original=t;
    invoke(D::locate,1);assert(visible(D::skillPlan));
    invoke(D::skillPlan);assert(!t.focus && t.samePlan(original));
    for(const auto& key:full)assert(std::any_of(d.links.begin(),d.links.end(),[&](auto& link){
        return link.cmd==D::highlight && link.index==0 && link.key==key;
    }));
    invoke(D::highlight,0,full[1]);
    assert(d.traceKey==full[1] && !d.traceFrom && visible(D::endTrace) && visible(D::skillPlan));
    invoke(D::endTrace);invoke(D::back);
    d.resetView=true;draw();
    {
        // A progress change is local to the desk, never a journal navigation.
        const auto initial=ex;
        const auto here=t.focus;
        d.autoFit=false;d.dx+=19;d.dy-=9;
        float px=d.dx,py=d.dy,z=d.scale;
        invoke(D::showTasks);invoke(D::progress);
        assert(d.progressPanel && d.tasksOpen && ui.trailView && !ui.progressOrigin && !ui.exploring);
        assert(visible(D::applyProgress) && !visible(D::openTask) && !visible(D::selectNode));
        invoke(D::setProgressTime,1);invoke(D::progressBreed);
        invoke(D::progressRegion,0);invoke(D::progressAll);
        assert(ex.time==initial.time && ex.breeding==initial.breeding && ex.open==initial.open);
        assert(d.progressPanel->draft.regionSelected(0));
        draw(L"build/tree-progress.png");invoke(D::back);
        assert(!d.progressPanel && d.tasksOpen && ex.time==initial.time && ex.open==initial.open);
        assert(d.dx==px && d.dy==py && d.scale==z && t.focus==here && t.samePlan(original));
        invoke(D::showTasks);invoke(D::section,4);invoke(D::progress);
        invoke(D::setProgressTime,1);invoke(D::progressRegion,0);
        invoke(D::progressAll);invoke(D::progressStory);invoke(D::setProgressLimit,0);
        invoke(D::applyProgress);
        assert(ui.trailView && !d.progressPanel && d.page.tab==4 && !ui.progressOrigin);
        assert(t.samePlan(original) && d.dx==px && d.dy==py && d.scale==z && d.checkedAccess==ex.access(true));
        assert(ex.regionSelected(0) && ex.time==1 && ex.limit==0 && ex.logCleared);
        Exploration loaded;loaded.sync(b,ui.directory);
        assert(loaded.regionSelected(0) && !loaded.time && loaded.limit==0 && loaded.logCleared);
        invoke(D::progress);invoke(D::progressStory);
        d.progressPanel->draft.file=ui.directory/L"other.txt";
        invoke(D::applyProgress);
        assert(!d.progressPanel && ex.logCleared && !std::filesystem::exists(ui.directory/L"other.txt"));
        auto real=ex.file;ex.file=ui.directory/L"not-a-folder"/L"progress.txt";
        invoke(D::progress);invoke(D::progressStory);invoke(D::applyProgress);
        assert(d.progressPanel && d.progressPanel->failed && ex.logCleared);
        invoke(D::cancelProgress);ex=initial;assert(ex.file==real);ex.persist();
        d.page={};d.history.clear();d.message.clear();d.resetView=true;draw();
    }
    invoke(D::aimMenu);
    assert(visible(D::chooseStep));
    invoke(D::chooseStep,70,L"神圣");
    assert(d.pendingEdit && visible(D::applyPreview) && d.pendingEdit->route.nodes.size()==1 && t.samePlan(original));
    draw(L"build/tree-compare.png");
    invoke(D::back);assert(!d.pendingEdit && t.samePlan(original));
    invoke(D::changeDepth,Trail::speciesOnly);invoke(D::applyPreview);
    assert(t.depth()==Trail::speciesOnly && t.nodes.front().keep.empty() && t.loadout()==full && !d.changed(ui));
    invoke(D::skillPlan);assert(!visible(D::highlight) && visible(D::editor) && visible(D::aimMenu));
    invoke(D::undo);assert(t.samePlan(original));
    invoke(D::chooseStep,70,L"神圣");invoke(D::applyPreview);
    assert(t.depth()==Trail::practical && t.aim.move==L"贝霍玛拉" && t.aim.sp==70 && d.planWork.cost.hunts==1);
    assert(t.loadout()==full && t.nodes.front().keep.size()==1 && !d.changed(ui));
    auto preview=t;
    auto undoCount=d.revisions.size();
    invoke(D::progress);invoke(D::progressRegion,4);invoke(D::progressAll);
    if(d.progressPanel->draft.regionSelected(4))invoke(D::progressAll);
    invoke(D::applyProgress);
    assert(!d.progressPanel && d.revisions.size()==undoCount && preview.samePlan(t) &&
           !d.progressNotice.empty() && !d.planWork.cost.hunts && ui.pins.monsterSkills.at(10073)==full);
    invoke(D::progress);invoke(D::progressRegion,4);invoke(D::progressAll);invoke(D::applyProgress);
    assert(d.planWork.cost.hunts==1 && preview.samePlan(t) && !ui.trailFixed);
    invoke(D::pin);assert(ui.trailFixed && !ui.trailError);
    Trail saved;assert(saved.load(ui.trailPath,b) && saved.samePlan(t) && saved.aim.full==full);
    invoke(D::progress);invoke(D::setProgressTime,0);invoke(D::applyProgress);
    assert(ui.trailFixed && ui.storedTrail.samePlan(saved) && saved.samePlan(t) && !d.progressPanel);
    invoke(D::changeDepth,Trail::complete);invoke(D::applyPreview);
    assert(t.loadout()==full && t.nodes.front().keep==full && ui.storedTrail.samePlan(saved) && !ui.trailFixed &&
           t.aim.sp==30 && t.aim.tree==L"全体恢复");
    invoke(D::undo);assert(ui.trailFixed && t.samePlan(saved));
    auto add=[&](Species id,uint32_t uid,int party,std::vector<LearnedSkill> skills){
        Individual u;u.species=id;u.uid=uid;u.party=party;u.level=11;u.size=1;
        u.skills=std::move(skills);u.synced=true;u.unspentSp=14;b.units.push_back(u);
        auto& row=snap->inventory[id];row.owned=row.owned.value_or(0)+1;
    };
    add(10073,501,3,{{L"神圣",60}});
    b.dirty=true;ui.populate();draw();
    assert(d.checks[0].ready && !d.planWork.achieved && d.planWork.sp==10 && !d.planWork.earn);
    assert(d.planWork.progress.find(L"可直接加点")!=std::wstring::npos);
    assert(d.planWork.trainable.empty());
    b.findUnit(501)->unspentSp=3;b.dirty=true;ui.populate();draw();
    assert(d.planWork.trainable.at(501).value==70 && d.planWork.earn==7);
    invoke(D::showTasks);assert(visible(D::queueTraining));invoke(D::queueTraining);
    assert(ui.trainer.manualTrainees.size()==1 && ui.trainer.manualTrainees[0].skillTree==L"神圣");
    auto goalText=ui.trainer.manualTrainees.front();
    Individual check=*b.findUnit(501);check.unspentSp=10;
    assert(goalText.progressText(check).find(L"可点至 70 SP")!=std::wstring::npos);
    check.skills[0].sp=70;
    assert(goalText.progressText(check).find(L"已达 70 SP")!=std::wstring::npos);
    invoke(D::queueTraining);assert(ui.trainer.manualTrainees.size()==1);
    invoke(D::viewTraining);assert(!ui.trailView && ui.trainingView);
    ui.act(Controls::back);assert(ui.trailView && d.tasksOpen);
    invoke(D::showTasks);
    b.findUnit(501)->skills[0].sp=70;b.dirty=true;ui.populate();draw();
    assert(d.planWork.achieved && d.planWork.tasks.empty());
    invoke(D::pin);assert(!ui.trailFixed);
    ui.pins={};b.units.clear();snap->inventory[10073].owned=0;
    add(10027,45,3,{{L"妖精",10},{L"光之防护",0}});
    add(10027,1320,2,{{L"妖精",10},{L"光之防护",5}});
    add(10004,30,3,{{L"暗之心",10}});
    assert(TrailWork::identify(b,*b.findUnit(45)).find(L"光之防护 0")!=std::wstring::npos);
    assert(TrailWork::identify(b,*b.findUnit(1320)).find(L"光之防护 5")!=std::wstring::npos);
    b.dirty=true;ui.populate();
    // A stale pairing should have a shortcut from the root to the verification list.
    Trail stale;
    append(stale,10073,-1,3);append(stale,10015,0,2);append(stale,10015,0,3);
    ui.startTrail(stale,false,false);draw();
    assert(d.checks[0].invalid && visible(D::taskFilter));
    invoke(D::taskFilter,TrailWork::verify);
    assert(d.tasksOpen && d.taskKind==TrailWork::verify && visible(D::openTask));
    invoke(D::showTasks);assert(!d.tasksOpen);
    Trail multi;
    append(multi,10280,-1,5);append(multi,10015,0,2);append(multi,10012,0,5);
    append(multi,10027,2,4);append(multi,10004,2,5);
    ui.startTrail(multi,false,false);draw();
    assert(d.checks[2].materials && d.planWork.counts[TrailWork::breed]==1);
    invoke(D::showTasks);assert(d.tasksOpen && visible(D::openTask));
    draw(L"build/tree-tasks.png");invoke(D::openTask,0);assert(!d.tasksOpen && t.focus==2);
    draw(L"build/tree-parents.png",1366,810);
    invoke(D::openCatch,2);assert(visible(D::useCatch));invoke(D::useCatch);
    assert(d.pendingEdit && d.pendingEdit->work.cost.pairs==1 && d.planWork.cost.pairs==2);
    ex.open.clear();draw();assert(!d.pendingEdit->barrier.empty() && !visible(D::applyPreview));
    invoke(D::applyPreview);assert(t.nodes.size()==5 && d.pendingEdit);
    ex.open.insert(L"原木地区 · 盛夏海岸");draw();invoke(D::applyPreview);
    assert(t.nodes.size()==3 && t.nodes[2].id==10012 && d.checks[2].catchable());
    invoke(D::undo);assert(t.samePlan(multi));
    b.findUnit(45)->level=6;b.findUnit(1320)->level=9;b.dirty=true;ui.populate();draw();
    assert(d.planWork.trainable.at(45).value==10);
    invoke(D::showTasks);invoke(D::queueTraining);invoke(D::showTasks);
    assert(ui.trainer.manualTrainees.size()==1 && ui.trainer.manualTrainees[0].uid==45 &&
           ui.trainer.manualTrainees[0].kind==TraineeGoal::goalLevel);
    b.findUnit(45)->level=11;b.findUnit(1320)->level=11;b.dirty=true;ui.populate();
    t.nodes[2].keep={L"全体恢复"};d.checks.clear();invoke(D::openCatch,2);
    assert(!visible(D::useCatch));invoke(D::useCatch);assert(!d.pendingEdit);
    t.nodes[2].keep.clear();d.checks.clear();invoke(D::locate,3);invoke(D::seeUnits);
    assert(visible(D::protectUnit));invoke(D::protectUnit,45);
    assert(b.findUnit(45)->reserved && d.checks[3].uid==1320);
    invoke(D::protectUnit,45);assert(!b.findUnit(45)->reserved);
    invoke(D::pickUnit,1320);invoke(D::applyPreview);assert(d.checks[3].uid==1320);
    b.findUnit(1320)->party=1;b.dirty=true;ui.populate();draw();
    assert(!d.checks[3].ready && !d.checks[2].materials && d.checks[3].action==L"指定个体不可用");
    b.findUnit(1320)->party=2;
    t.nodes[1].id=10027;t.nodes[3].preferred=45;
    auto st=t.check(b,*snap,ui.pins,ui.trailAccess(),&ui.art.skillCtx);
    assert(st[1].uid==1320 && st[3].uid==45);
    // A monster that is hard to breed should show precisely which two units to level.
    Trail big;
    append(big,10355,-1,3);append(big,10003,0,2);append(big,10003,0,3);
    big.nodes[1].note=big.nodes[2].note=L"可捕获";
    b.units.clear();snap->inventory.clear();ui.pins={};
    snap->inventory[10355]={Record::seen,0};snap->inventory[10003]={Record::seen,0};
    ex.manual=ex.breeding=true;ex.open.insert(L"枯木地区 · 干巴荒野");
    b.dirty=true;ui.populate();ui.startTrail(big,false,false);draw();
    auto syncStock=[&](){b.dirty=true;ui.populate();draw();};
    assert(d.checks[0].plusPlan && d.checks[0].plusPlan->phase==BreedLevels::preparing);
    assert(!d.planWork.counts[TrailWork::verify] && d.planWork.counts[TrailWork::hunt]==2);
    assert(d.planWork.tasks.size()==1 && d.planWork.tasks[0].detail.find(L"每对合计 40 级")!=std::wstring::npos);
    add(10003,601,3,{});add(10003,602,3,{});
    auto& first=*b.findUnit(601);auto& second=*b.findUnit(602);
    first.level=12;second.level=16;first.plus=second.plus=0;syncStock();
    assert(!d.checks[0].materials && d.checks[0].plusPlan->missing==12 && d.planWork.levels==12);
    assert(!d.planWork.counts[TrailWork::verify] && d.planWork.counts[TrailWork::train]==2);
    assert(d.planWork.trainable.at(601).value==20 && d.planWork.trainable.at(602).value==20);
    assert(t.nextStep(b,d.checks).find(L"Lv.20")!=std::wstring::npos);
    draw(L"build/tree-levels.png",1340,786);
    invoke(D::showTasks);invoke(D::queueTraining);
    int raised=0;
    for(const auto& target:ui.trainer.manualTrainees)
        if((target.uid==601 || target.uid==602) && target.kind==TraineeGoal::goalLevel && target.targetValue==20)++raised;
    assert(raised==2);invoke(D::showTasks);
    first.level=25;second.level=14;syncStock();
    assert(d.planWork.levels==1 && d.planWork.trainable.size()==1 && d.planWork.trainable.at(602).value==15);
    second.level=15;syncStock();
    assert(d.checks[0].materials && !d.planWork.levels && d.planWork.counts[TrailWork::breed]==1);
    ex.breeding=false;syncStock();
    assert(!d.checks[0].materials && d.checks[0].action==L"先确认配种解锁");
    ex.breeding=true;first.level=second.level=10;first.plus=-1;syncStock();
    assert(!d.checks[0].materials && d.planWork.counts[TrailWork::verify] && d.planWork.trainable.empty());
    first.plus=2;syncStock();assert(d.checks[0].materials);
    second.reserved=true;syncStock();assert(!d.checks[0].materials && d.planWork.trainable.empty());
    invoke(D::progress);invoke(D::progressBreed);
    b.activeSlot=2;ui.syncTrail();assert(!d.progressPanel && ui.itinerary.nodes.empty());
    std::filesystem::remove_all(ui.directory);
    std::cout<<"Tree depth, spell milestone, catch preview, task list, role and same-name parent protection OK\n";
}
static void testTreeNavigation(const std::filesystem::path& root,const CLSID& png,bool pictures=true){
    Controls ui;ui.offline=true;ui.directory=root/L"tree-nav";
    assert(std::filesystem::create_directory(ui.directory));
    assert(ui.book.load("data"));ui.art.load("data");
    ui.tab=Controls::dex;ui.populate();
    using D=TrailDesk;
    auto& d=ui.desk;auto& p=d.picker;
    auto draw=[&](const wchar_t* file=nullptr,int w=1366,int h=810){
        Bitmap b(w,h);
        {Graphics g(&b);d.paint(ui,g,w,h);}
        if(file && pictures)assert(b.Save(file,&png)==Ok);
        if(p.active)for(const auto& l:d.links){
            auto r=l.rect;
            assert(r.x>=0 && r.y>=0 && r.x+r.w<=w && r.y+r.h<=h && r.w>0 && r.h>0);
            assert(d.hit(r.x+r.w/2,r.y+r.h/2)==&l);
        }
    };
    auto invoke=[&](D::Command cmd,int index=0){d.invoke(ui,{{},cmd,index,{}});};
    // These are also direct launcher destinations. No prior goal or synced save is required.
    ui.openPage(Controls::openTreeRanch);draw();
    assert(p.active && p.group==TrailPicker::ranch && ui.itinerary.nodes.empty());
    p.query=L"史莱姆";p.restart();draw();
    invoke(D::manageRanch);assert(!ui.trailView && ui.inRanch() && ui.ranchQuery==L"史莱姆");
    ui.act(Controls::showReserves);ui.act(Controls::back);draw();
    assert(ui.trailView && p.active && p.group==TrailPicker::ranch && p.query==L"史莱姆");
    invoke(D::cancelBrowse);assert(!ui.trailView && ui.tab==Controls::dex);
    ui.openPage(Controls::openTreeTeam);draw(L"build/tree-team.png");
    assert(p.active && p.group==TrailPicker::team && p.teams.stage && p.teams.members.size()==4);
    draw(L"build/tree-team-small.png",1024,600);
    invoke(D::teamStyle,2);invoke(D::teamTier,2);draw();
    invoke(D::manageTeam);assert(ui.inAdvisor() && ui.stageView && ui.stageArchIdx==2 && ui.stageTierIdx==2);
    ui.act(Controls::trailHome);draw();
    assert(p.active && p.group==TrailPicker::team && p.teams.arch==2 && p.teams.tier==2);
    invoke(D::pickGroup,TrailPicker::ranch);draw();
    assert(p.query==L"史莱姆");
    invoke(D::clearFind);invoke(D::cancelBrowse);
    ui.openPage(Controls::openTreePage);
    assert(ui.trailView && p.active && ui.itinerary.nodes.empty());
    draw(L"build/tree-finder.png");
    assert(p.results.size()==580);
    draw(L"build/tree-finder-small.png",1024,600);
    invoke(D::pickRank,3);draw();
    assert(!p.results.empty());
    for(auto id:p.results)assert(ui.book.entries.at(id).rank=="E");
    invoke(D::pickPage,1);draw();assert(p.row==p.perPage);
    invoke(D::clearFind);
    p.query=L"危笑蜥蜴";p.restart();draw(L"build/tree-find-name.png");
    assert(p.picked()==10263 && p.results.size()==1);
    assert(ui.art.catalogNumbers.at(10263)==L"084");
    for(auto q:{L"084",L"84",L"No.084",L"#263",L"气息"}){
        p.query=q;p.restart();draw();
        assert(std::find(p.results.begin(),p.results.end(),Species(10263))!=p.results.end());
    }
    p.query=L"84";p.restart();draw();
    invoke(D::pickTarget,10263);draw(L"build/tree-preview.png");
    assert(!p.active && ui.itinerary.nodes.front().id==10263 && ui.pins.counts.empty());
    assert(ui.itinerary.nodes.size()>=3);
    invoke(D::returnResults);draw();
    assert(p.query==L"84" && p.picked()==10263);
    invoke(D::resumeCurrent);draw();
    invoke(D::section,2);invoke(D::browse);draw();
    invoke(D::cancelBrowse);draw();
    assert(d.page.tab==2 && ui.itinerary.nodes.front().id==10263);
    invoke(D::browse);p.query=L"#29";p.restart();draw();
    assert(p.picked()==10029);
    invoke(D::pickTarget,10029);draw();
    assert(d.recent.size()==1 && ui.itinerary.nodes.front().id==10029);
    invoke(D::browse);draw(L"build/tree-recent.png");invoke(D::resumeRecent);
    assert(d.page.tab==2 && ui.itinerary.nodes.front().id==10263);
    invoke(D::locate,1);invoke(D::section,1);draw();
    auto branch=ui.itinerary.nodes[1].id;
    assert(std::any_of(d.links.begin(),d.links.end(),[&](auto& l){return l.cmd==D::openInspected && l.index==int(branch);}));
    d.page.scroll=40;draw();
    auto oldX=d.dx,oldY=d.dy,oldScale=d.scale;int oldScroll=d.page.scroll;
    invoke(D::openInspected,int(branch));draw(L"build/tree-branch.png");
    assert(d.previousTree()>=0 && ui.itinerary.nodes.front().id==branch);
    assert(ui.itinerary.upstream.contains(10263) && ui.itinerary.nodes.size()>=3);
    assert(std::none_of(ui.itinerary.nodes.begin(),ui.itinerary.nodes.end(),[](const auto& n){return n.id==10263;}));
    invoke(D::redo);draw();
    assert(d.previousTree()>=0 && ui.itinerary.nodes.front().id==branch);
    assert(std::none_of(ui.itinerary.nodes.begin(),ui.itinerary.nodes.end(),[](const auto& n){return n.id==10263;}));
    invoke(D::back);draw();
    assert(ui.itinerary.nodes.front().id==10263 && ui.itinerary.focus==1 && d.page.tab==1 &&
           d.page.scroll==oldScroll && oldX==d.dx && oldY==d.dy && oldScale==d.scale);
    invoke(D::root);invoke(D::section,2);
    invoke(D::leave);assert(!ui.trailView && ui.tab==Controls::dex && !ui.selected);
    ui.act(Controls::trailFind);draw();assert(p.active && p.fromJournal);
    invoke(D::cancelBrowse);assert(!ui.trailView && ui.tab==Controls::dex);
    ui.act(Controls::trailFind);draw();invoke(D::resumeCurrent);draw();
    assert(ui.trailView && !p.active && d.page.tab==2);
    invoke(D::leave);
    ui.act(Controls::trailHome);assert(ui.trailView && !p.active && d.page.tab==2);
    draw();invoke(D::applySkills);draw();
    assert(ui.pins.counts.at(10263)==1 && std::filesystem::exists(ui.directory/L"targets.txt"));
    invoke(D::browse);invoke(D::pickGroup,TrailPicker::tracked);draw();
    assert(p.picked()==10263 && p.results.size()==1);
    invoke(D::cancelBrowse);invoke(D::leave);
    ui.book.activeSlot=1;ui.syncTrail();
    assert(d.recent.empty() && ui.itinerary.nodes.empty());
    // No preferred goal: entering the desk should not pick the first numeric ID.
    ui.pins.counts[10029]=1;ui.book.priority=0;
    ui.act(Controls::trailHome);draw();
    assert(p.active && p.group==TrailPicker::tracked && p.results.size()==2);
    invoke(D::pickTarget,10263);invoke(D::pin);
    assert(ui.trailFixed && ui.storedTrail.nodes.front().keep.empty());
    // A pin is a snapshot. Changing tracked talents must not silently redirect the
    // explicit goal link to that snapshot or write through to the old route.
    ui.pins.monsterSkills[10263]={L"气息"};ui.book.dirty=true;ui.populate();
    ui.act(Controls::trailOpen,10263);draw();
    assert(!ui.trailFixed && ui.itinerary.nodes.front().keep==ui.pins.monsterSkills.at(10263));
    assert(ui.storedTrail.nodes.front().keep.empty());
    invoke(D::saved);draw();
    assert(ui.trailFixed && ui.itinerary.nodes.front().keep.empty());
    invoke(D::goal,10263);draw();
    assert(!ui.trailFixed && !d.changed(ui));
    invoke(D::pin);assert(ui.trailFixed);
    invoke(D::resumeRecent);draw();
    assert(!ui.trailFixed && ui.itinerary.nodes.front().keep.empty());
    invoke(D::leave);ui.pins.monsterSkills.erase(10263);ui.pins.counts.erase(10029);
    ui.book.activeSlot=0;ui.syncTrail();
    ui.act(Controls::showAdvisor);ui.act(Controls::stageToggle);ui.act(Controls::stageSlot,1);
    {Bitmap b(Controls::width,Controls::height);Graphics g(&b);ui.paint(g);}
    assert(std::any_of(ui.hits.begin(),ui.hits.end(),[](auto h){return h.action==Controls::trailStagePreview;}));
    ui.act(Controls::trailStagePreview);draw();
    assert(d.proposal && ui.itinerary.nodes.front().keep.size()==1 && ui.itinerary.loadout().size()==3 &&
           ui.itinerary.depth()==Trail::practical && !ui.pins.monsterSkills.contains(10263));
    ui.act(Controls::trailHunt);assert(ui.trailView && d.progressPanel && d.progressPanel->draft.file.empty());
    invoke(D::progressRegion,0);invoke(D::progressAll);invoke(D::applyProgress);draw();
    assert(!d.progressPanel && ui.trailSettings().regionSelected(0) && !ui.trailAccess().estimated);
    assert(ui.trailView && ui.stageView && ui.stageSlotIdx==1);
    invoke(D::leave);assert(ui.inAdvisor() && ui.stageView && ui.stageTierIdx==0);
    ui.openPage(Controls::openTreeTeam);invoke(D::teamStyle,0);invoke(D::teamTier,0);draw();
    const auto member=p.teams.members.at(1);
    const auto goals=ui.pins.counts;
    invoke(D::pickMember,1);draw();
    assert(!p.active && p.returnable && d.proposal && ui.itinerary.nodes.front().id==member.id &&
           member.skills.size()==3 && ui.itinerary.loadout()==member.skills && ui.pins.counts==goals &&
           ui.itinerary.nodes.front().keep==std::vector<std::wstring>{member.skills[0]} && ui.itinerary.aim.move==member.primary);
    invoke(D::back);draw();
    assert(p.active && p.group==TrailPicker::team && p.row==1 && p.teams.tier==0 && p.teams.arch==0);
    invoke(D::pickGroup,TrailPicker::ranch);draw();invoke(D::progress);
    assert(d.progressPanel && ui.trailView);invoke(D::back);draw();
    assert(ui.trailView && !d.progressPanel && p.active && p.group==TrailPicker::ranch);
    std::filesystem::remove_all(ui.directory);
    std::cout<<"Tree entry without a profile, search, keyboard selection, resume and explicit tracking OK\n";
}
static void testOfflineNavigation(){
    Controls c;c.offline=true;
    c.publishFlat();
    assert(!c.flatMap && !c.flatView);
    c.tab=Controls::dex;c.query=L"多拉奇";c.trailView=true;
    c.frozen=std::make_shared<Snapshot>();
    assert(std::wstring_view(c.treeReturnLabel()).find(L"图鉴")!=std::wstring_view::npos);
    c.act(Controls::trailReturn);
    assert(!c.trailView && c.frozen && c.tab==Controls::dex && c.query==L"多拉奇");
    c.treeIsRoot=c.trailView=true;c.desk.picker.active=true;
    assert(std::wstring_view(c.treeReturnLabel())==L"关闭合成树");
    c.act(Controls::trailReturn);
    assert(!c.trailView && !c.frozen && !c.desk.picker.active && !c.treeIsRoot);
    c.offline=false;c.trailView=true;c.dismiss(false);
    assert(c.trailView); // in-game F10 can resume the desk
}
int main(int argc,char** argv){
    const std::string_view suite=argc==2?argv[1]:"";
    if(suite=="--lineup"){
        GdiplusStartupInput input;ULONG_PTR token{};
        if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
        const auto root=std::filesystem::temp_directory_path()/(L"dqm4-lineup-"+std::to_wstring(GetCurrentProcessId()));
        assert(std::filesystem::create_directory(root));
        const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        testLineup(root,&png);std::filesystem::remove(root);
        GdiplusShutdown(token);return 0;
    }
    if(suite=="--pan"){
        GdiplusStartupInput input;ULONG_PTR token{};
        if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
        testMetalHunter(nullptr,true);
        GdiplusShutdown(token);
        return 0;
    }
    if(argc>2 || (argc==2 && suite!="--quick" && suite!="--tree" && suite!="--curve"))return 2;
    testCurveTravel();
    if(suite=="--curve")return 0;
    testRosterRegression();
    testRegionalWildSkills();
    testTraitData();
    testOfflineNavigation();
    testTrail();
    testParentBudgets();
    if(argc>1){testMetalHunter();testTrailStock();testPractice();testPlanManagement();}
    if(suite=="--quick")return 0;
    if(suite=="--tree"){
        testSkillAllocation();testCoInheritanceAndCrossGoal();testRankedTrees();
        GdiplusStartupInput input;ULONG_PTR token{};
        if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
        const auto root=std::filesystem::temp_directory_path()/(L"dqm4-tree-"+std::to_wstring(GetCurrentProcessId()));
        assert(std::filesystem::create_directory(root));
        testScarceMaterials();testTreeNavigation(root,{},false);testTreeWorkbench(root,{},false);testPartyPoints(root);testTeamBuild(root);testTeamUpgrade();
        testTeamHome(root);testLineup(root);
        testFieldActions();
        std::filesystem::remove(root);
        GdiplusShutdown(token);
        return 0;
    }
    testBuildFit();
    testRankedTrees();
    testHunting();
    testParties();
    testShortBuilds();
    testRanchAdvice();
    testSkillAllocation();testBreedLevels();
    testCoInheritanceAndCrossGoal();
    GdiplusStartupInput input;ULONG_PTR token{};
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
    {
        Controls c;
        auto root=std::filesystem::temp_directory_path()/(L"dqm4-controls-"+std::to_wstring(GetCurrentProcessId()));
        assert(std::filesystem::create_directory(root));
        c.directory=root;
        assert(c.book.load("data"));c.art.load("data");
        assert(c.art.banner);
        for(auto [w,h]:{std::pair{1280,720},std::pair{1366,768},std::pair{1920,1080},std::pair{3840,2160}}){
            for(float dpi:{.75f,1.f,1.25f,1.5f,2.f}){
                float z=Controls::fitZoom(dpi,w,h-40);
                assert(z<=dpi && int(z*Controls::width)<=w-30 && int(z*Controls::height)<=h-70);
            }
        }
        auto s=std::make_shared<Snapshot>();
        s->inventory={{1,{Record::recruited,2}},{2,{Record::unseen,0}},{3,{Record::seen,0}}};
        s->visible={{1,"史莱姆骑士",.3f,.5f},{2,"小恶魔",.5f,.5f},{2,"小恶魔",.6f,.5f},
                    {3,"龙",.75f,.4f},{4,"史莱姆",.25f,.5f}};
        c.frozen=s;c.populate();assert(c.ids.size()==4);
        const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        testMetalHunter(&png);testTrailStock(&png);testPractice(&png);testPlanManagement(&png);
        testScarceMaterials();testTreeNavigation(root,png);testTreeWorkbench(root,png);testPartyPoints(root,&png);testTeamBuild(root,&png);testTeamUpgrade(&png);
        testTeamHome(root,&png);testLineup(root,&png);
        testFieldActions(&png);
        auto render=[&](const wchar_t* path,float scale=1.f){
            Bitmap image(int(Controls::width*scale),int(Controls::height*scale));
            { Graphics g(&image);g.ScaleTransform(scale,scale);c.paint(g); }
            assert(image.Save(path,&png)==Ok);
            for(auto hit:c.hits)assert(hit.rect.x+hit.rect.w<=Controls::width && hit.rect.y+hit.rect.h<=Controls::height);
        };
        {
            Bitmap view(620,188);
            {
                Graphics canvas(&view);configure(canvas);canvas.Clear(Color(0xff324558));
                Panel panel;panel.box={321,17,274,144};panel.total=2;
                panel.rows={{L"杀戮机器",L"0 / 1",false},{L"史莱姆",L"2 / 2",true}};
                paintPanel(canvas,panel);
                field::Card need{{10004,"多拉奇",.5f,.5f,12},true,1,1,0};
                need.rank="B";
                field::Card other{{10003,"史莱姆",.5f,.5f,7},false,0,0,3};
                other.rank="G";
                paintCards(canvas,{{need,{25,18,220,62},130,98},{other,{105,111,158,36},177,164}});
            }
            assert(view.Save(L"build/field-ui.png",&png)==Ok);
        }
        {
            using namespace treasure;
            Frame f{};f.count=5;
            f.items[0]={1,Kind::pot,Reward::medal,State::available,.22f,.42f,12};
            f.items[1]={2,Kind::chest,Reward::unknown,State::available,.76f,.42f};
            f.items[2]={3,Kind::crate,Reward::other,State::available,.65f,.7f};
            f.items[3]={4,Kind::root,Reward::unknown,State::available,.25f,.82f,24};
            f.items[4]={5,Kind::flower,Reward::unknown,State::available,.75f,.82f,16};
            std::vector<field::Card> rows;
            field::appendObjects(rows,f,0,false);assert(rows.empty());
            field::appendObjects(rows,f,1,false);assert(rows.size()==1 && rows[0].medal);
            rows.clear();field::appendObjects(rows,f,2,false);assert(rows.size()==2 && !rows[1].medal);
            rows.clear();field::appendObjects(rows,f,0,true);assert(rows.size()==2 && rows[0].plant==1 && rows[1].plant==2);
            rows.clear();field::appendObjects(rows,f,2,true);assert(rows.size()==4);
            Bitmap view(560,200);
            {Graphics g(&view);g.Clear(Color(0xff25344a));configure(g);
             text(g,L"原野探索标记预览   /   模拟数据",19,10,400,14,soft,true);
             paintCards(g,arrange(rows,560,200));}
            assert(view.Save(L"build/containers.png",&png)==Ok);
            f.items[0].state=State::collected;rows.clear();field::appendObjects(rows,f,1,false);assert(rows.empty());
            f.count=2;
            f.items[0]={6,Kind::pickup,Reward::medal,State::available,.5f,.5f,8};
            f.items[1]={7,Kind::searchable,Reward::medal,State::available,.2f,.5f,10};
            field::appendObjects(rows,f,1,false);
            filterField(rows,Options{},0,false,false);
            auto markers=arrange(rows,1280,720,{},5,true,true);
            assert(markers.size()==2 && markers.front().card.icon==L"★" && markers.back().card.icon==L"★");
            assert(markers.front().card.actor.label.find("拾取")!=std::string::npos);
            f.items[0].state=f.items[1].state=State::collected;
            rows.clear();field::appendObjects(rows,f,1,false);assert(rows.empty());
        }
        c.act(Controls::inc,1); c.act(Controls::inc,2);
        assert(c.pins.counts.at(1)==3 && c.pins.counts.at(2)==1);
        render(L"build/nearby.png");
        c.act(Controls::goals);assert(c.ids.size()==2);
        render(L"build/goals.png");
        c.act(Controls::dec,1);c.act(Controls::remove,2);
        assert(c.pins.counts.at(1)==2 && !c.pins.counts.contains(2));
        c.act(Controls::settings);render(L"build/settings.png");
        {
            auto hasAction=[&](int action){
                return std::any_of(c.hits.begin(),c.hits.end(),[&](auto h){return h.action==action;});
            };
            assert(c.opts.ringMinutes==30 && !c.adjusting() && !hasAction(Controls::ringSlider));
            c.navigate(VK_DOWN);c.navigate(VK_RIGHT);c.navigate(VK_RETURN);
            assert(c.adjusting());
            render(L"build/settings-game.png");
            assert(hasAction(Controls::curveSlider) && hasAction(Controls::ringSlider));
            assert(!hasAction(Controls::wikiToggle) && !hasAction(Controls::editTags));
            for(auto scale:{ringScale,curveScale}){
                for(int v=0;v<=scale.limit;++v)assert(scale.valueAt(scale.position(v))==v);
                assert(scale.valueAt(-300)==0 && scale.valueAt(800)==scale.limit);
            }
            c.act(Controls::setCurvePct,6);
            c.act(Controls::setRingMinutes,0);
            Options saved;saved.load(root/L"display.ini");
            assert(saved.ringMinutes==0 && saved.curvePct==6 && !c.ringLink.view && !c.flatView);
            render(L"build/settings-ring.png");
            c.draggingSlider=Controls::ringSlider;
            c.previewAdjustment(ringScale.position(13));
            assert(c.cooldownValue()==13 && c.opts.ringMinutes==0);
            c.finishAdjustment(false);
            assert(c.cooldownValue()==0);
            c.act(Controls::setRingMinutes,7);
            c.act(Controls::setRingMinutes,31);
            saved.load(root/L"display.ini");
            assert(saved.ringMinutes==7 && c.opts.ringMinutes==7);
            render(L"build/settings-game-small.png",.75f);
            c.navigate(VK_DOWN);c.navigate(VK_DOWN);c.navigate(VK_RIGHT);
            assert(c.opts.curvePct==7 && c.opts.ringMinutes==7);
            c.navigate(VK_DOWN);c.navigate(VK_DOWN);c.navigate(VK_LEFT);
            assert(c.opts.curvePct==7 && c.opts.ringMinutes==6);
            c.act(Controls::displayPage);
            c.act(Controls::reset);
            saved.load(root/L"display.ini");
            assert(saved.ringMinutes==6 && saved.curvePct==7);
            c.act(Controls::gamePage);
            c.act(Controls::setRingMinutes,30);
            c.act(Controls::setCurvePct,100);
            c.act(Controls::displayPage);
            assert(c.opts.ringMinutes==30 && c.opts.curvePct==100);
            std::cout<<"Display and game tabs, sliders, keyboard, reset and offline isolation OK\n";
        }
        {
            field::Card need{{10004,"多拉奇",.25f,.42f,12},true,1,1,0};
            field::Card other{{10003,"史莱姆",.37f,.5f,7},false,0,0,3};
            field::Card complete{{10129,"妖精史莱姆",.6f,.5f,7},false,0,2,2};
            field::Card unseen{{10005,"未收集",.72f,.5f,7},true,0,0,0};
            std::vector<field::Card> rows{need,other,complete,unseen};
            auto filtered=[&](int m,bool peek=false){
                auto copy=rows;
                Options opt;opt.mode=m;
                filterField(copy,opt,10004,peek,false);return copy;
            };
            assert(filtered(Options::smart).size()==2);
            assert(filtered(Options::materials).size()==1);
            assert(filtered(Options::collect).size()==2);
            assert(filtered(Options::all).size()==4 && filtered(Options::smart,true).size()==4);
            assert(filtered(Options::explore).empty() && filtered(Options::quiet,true).empty());
            rows[0].shortage=0;rows[0].owned=1;rows[0].uncollected=false;
            assert(filtered(Options::materials).empty() && filtered(Options::smart).size()==1);
            rows[0].shortage=1;rows[0].owned=0;
            assert(filtered(Options::materials).size()==1);
            auto busy=filtered(Options::smart);
            auto duplicate=busy[0];duplicate.actor.x=.85f;busy.push_back(duplicate);
            assert(arrange(busy,1280,720,{},5,true,true).size()==2);
            auto mixed=arrange(busy,1280,720,{},1,false,true);
            assert(mixed.size()==3 && mixed[0].card.actor.species==10004);
            assert(std::count_if(mixed.begin(),mixed.end(),[](const auto& l){return l.card.format==1;})==2);
            {
                auto nearSide=busy[0];nearSide.actor.x=.12f;nearSide.actor.y=.5f;
                auto farCenter=busy[0];farCenter.actor.x=.5f;farCenter.actor.y=.3f;
                auto merged=arrange({nearSide,farCenter},1280,720,{},5,true,true);
                assert(merged.size()==1 && std::abs(merged[0].card.actor.x-.12f)<.001f);
            }
            TagStability stability;
            for(auto now:{0,100,120}){
                auto frame=busy;stability.filter(frame,7,now);
                assert(frame.size()==(now==120?3u:0u));
            }
            stability.filter(busy,8,300);assert(busy.empty());
            Completion notice;Snapshot stock{};
            std::map<Species,int> goals{{10004,1}};std::map<Species,std::string> titles{{10004,"多拉奇"}};
            stock.inventory[10004].owned=0;notice.update(1,10,stock,goals,titles);
            stock.inventory[10004].owned=1;notice.update(1,100,stock,goals,titles);
            assert(!notice.message.empty());notice.update(1,2100,stock,goals,titles);assert(notice.message.empty());
            stock.inventory[10004].owned=0;notice.update(1,3000,stock,goals,titles);
            stock.inventory[10004].owned=1;notice.update(2,4000,stock,goals,titles);assert(notice.message.empty());
            treasure::Frame f{};f.count=2;
            f.items[0]={9,treasure::Kind::root,treasure::Reward::unknown,treasure::State::available,.2f,.5f,54};
            f.items[1]={10,treasure::Kind::flower,treasure::Reward::unknown,treasure::State::available,.8f,.4f,12};
            rows.clear();field::appendObjects(rows,f,0);
            auto explore=filtered(Options::explore);
            assert(explore.size()==2 && explore[0].format==1 && explore[1].format==2);
            assert(filtered(Options::materials).empty());
            f.items[0].state=f.items[1].state=treasure::State::collected;
            rows.clear();field::appendObjects(rows,f,2);assert(rows.empty());
            c.act(Controls::editTags);c.act(Controls::editTag,Species(Tag::root));
            c.act(Controls::tagFormat,0);c.act(Controls::tagSize,2);c.act(Controls::tagOpacity,0);
            c.act(Controls::limitTags,2);c.act(Controls::peekKey,1);c.act(Controls::rankTags);c.act(Controls::mergeTags);
            Options loaded;loaded.load(root/L"display.ini");
            assert(loaded.cap==2 && loaded.key==1 && loaded.rank && !loaded.merge);
            assert(loaded.style(Tag::root).format==0 && loaded.style(Tag::flower).format==2);
            assert(loaded.style(Tag::root).size==2 && loaded.style(Tag::root).opacity==0);
            c.act(Controls::restoreTag);c.act(Controls::editTag,Species(Tag::newMonster));
            render(L"build/settings-tags.png");render(L"build/settings-tags-small.png",.75f);
            c.act(Controls::editTags);c.act(Controls::reset);c.act(Controls::nearby);
            c.act(Controls::quickMode);assert(c.quickOpen);render(L"build/quick-field.png");
            c.navigate(VK_DOWN);c.navigate(VK_RETURN);assert(!c.quickOpen && c.opts.mode==Options::materials);
            c.act(Controls::settings);c.act(Controls::reset);render(L"build/settings.png");
            std::cout<<"Field presets, completion, clutter cap, merging, stability, plant states and tag preferences OK\n";
        }
        c.navigate(VK_DOWN); // settings tabs
        c.navigate(VK_DOWN);
        c.navigate(VK_RIGHT);
        c.navigate(VK_RETURN);
        assert(c.opts.mode==1);
        c.navigate(VK_NEXT);assert(c.tab==Controls::nearby);
        c.navigate(VK_PRIOR);assert(c.tab==Controls::settings);
        c.act(Controls::display);
        c.act(Controls::mode+2);c.act(Controls::size+2);c.act(Controls::side);c.act(Controls::alpha);c.act(Controls::list);
        Options o;o.load(root/L"display.ini");
        assert(o.mode==2 && o.size==2 && o.side==0 && o.opacity==0 && !o.enabled && !o.list);
        c.act(Controls::reset);o.load(root/L"display.ini");
        assert(o.mode==0 && o.size==1 && o.side==1 && o.opacity==2 && o.list && o.enabled);
        std::ofstream(root/L"display.ini")<<"2 1 0 1 0";
        o.load(root/L"display.ini");assert(o.enabled && o.mode==2 && !o.list && o.ringMinutes==30);
        assert(c.book.load("data"));assert(c.book.entries.size()==580);
        size_t total=0;for(auto& [id,e]:c.book.entries)total+=e.recipes.size();
        assert(total==850);
        c.pins={};c.book.dirty=true;
        c.act(Controls::dex);assert(c.ids.size()==580);
        assert(c.art.profiles.size()==580);
        assert(c.art.matches(10003,L"电击秘诀"));
        c.act(Controls::medals);assert(c.ids.size()==36);
        c.act(Controls::onlyPots);assert(c.ids.size()==9);
        c.act(Controls::setSpotSource+1);assert(c.ids.size()==2);
        c.act(Controls::setSpotSource+2);assert(c.ids.size()==7);
        render(L"build/pots.png");
        c.act(Controls::setSpotSource+0);c.act(Controls::onlyPots);assert(c.ids.size()==36);
        c.act(Controls::trackSpot,4);c.act(Controls::setSpotSource+1);assert(c.ids.size()==21);
        render(L"build/medals.png");
        {
            using namespace treasure;
            Frame f{};f.count=3;
            f.items[0]={1,Kind::pot,Reward::medal,State::available,.25f,.7f,12};
            f.items[1]={2,Kind::chest,Reward::unknown,State::available,.5f,.6f,21};
            f.items[2]={3,Kind::pot,Reward::medal,State::collected,.6f,.5f,3};
            assert(c.updateScan(true,f,{1,3,2,5,0,1}) && c.stars==1 && c.questions==1);
            assert(!c.updateScan(true,f,{1,3,2,5,0,1}));
            render(L"build/medals-live-demo.png");
            assert(c.updateScan(false,f,{}) && !c.stars && !c.questions);
        }
        c.act(Controls::setSpotSource+2);assert(c.ids.size()==15);
        c.tracked=0;c.readMedals();assert(c.tracked==4);
        c.spotQuery=L"沉船";c.populate();assert(c.ids.size()==8);
        c.act(Controls::setSpotSource+0);assert(c.ids.size()==10);
        c.act(Controls::mode+2);
        c.act(Controls::next);assert(c.page==1 && c.opts.mode==2);
        c.act(Controls::prev);assert(c.page==0 && c.opts.mode==2);
        o.load(root/L"display.ini");assert(o.mode==2);
        c.act(Controls::mode);assert(c.page==0);
        auto renderButtons=[&](){
            Bitmap buffer(Controls::width,Controls::height);Graphics canvas(&buffer);c.paint(canvas);
        };
        auto press=[&](int x,int y){
            renderButtons();
            for(auto h:c.hits){
                auto b=h.rect;
                if(x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h){c.act(h.action,h.id);return;}
            }
            assert(false);
        };
        press(740,510);assert(c.medalFocus && c.notifyMedals);
        press(740,510);assert(!c.medalFocus);
        press(536,405);assert(c.containerMode==0);
        press(591,405);assert(c.containerMode==1);
        press(650,405);assert(c.containerMode==2);
        c.containerMode=0;c.readMedals();assert(c.containerMode==2 && c.showPlants);
        press(730,405);assert(!c.showPlants);
        c.showPlants=true;c.readMedals();assert(!c.showPlants);
        press(730,405);assert(c.showPlants);
        press(390,200);assert(c.tracked==5);
        press(555,510);assert(!c.notifyMedals);
        press(390,200);assert(!c.tracked);
        c.readMedals();assert(!c.notifyMedals && !c.tracked);
        c.spotQuery=L"不存在的地点";c.populate();assert(c.ids.empty());
        render(L"build/medal-empty.png");
        press(233,355);assert(c.spotQuery.empty() && c.ids.size()==36);
        c.spotQuery=L"沉船";c.populate();
        press(310,105);assert(c.tab==Controls::dex && c.ids.size()==580);
        press(96,155);assert(c.tab==Controls::skills && c.skillIds.size()==318);
        c.skillQuery=L"混沌术士";c.populate();assert(c.skillIds.size()>=1);
        assert(c.art.talentOrder.at(c.skillIds.front())==L"混沌术士");
        c.skillQuery.clear();c.populate();
        press(265,155);assert(c.filterOpen && c.skillFilter==0 && c.skillIds.size()==318);
        render(L"build/skill-filter.png");
        assert((c.sourceCounts==std::array<int,5>{318,232,25,54,7}));
        press(648,387);assert(c.filterOpen && c.skillIds.size()==7);
        press(744,520);assert(!c.filterOpen && c.skillIds.size()==7);
        render(L"build/skill-reward.png");
        c.act(Controls::next);assert(c.page==1);
        press(265,155);press(754,353);assert(c.skillIds.size()==25 && !c.page);
        press(265,155);render(L"build/skill-random.png");
        press(265,155);press(526,386);assert(c.skillIds.size()==54);
        press(648,353);assert(c.skillIds.size()==232);
        c.skillQuery=L"史莱姆源力";c.populate();
        assert(!c.skillIds.empty() && c.sourceCounts[1]==int(c.skillIds.size()));
        press(648,387);assert(c.skillIds.empty() && c.sourceCounts[1]>0);
        press(520,520);assert(c.filterOpen && !c.skillFilter && c.skillQuery==L"史莱姆源力" && !c.skillIds.empty());
        c.skillQuery.clear();c.populate();
        press(640,448);assert(c.skillState()==1 && c.skillIds.empty());
        press(745,448);assert(c.skillState()==2 && c.skillIds.size()==318);
        press(520,520);press(744,520);assert(!c.filterOpen && !c.skillState() && c.skillIds.size()==318);
        press(265,155);press(601,171);press(579,297);
        assert(c.skillEffect==1 && c.skillScope==1 && c.skillIds.size()==34);
        const auto heals=c.skillIds;
        assert(c.skillMatches[heals.front()].wild && !c.skillMatches[heals.front()].delayed);
        assert(c.skillMatchLine(heals.front()).find(L"26 MP")!=std::wstring::npos);
        assert(c.skillMatchLine(heals.back()).find(L"下回合")!=std::wstring::npos);
        for(size_t i=0;i<c.art.talentOrder.size();++i){
            const auto& ti=c.art.talentInfo.at(c.art.talentOrder[i]);
            unsigned mask=0;
            for(size_t j=0;j<ti.steps.size();++j){
                const auto& name=ti.steps[j].effect;
                if(name==L"贝霍玛拉" || name==L"贝霍玛曾" || name==L"治愈之雨")mask|=1u<<j;
            }
            assert(c.skillMatches[i].mask==mask);
            assert((std::find(heals.begin(),heals.end(),int(i))!=heals.end())==(mask!=0));
        }
        render(L"build/skill-healing-filter.png");
        press(645,352);assert(c.skillIds.size()==size_t(c.sourceCounts[1]) && c.sourceCounts[0]==34);
        press(525,354);press(642,448);assert(c.skillIds.empty() && c.stateCounts[0]==34);
        press(526,448);press(744,520);assert(!c.filterOpen && c.skillIds==heals);
        render(L"build/skill-healing.png");
        press(385,155);assert(c.sortOpen && !c.filterOpen);
        render(L"build/skill-sort.png");
        press(530,297);
        assert(!c.sortOpen && c.skillSort==Controls::leastSP && c.skillScope==1 && c.skillEffect==1);
        assert(c.art.talentOrder.at(c.previewSkill)==L"白龙王" && c.skillMatches[c.previewSkill].sp==20);
        assert(std::is_permutation(heals.begin(),heals.end(),c.skillIds.begin(),c.skillIds.end()));
        assert(std::is_sorted(c.skillIds.begin(),c.skillIds.end(),[&](int a,int b){return c.skillMatches[a].sp<c.skillMatches[b].sp;}));
        render(L"build/skill-sort-sp.png");
        c.act(Controls::next);press(385,155);renderButtons();
        c.navigate(VK_DOWN);c.navigate(VK_RETURN);
        assert(!c.page && !c.sortOpen && c.skillSort==Controls::leastMP && c.skillIds.size()==34);
        assert(std::is_sorted(c.skillIds.begin(),c.skillIds.end(),[&](int a,int b){return c.skillMatches[a].mp<c.skillMatches[b].mp;}));
        assert(c.skillMatchLine(c.previewSkill).starts_with(L"26 MP"));
        for(auto i:c.skillIds){
            const auto& m=c.skillMatches[i];
            assert((m.mask&(1u<<m.first)) && m.mp>=26);
            for(int j=0;j<10;++j)if(m.mask&(1u<<j))
                assert(m.mp<=c.art.stepEffect(c.art.talentInfo.at(c.art.talentOrder[i]),j).fixedMp());
        }
        render(L"build/skill-sort-mp.png");
        c.act(Controls::clearFilter);
        assert(c.skillSort==Controls::leastMP && c.skillIds.size()==318);
        assert(c.skillMatches[c.skillIds.front()].mp==0 && c.skillMatches[c.skillIds.back()].mp==INT_MAX);
        for(auto i:c.skillIds)assert(!c.skillMatchLine(i).empty());
        for(auto key:{L"基加玛霍托拉",L"玛达恩乔",L"美加扎尔",L"休息防护大"})
            assert(c.art.abilities.at(key).fixedMp()==INT_MAX);
        c.skillQuery=L"爆炸之心";c.act(Controls::setEffect+7);
        const int blast=c.skillIds.front();
        assert(c.art.talentOrder.at(blast)==L"爆炸之心" && c.skillMatchLine(blast).starts_with(L"4 MP  裂盔斩"));
        const auto mask=c.skillMatches[blast].mask;
        c.act(Controls::setSort+Controls::leastSP);
        assert(c.skillMatches[blast].mask==mask && c.skillMatchLine(blast).starts_with(L"3 SP  伊奥"));
        c.act(Controls::clearFilter);
        c.skillQuery=L"全体回血";c.act(Controls::setSort+Controls::catalogOrder);
        assert(c.skillIds.size()==34 && std::is_sorted(c.skillIds.begin(),c.skillIds.end()));
        c.skillQuery.clear();c.act(Controls::setSort+Controls::recommended);
        c.act(Controls::clearFilter);assert(!c.skillEffect && !c.skillScope);
        for(auto q:{L"全体回血",L"群奶",L"我想要全体回血",L"想找群奶",L"全队加血",L"全体 治疗",L"群体恢复ＨＰ",L"群疗",L"给全队回血",L"全体回hp",L"全体回 HP",L"全体 HP 恢复"}){
            c.skillQuery=q;c.populate();assert(c.skillIds==heals);
        }
        {
            c.skillQuery=L"全体回血";
            s->inventory[10129]={Record::recruited,std::nullopt};
            c.populate();assert(c.skillIds==heals);
            s->inventory[10129].owned=0;
            c.populate();assert(c.skillIds==heals);
            s->inventory[10129].owned=1;
            c.act(Controls::setScope+1);
            const auto first=c.skillIds.front();
            assert(c.art.talentOrder[first]==L"全体恢复" && c.skillMatches[first].sp==30);
            assert(c.skillMatches[first].hasSource && c.skillIds.size()==heals.size());
            c.book.reserves[10129]=1;c.book.dirty=true;c.populate();
            assert(!c.skillMatches[first].hasSource && c.skillIds.size()==heals.size());
            auto alternate=*s;alternate.inventory[10003]={Record::recruited,1};
            assert(c.book.bestSkillOwner({10129,10003},alternate)==10003);
            c.book.reserves.clear();c.book.dirty=true;c.populate();
            assert(c.skillMatches[first].hasSource);
            c.previewTalent(first,true);
            render(L"build/skill-ranch.png");
            press(540,466);
            assert(c.selected==10129 && c.infoMode==Controls::habitats);
            render(L"build/skill-location.png");
            c.act(Controls::detail);
            assert(c.tab==Controls::skills && c.previewSkill==first && c.skillLocked);
            press(760,435);
            assert(c.tab==Controls::dex && c.query==L"全体恢复" && c.ids.size()==4);
            render(L"build/skill-owners.png");
            c.act(Controls::setRank+1);
            assert(c.ids.empty());render(L"build/skill-owners-empty.png");
            press(529,291);assert(!c.rankFilter && c.query==L"全体恢复" && c.ids.size()==4);
            c.act(Controls::setRank+1);
            press(80,592);
            assert(c.tab==Controls::skills && c.skillLocked && c.skillScope==1 && !c.rankFilter);
            assert(c.skillQuery==L"全体回血" && c.previewSkill==first && c.history.empty());
            c.offline=true;c.stockStamp=L"快照 12/25 18:30";c.populate();
            render(L"build/skill-ranch-offline.png");
            c.offline=false;c.stockStamp.clear();
            c.act(Controls::next);
            auto other=c.skillIds[Controls::perPage+1];
            c.previewTalent(other,true);c.act(Controls::jump,10129);
            c.act(Controls::jump,10003);c.act(Controls::back);
            assert(c.selected==10129);c.act(Controls::back);
            assert(c.page==1 && c.previewSkill==other && c.skillLocked);
            c.act(Controls::setSort+Controls::ranchFirst);
            assert(c.skillIds.front()==first && !c.page && c.skillQuery==L"全体回血");
            assert(std::is_sorted(c.skillIds.begin()+1,c.skillIds.end()));
            c.act(Controls::searchSkillOwners);c.act(Controls::back);
            assert(c.skillSort==Controls::ranchFirst && c.previewSkill==first);
            auto priorIds=c.skillIds;
            press(385,155);press(526,416);
            assert(c.skillSort==Controls::acquisition && c.skillCosts.size()==318 && c.skillQuery==L"全体回血");
            assert(std::is_permutation(priorIds.begin(),priorIds.end(),c.skillIds.begin(),c.skillIds.end()));
            assert(std::is_sorted(c.skillIds.begin(),c.skillIds.end(),[&](int a,int b){
                return c.skillCosts.at(c.art.talentOrder[a]).rank()<c.skillCosts.at(c.art.talentOrder[b]).rank();
            }));
            assert(c.skillCosts.at(L"全体恢复").pending==1 && c.skillCosts.at(L"全体恢复").missing==0);
            assert(c.skillCosts.at(L"奇迹防护ＳＰ").reward && c.skillCosts.at(L"水之防护").random);
            render(L"build/skill-acquisition.png");
            c.book.reserves[10129]=1;c.book.dirty=true;c.populate();
            assert(c.skillCosts.at(L"全体恢复").missing==1);
            c.book.reserves.erase(10129);c.book.dirty=true;c.populate();
            c.act(Controls::setSort+Controls::recommended);
            c.act(Controls::clearFilter);
            c.skillQuery=L"和心";c.populate();assert(c.art.talentOrder[c.skillIds.front()]==L"和心");
            c.skillQuery.clear();s->inventory[10003]={Record::recruited,1};
            c.act(Controls::setSkillSource+2);
            assert(c.skillIds.size()==25);
            for(auto i:c.skillIds)assert(!c.skillMatches[i].hasSource);
            s->inventory.erase(10003);s->inventory.erase(10129);c.act(Controls::clearFilter);
            std::cout<<"Skill source ranking, offline records, random skills and nested lookup return OK\n";
        }
        c.skillQuery=L"全体恢复";c.populate();
        assert(c.art.talentOrder.at(c.skillIds.front())==L"全体恢复" && c.skillMatches[c.skillIds.front()].count==3);
        c.skillQuery=L"全体复活";c.populate();assert(!c.skillIds.empty());
        for(auto i:c.skillIds)assert(c.skillMatchLine(i).find(L"美加扎尔")!=std::wstring::npos);
        c.skillQuery=L"贝霍玛拉";c.populate();
        assert(!c.skillIds.empty() && c.skillIds.size()<heals.size());
        for(auto i:c.skillIds)assert(c.skillMatches[i].count==1 && c.skillMatchLine(i).find(L"贝霍玛拉")!=std::wstring::npos);
        c.skillQuery=L"霍伊米";c.act(Controls::setScope+1);assert(c.skillIds.empty());
        c.act(Controls::clearFilter);assert(!c.skillIds.empty());
        c.previewSkill=-1;c.skillQuery=L"超恢复sp";c.populate();
        assert(c.art.talentOrder.at(c.previewSkill)==L"超恢复ＳＰ");
        render(L"build/skills.png");
        c.skillQuery=L"娱乐家";c.populate();renderButtons();
        c.art.hoverStep=c.art.stepAt(739,242);
        assert(c.art.hoverStep==7 && c.art.talentOrder.at(c.previewSkill)==L"娱乐家");
        render(L"build/ability-long.png");
        c.act(Controls::filter);renderButtons();assert(c.art.stepHits.empty() && c.art.hoverStep==-1);
        c.act(Controls::filter);
        c.skillQuery.clear();c.populate();
        press(60,105);press(380,155);assert(c.tab==Controls::medals && c.ids.size()==10);
        press(260,155);press(746,263);assert(c.filterOpen && c.spotView==2 && c.ids.size()==8);
        render(L"build/medal-filter.png");
        press(572,355);assert(c.potsOnly);
        press(520,520);assert(c.spotView==0 && !c.potsOnly && c.spotQuery==L"沉船" && c.ids.size()==10);
        press(745,520);assert(!c.filterOpen);
        renderButtons();c.navigate(VK_DOWN);c.navigate(VK_DOWN);c.navigate(VK_RETURN);
        assert(c.tracked==5);
        assert(medalCandidate(10020) && medalCandidate(10292) && medalCandidate(10304) && medalCandidate(10370) && !medalCandidate(10282) && !medalCandidate(10097));
        for(auto& [key,entry]:c.book.entries){
            assert(c.art.profiles.contains(key));
            for(auto& trait:c.art.profiles.at(key).traits)assert(!trait.empty());
        }
        std::cout<<"Menu hit regions, paging, keyboard tracking, alerts and 580 profile IDs OK\n";
        std::filesystem::remove(root/L"medals.ini");
        c.act(Controls::dex);c.query=L"电击秘诀";c.populate();
        assert(std::find(c.ids.begin(),c.ids.end(),10003u)!=c.ids.end());
        c.query.clear();c.populate();
        c.act(Controls::filter);assert(c.filterOpen);
        c.act(Controls::setRank+8);assert(!c.ids.empty());
        c.act(Controls::setFamily+2);
        render(L"build/dex-filter.png");
        press(385,155);assert(c.sortOpen && !c.filterOpen);
        press(535,314);assert(!c.sortOpen && c.sortMode==3 && c.activeDexFilters()==2);
        press(265,155);press(520,520);press(744,520);
        assert(!c.filterOpen && !c.activeDexFilters() && c.sortMode==3 && c.ids.size()==580);
        render(L"build/dex-attack.png");
        press(385,155);render(L"build/dex-sort.png");
        for(size_t k=0;k<c.statLeaders.size();++k)assert(c.statLeaders[k].cap==c.art.maxCap[k]);
        c.query=L"No.001";c.populate();
        for(const auto& leader:c.statLeaders)assert(leader.id==10003 && leader.ties==1);
        c.query.clear();c.populate();
        press(265,155);assert(!c.sortOpen && c.filterOpen);press(265,155);
        for(int k=1;k<=6;++k){
            c.act(Controls::setSort+k);
            assert(std::is_sorted(c.ids.begin(),c.ids.end(),[&](Species a,Species b){
                return c.art.profiles.at(a).cap[k-1]>c.art.profiles.at(b).cap[k-1];
            }));
        }
        s->inventory[10129]={Record::recruited,1};c.act(Controls::setSort+Controls::dexRanch);
        assert(c.ids.front()==10129 && c.ids[1]==10003);
        s->inventory.erase(10129);c.act(Controls::setSort);
        assert(c.ids.front()==10003 && c.book.entries.at(c.ids.front()).number==L"001");
        assert(std::is_sorted(c.ids.begin(),c.ids.end(),[&](Species a,Species b){
            return c.book.entries.at(a).number<c.book.entries.at(b).number;
        }));
        std::cout<<"Independent monster and skill sorting, move costs, keyboard and catalog numbers OK\n";
        c.query=L"No.084";c.populate();c.previewId=10263;
        render(L"build/raptile-traits.png");
        assert(c.art.traitHits.size()==6 && c.art.traitHits[1].second==L"狂战士" &&
               c.art.traitHits[4].second==L"火之破防大");
        c.query.clear();c.populate();c.previewId=10003;
        c.selectRow(0);assert(c.locked && c.previewId==10003);
        c.selectRow(0);assert(!c.locked);
        render(L"build/dex.png");
        assert(!c.art.traitDesc.empty() && c.art.innateSkill.size()==580 && !c.art.talentInfo.empty());
        c.hoverTrait=L"电击秘诀";render(L"build/trait-tip.png");c.hoverTrait.clear();
        c.hoverSkill=true;render(L"build/skill-tip.png");c.hoverSkill=false;
        press(569,228);
        assert(c.infoMode==Controls::monsterSkills && c.art.skillHitName==L"史莱姆源力");
        size_t milestoneCount=0;
        for(const auto& [name,info]:c.art.talentInfo){
            assert(!info.steps.empty() && info.steps.size()<=10);
            milestoneCount+=info.steps.size();
            for(int i=0;i<int(info.steps.size());++i){
                auto& key=info.steps[i].effect;
                auto effect=c.art.stepEffect(info,i);
                assert(!effect.description.empty() && !effect.target.empty());
                if(key.find(L'+')==std::wstring::npos)assert(c.art.abilities.contains(key));
                else assert(effect.kind==L"能力提升" && effect.cost.empty());
            }
        }
        assert(milestoneCount==2890 && c.art.abilities.size()==253);
        for(const auto& [name,a]:c.art.abilities){
            assert(std::any_of(std::begin(Controls::effects)+1,std::end(Controls::effects),[&](auto t){return a.tags.contains(t);}));
            assert(std::any_of(std::begin(Controls::scopes)+1,std::end(Controls::scopes),[&](auto t){return a.target.find(t)!=std::wstring::npos;}));
        }
        assert(c.art.abilities.at(L"霍伊米").cost==L"3 MP");
        assert(c.art.abilities.at(L"ＨＰ自动恢复").kind==L"被动特性");
        assert(c.art.abilities.at(L"混乱攻击").kind==L"打击");
        const auto& slime=c.art.talentInfo.at(L"史莱姆源力").steps;
        assert(slime.front().sp==3 && slime.front().effect==L"美拉");
        assert(slime.back().sp==100 && slime.back().effect==L"ＨＰ自动恢复");
        assert(c.art.talentInfo.at(L"暗之心").steps.at(3).effect==L"最大MP+4");
        assert(c.art.randomSkills.at(10003).size()==2);
        render(L"build/dex-skills.png");
        assert(c.art.stepHits.size()==8 && c.art.stepAt(645,299)==-1);
        c.art.hoverStep=c.art.stepAt(552,313);assert(c.art.hoverStep==1);
        render(L"build/ability-heal.png");
        c.art.hoverStep=c.art.stepAt(759,353);assert(c.art.hoverStep==7);
        render(L"build/ability-passive.png");
        press(720,525);assert(c.pins.hasSkill(L"史莱姆源力") && !c.saveError);
        press(720,525);assert(!c.pins.hasSkill(L"史莱姆源力"));
        std::filesystem::remove(root/L"skills.txt");
        press(560,525);assert(c.tab==Controls::dex && c.query==L"史莱姆源力" && c.ids.size()==2);
        c.act(Controls::back);assert(c.query.empty() && c.previewId==10003 && c.infoMode==Controls::monsterSkills);
        c.query.clear();c.populate();c.previewId=10004;
        render(L"build/dex-evolution.png");
        c.art.hoverStep=c.art.stepAt(753,333);assert(c.art.hoverStep==6);
        assert(c.art.stepEffect(c.art.talentInfo.at(L"暗之心"),6).description.find(L"12")!=std::wstring::npos);
        render(L"build/ability-bonus.png");
        assert(c.art.skillHitName==L"暗之心" && c.infoMode==Controls::monsterSkills);
        c.act(Controls::filter);renderButtons();assert(c.art.skillHitName.empty());
        c.act(Controls::filter);c.previewId=10003;
        press(494,228);assert(c.infoMode==Controls::attributes);
        std::cout<<"Dex skill tab, random skills, owner lookup and wishlist OK\n";
        for(int row=0;row<Controls::perPage;++row){
            auto id=c.ids[row];
            if(std::filesystem::exists(std::filesystem::path("build/wiki-icons")/(std::to_string(id-10000)+".png")))
                assert(c.art.custom.at(id));
            else assert(c.art.wanted.contains(id) || c.art.custom.at(id));
        }
        size_t places=0,monsters=0,conditions=0;
        std::set<std::wstring> nums;
        for(auto& [id,e]:c.book.entries){
            places+=e.locations.size();monsters+=!e.locations.empty();nums.insert(e.number);
            for(auto& recipe:e.recipes)conditions+=recipe.condition.starts_with(L"配种后");
        }
        assert(places==348 && monsters==205 && nums.size()==580 && conditions==5);
        c.query=L"干巴荒野 夜晚 多拉奇";c.populate();assert(c.ids==std::vector<Species>{10004});
        c.query=L"干巴荒野 白天 多拉奇";c.populate();assert(c.ids.empty());
        c.query=L"No.001";c.populate();assert(c.ids==std::vector<Species>{10003});
        c.query=L"#29";c.populate();assert(c.ids==std::vector<Species>{10029});
        c.query=L"枯木地区 夜晚";c.populate();
        assert(std::find(c.ids.begin(),c.ids.end(),10003u)!=c.ids.end());
        c.previewId=10003;press(669,228);assert(c.infoMode==Controls::habitats);
        render(L"build/habitats.png");
        press(755,229);assert(c.infoMode==Controls::uses);
        render(L"build/uses.png");
        auto child=c.book.entries.at(10003).children.front();
        press(751,318);assert(c.selected==child && c.pins.counts.empty());
        c.act(Controls::detail);assert(!c.selected && c.tab==Controls::dex);
        assert(c.infoMode==Controls::uses && c.previewId==10003);
        c.act(Controls::setFamily+1);c.act(Controls::setSort+3);
        c.searchDex(L"电击秘诀");c.populate();
        assert(!c.activeDexFilters() && std::find(c.ids.begin(),c.ids.end(),10003u)!=c.ids.end());
        c.act(Controls::back);
        assert(c.query==L"枯木地区 夜晚" && c.familyFilter==1 && c.sortMode==3);
        c.act(Controls::clearFilter);
        c.query.clear();c.act(Controls::dex);
        c.act(Controls::detail,10317);
        assert(c.book.entries.at(10317).recipes[1].condition.find(L"+20")!=std::wstring::npos);
        assert(c.book.entries.at(10317).recipes[0].condition.empty());
        c.act(Controls::detail);
        c.act(Controls::settings);
        std::cout<<"348 locations, 580 encyclopedia numbers, 5 plus gates, combined search and child navigation OK\n";
#ifdef DQM4_PUBLIC_BUILD
        assert(!c.art.canFetch && !c.art.online);
        c.act(Controls::wikiToggle);
        assert(!c.art.online && !std::filesystem::exists(root/L"wiki.ini"));
#else
        bool initial=c.art.online;
        press(725,590);assert(c.art.online!=initial);
        press(725,590);assert(c.art.online==initial);
        std::filesystem::remove(root/L"wiki.ini");
#endif
        std::cout<<"Portrait rendering, fallback and network switch OK\n";
        std::cout<<"580 profiles, trait search, medal filters and tracking OK\n";
        c.act(Controls::dex);c.query=L"杀戮机器";c.populate();assert(std::find(c.ids.begin(),c.ids.end(),10029u)!=c.ids.end());
        c.act(Controls::detail,10029);assert(c.ids.size()==2);
        s->inventory[10271]={Record::recruited,2};
        s->inventory[10029]={Record::seen,0};
        c.act(Controls::inc,10029);
        c.act(Controls::startBindSkill,10029);assert(c.tab==Controls::skills && c.bindMonster==10029);
        c.previewTalent(0,true);c.previewTalent(1,false);assert(c.previewSkill==0 && c.skillLocked);
        c.act(Controls::searchSkillOwners);assert(!c.bindMonster && c.tab==Controls::dex);
        c.act(Controls::back);assert(c.skillLocked && c.bindMonster==10029 && c.tab==Controls::skills);
        renderButtons();c.art.hoverStep=c.art.stepAt(538,240);assert(c.art.hoverStep==0);
        render(L"build/ability-loadout.png");
        c.skillQuery=L"娱乐家";c.populate();renderButtons();c.art.hoverStep=c.art.stepAt(741,294);
        assert(c.art.hoverStep==7);render(L"build/ability-loadout-long.png");
        c.skillQuery.clear();c.populate();
        c.act(Controls::filter);c.act(Controls::setSkillState+1);
        assert(c.filterOpen && c.skillIds.empty() && c.loadoutFilter==1 && c.wishlistFilter==0);
        c.act(Controls::filter);
        render(L"build/skill-bind-empty.png");
        press(525,290);assert(!c.loadoutFilter);
        for(int i=0;i<3;++i){
            c.previewTalent(i,true);c.act(Controls::toggleSkillGoal);
            assert(c.pins.hasMonsterSkill(10029,c.art.talentOrder[i]));
        }
        auto original=c.pins.monsterSkills.at(10029);
        c.previewTalent(3,true);render(L"build/loadout-full.png");
        press(756,160);assert(c.replacement==c.art.talentOrder[3]);
        c.previewTalent(4,false);assert(c.previewSkill==3);
        render(L"build/loadout-replace.png");
        render(L"build/loadout-replace-small.png",.75f);
        press(523,472);assert(c.replacement.empty() && original==c.pins.monsterSkills.at(10029));
        press(755,161);press(630,340);
        assert(c.replacement.empty() && c.pins.monsterSkills.at(10029).at(1)==c.art.talentOrder[3]);
        press(553,592);assert(!c.lastWish && c.pins.monsterSkills.at(10029)==original);
        c.act(Controls::finishBindSkill);c.act(Controls::goals);
        c.act(Controls::prioritize,10029);c.act(Controls::remove,10029);
        assert(!c.book.priority && !c.pins.monsterSkills.contains(10029) && c.canUndoWish());
        render(L"build/wish-removed.png");
        render(L"build/wish-removed-large.png",1.5f);
        press(109,367);assert(c.tab==Controls::dex && c.query.empty() && c.ids.size()==580);
        c.act(Controls::back);assert(c.tab==Controls::goals && c.canUndoWish());
        press(559,591);
        assert(c.book.priority==10029 && c.pins.counts.at(10029)==1 && c.pins.monsterSkills.at(10029)==original);
        field::Pins fromDisk;fromDisk.load(root/L"targets.txt");fromDisk.loadSkills(root/L"skills.txt");
        assert(fromDisk.counts==c.pins.counts && fromDisk.monsterSkills==c.pins.monsterSkills && !c.wishSaveError);
        {int pref=0;Species restored=0;std::ifstream(root/L"route.ini")>>pref>>restored;assert(restored==10029);}
        c.act(Controls::dec,10029);assert(c.pins.counts.empty());c.act(Controls::undoWish);
        assert(c.pins.monsterSkills.at(10029)==original);
        c.act(Controls::prioritize,10029);
        c.act(Controls::dex);c.act(Controls::detail,10029);c.act(Controls::startBindSkill,10029);
        for(int i=0;i<3;++i){c.previewTalent(i,true);c.act(Controls::toggleSkillGoal);}
        assert(c.pins.monsterSkills.empty());
        std::cout<<"Loadout replace, cancel, undo, removal, priority and persisted restore OK\n";
        c.act(Controls::finishBindSkill);assert(c.tab==Controls::dex && c.selected==10029 && !c.bindMonster);
        c.act(Controls::goals);render(L"build/goals.png");
        assert(c.art.custom.contains(10029));
        c.act(Controls::routes);
        assert(c.book.plan.steps.size()==1 && c.book.plan.used[10271]==2 && c.book.plan.missing.empty());
        render(L"build/routes.png");
        assert(c.book.nextAction.starts_with(L"可直接配种"));
        // Verify inline recipe switching on the Planning/Routes workbench.
        c.act(Controls::routeTabRecipe,10029);
        assert(c.routeRecipeOpen && !c.preferenceOpen && !c.trainingOpen);
        render(L"build/route-recipes-inline.png");
        c.act(Controls::chooseRouteRecipe,0);
        assert(c.book.chosen.at(10029)==0);
        c.act(Controls::chooseRouteRecipe,0);
        assert(c.book.chosen.empty());
        c.act(Controls::routeTabTree);
        assert(!c.routeRecipeOpen && c.treeView);
        {
            c.act(Controls::nearby);c.act(Controls::showRanch);
            assert(c.inRanch());
            c.ranchQuery=L"#271";c.populate();
            assert(c.ids==std::vector<Species>{10271});
            press(330,217);
            assert(c.book.reserve(10271)==1 && c.book.usable(10271,*s)==1 && s->lookup(10271).owned==2);
            assert(!c.book.plan.missing.empty() && !c.book.nextAction.starts_with(L"可直接配种"));
            auto& pair=c.book.entries.at(10029).recipes[1];
            assert(c.book.availability(pair,s.get())==L"还缺 1 只");
            c.act(Controls::routes);c.act(Controls::selectRouteTarget,10029);
            c.act(Controls::inspectRecipe,10029);c.act(Controls::chooseRecipe,1);c.act(Controls::detail);
            render(L"build/ranch-route.png");
            assert(std::count_if(c.hits.begin(),c.hits.end(),[](const Controls::Hit& hit){
                return hit.action==Controls::jump && hit.id==10271;
            })==1);
            auto branchHit=std::find_if(c.hits.begin(),c.hits.end(),[](auto hit){return hit.action==Controls::openBranch;});
            assert(branchHit!=c.hits.end());
            c.act(branchHit->action,branchHit->id);
            assert(c.selected==10271 && c.inheritedGoal==10029);
            render(L"build/branch-parent.png");
            c.act(Controls::back);assert(c.tab==Controls::routes && c.activeRouteMonster()==10029);
            c.act(Controls::inspectRecipe,10029);c.act(Controls::chooseRecipe,1);c.act(Controls::detail);
            auto displayStock=std::make_shared<Snapshot>(*s);
            for(Species id:{10003u,10004u,10010u,10129u,10280u})displayStock->inventory[id]={Record::recruited,2};
            c.frozen=displayStock;c.act(Controls::showRanch);c.act(Controls::clearSearch);
            assert(c.ids.size()==6);render(L"build/ranch.png");
            press(399,540);assert(c.page==1);c.frozen=s;
            press(389,154);assert(c.ranchView==Controls::showReserves && c.ids.size()==1);
            press(330,217);c.act(Controls::reserveMore,10271);
            assert(c.book.reserve(10271)==2 && c.book.availability(pair,s.get())==L"还缺 2 只");
            Book restored;assert(restored.load("data") && restored.loadReserves(root));
            assert(restored.reserves==c.book.reserves);
            s->inventory[10271].owned=1;c.populate();
            assert(c.book.usable(10271,*s)==0 && c.book.reserve(10271)==2);
            s->inventory[10271].owned.reset();c.populate();
            assert(c.ids.size()==1 && c.book.availability(pair,s.get())==L"未同步库存");
            c.offline=true;render(L"build/ranch-reserved.png");
            press(233,217);press(233,217);assert(c.ids.empty() && c.book.reserves.empty());
            assert(restored.loadReserves(root) && restored.reserves.empty());
            for(auto bad:{"DQM4-reserves-v1 2 10271 1","DQM4-reserves-v1 2 10271 1 10271 2",
                          "DQM4-reserves-v1 1 10271 0","DQM4-reserves-v1 1 1 1","DQM4-reserves-v1 0 trailing"}){
                std::ofstream(root/L"reserves.txt")<<bad;
                assert(!restored.loadReserves(root) && restored.reserves.empty());
            }
            std::filesystem::remove(root/L"reserves.txt");
            s->inventory[10271].owned=2;c.offline=false;c.act(Controls::showField);c.act(Controls::routes);
            assert(c.book.plan.missing.empty() && c.book.nextAction.starts_with(L"可直接配种"));
            std::cout<<"Ranch search, reserve changes, repeated parents, unknown stock and persistence OK\n";
        }
        {
            // Local profile save isolation + two individuals of the same species with different skills.
            auto dual=std::make_shared<Snapshot>();
            dual->inventory[10129]={Record::recruited,2}; // 妖精史莱姆 (innate: 全体恢复)
            dual->inventory[10003]={Record::recruited,1}; // 史莱姆 (innate: 史莱姆源力)
            c.frozen=dual;
            c.act(Controls::nearby);c.act(Controls::showRanch);
            assert(c.book.activeSlot==0 && c.book.units.empty());
            // Without an active profile, species stock alone never counts as confirmed.
            assert(c.book.confirmSkill(L"全体恢复",dual.get()).usableCount==0);
            c.act(Controls::profileMenu);assert(c.profileOpen);
            render(L"build/profile-picker.png");
            c.act(Controls::setProfile+1);
            assert(!c.profileOpen && c.book.activeSlot==1 && c.book.units.empty());
            {
                Individual advisorSlime;
                advisorSlime.uid=3;advisorSlime.species=10003;advisorSlime.synced=true;advisorSlime.party=1;
                advisorSlime.skills={{L"史莱姆源力",5},{L"爆炸之心",1}};advisorSlime.unspentSp=2;
                c.book.units.push_back(advisorSlime);
                c.book.liveRanch=true;
                c.act(Controls::showAdvisor);assert(c.advisorOpen);
                render(L"build/ranch-advisor.png");
                c.act(Controls::showRanch);
                c.book.liveRanch=false;
                c.book.units.clear();
            }
            c.previewId=10129;c.act(Controls::monsterUnits);
            assert(c.infoMode==Controls::monsterUnits);
            // Individual #1: reserved, 主力, S, Lv 20, +25, 全体恢复 (SP 30)
            c.act(Controls::unitAdd,10129);
            assert(c.book.units.size()==1 && c.selectedUnit==1);
            c.act(Controls::unitReserve);
            c.act(Controls::unitParty);
            c.act(Controls::unitSize);
            c.act(Controls::unitLevelMore);c.act(Controls::unitLevelMore);
            c.act(Controls::unitPlusMore);c.act(Controls::unitPlusMore);
            c.act(Controls::unitAddInnate);
            for(int k=0;k<4;++k)c.act(Controls::unitSkillSpMore,0); // -1 -> 0 -> 10 -> 20 -> 30
            // Individual #2: unreserved, 暗之心 (SP 10) via skill picker
            c.act(Controls::unitAdd,10129);
            assert(c.book.units.size()==2 && c.selectedUnit==2);
            c.act(Controls::unitPickSkill);
            assert(c.tab==Controls::skills && c.bindUnit==2);
            c.skillQuery=L"暗之心";c.populate();
            assert(!c.skillIds.empty() && c.art.talentOrder.at(c.previewSkill)==L"暗之心");
            c.act(Controls::toggleSkillGoal);
            c.act(Controls::unitFinishSkill);
            assert(c.infoMode==Controls::monsterUnits && c.bindUnit==0 && c.selectedUnit==2);
            c.act(Controls::unitSkillSpMore,0);c.act(Controls::unitSkillSpMore,0); // -1 -> 0 -> 10
            render(L"build/ranch-units.png");
            // Verify same-species individuals are distinct and reserved individual is excluded from fodder.
            assert(c.book.reserve(10129)==1 && c.book.usable(10129,*dual)==1);
            auto confHeal=c.book.confirmSkill(L"全体恢复",dual.get());
            assert(confHeal.usableCount==0 && confHeal.reservedCount==1);
            auto confDark=c.book.confirmSkill(L"暗之心",dual.get());
            assert(confDark.usableCount==1 && confDark.bestSp==10 && confDark.bestUid==2);
            // Unreserve #1 -> 全体恢复 becomes confirmed & usable, ranks first in recommended/ranchFirst.
            c.act(Controls::unitPrev);assert(c.selectedUnit==1);
            c.act(Controls::unitReserve);
            assert(c.book.reserve(10129)==0 && c.book.usable(10129,*dual)==2);
            confHeal=c.book.confirmSkill(L"全体恢复",dual.get());
            assert(confHeal.usableCount==1 && confHeal.bestSp==30 && confHeal.bestUid==1);
            c.act(Controls::skills);c.skillQuery=L"群奶";c.skillSort=Controls::ranchFirst;c.populate();
            assert(!c.skillIds.empty() && c.art.talentOrder.at(c.skillIds.front())==L"全体恢复");
            assert(c.skillMatches.at(c.skillIds.front()).confirmed && c.skillMatches.at(c.skillIds.front()).confirmedSp==30);
            // A species quota must apply even without an explicit individual lock.
            const int healIndex=c.skillIds.front();
            dual->inventory[10129].owned=1;
            c.book.reserves[10129]=1;
            c.populate();
            auto kept=c.book.confirmSkill(L"全体恢复",dual.get());
            assert(!kept.usableCount && !kept.bestUid && kept.reservedCount==1);
            assert(!c.skillMatches.at(healIndex).confirmed && c.skillMatches.at(healIndex).confirmedReserved);
            assert(!c.book.confirmSkill(L"全体恢复",nullptr).usableCount);
            dual->inventory[10129].owned=2;
            c.book.units[1].skills.push_back({L"全体恢复",60});
            auto partial=c.book.confirmSkill(L"全体恢复",dual.get());
            assert(partial.usableCount==1 && partial.reservedCount==1 && partial.bestUid==2 && partial.bestSp==60);
            c.book.units[1].reserved=true;
            partial=c.book.confirmSkill(L"全体恢复",dual.get());
            assert(partial.usableCount==1 && partial.bestUid==1 && partial.bestSp==30);
            c.book.units[1].reserved=false;
            c.book.units[1].skills.pop_back();
            c.book.reserves.clear();
            // Snapshot reporting 0 owned prevents stale confirmed recommendation.
            auto emptyDual=std::make_shared<Snapshot>(*dual);
            emptyDual->inventory[10129].owned=0;
            assert(c.book.confirmSkill(L"全体恢复",emptyDual.get()).usableCount==0);
            // Switch to Profile 2: complete save isolation (no units, no reserves, no cross-save recommendation).
            c.act(Controls::setProfile+2);
            assert(c.book.activeSlot==2 && c.book.units.empty() && c.book.reserves.empty());
            assert(c.book.confirmSkill(L"全体恢复",dual.get()).usableCount==0);
            assert(c.book.confirmSkill(L"暗之心",dual.get()).usableCount==0);
            // Switch back to Profile 1 and verify full persistence across restart.
            c.act(Controls::setProfile+1);
            assert(c.book.units.size()==2 && c.book.units[0].level==20 && c.book.units[0].plus==25);
            assert(c.book.units[0].party==1 && c.book.units[0].size==1 && c.book.units[0].skillSp(L"全体恢复")==30);
            assert(c.book.units[1].skillSp(L"暗之心")==10);
            Book reloaded;assert(reloaded.load("data") && reloaded.loadProfile(root));
            assert(reloaded.activeSlot==1 && reloaded.units==c.book.units);
            // Corrupted profile file is rejected cleanly.
            for(auto bad:{"BAD-HEADER\n","DQM4-profile-data-v1\nUNIT 1 10129 9 0 -1 -1 0 0\n",
                          "DQM4-profile-data-v1\nUNIT 1 10129 0 0 0 -1 0 0\n",
                          "DQM4-profile-data-v1\nUNIT 1 10129 0 0 -1 -1 0 1 \"暗之心\" 999\n",
                          "DQM4-profile-data-v1\nRESERVE 10129 0\n"}){
                std::ofstream(root/L"profile-1.txt")<<bad;
                assert(!reloaded.loadSlot(root,1,[&](Species id){return reloaded.entries.contains(id);},reloaded.entries.size()));
                assert(reloaded.units.empty() && reloaded.reserves.empty());
            }
            // Restore clean slot 0 for subsequent tests.
            c.act(Controls::setProfile+0);
            std::filesystem::remove(root/L"profile.ini");
            std::filesystem::remove(root/L"profile-1.txt");
            std::filesystem::remove(root/L"profile-2.txt");
            // Auto-detected live save identity & live ranch individual sync + per-UID reserve isolation.
            {
                auto liveFrame=std::make_unique<dqm4::v1::ranch::Frame>();
                liveFrame->save.valid=1;
                liveFrame->save.playSeconds=15800;
                strcpy_s(liveFrame->save.slotName,"default_slot");
                strcpy_s(liveFrame->save.protagonist,"\xE7\x9A\xAE\xE8\x90\xA8\xE7\xBD\x97"); // 皮萨罗
                liveFrame->save.saveHash=dqm4::v1::ranch::fnv1a64("76561198104094054|default_slot|p1");
                liveFrame->skillCount=30;
                strcpy_s(liveFrame->skillNames[6],"\xE5\x85\xA8\xE4\xBD\x93\xE6\x81\xA2\xE5\xA4\x8D"); // 全体恢复
                strcpy_s(liveFrame->skillNames[16],"\xE6\x9A\x97\xE4\xB9\x8B\xE5\xBF\x83"); // 暗之心
                liveFrame->count=2;
                c.book.aliases[226]=10129; // map raw 226 -> 妖精史莱姆
                liveFrame->units[0]={3,226,1,1,8,0,8,{6,-1,-1},{30,-1,-1},"unitA"};
                liveFrame->units[1]={6,226,3,1,5,0,12,{16,-1,-1},{10,-1,-1},"unitB"};
                bool loadErr=false;
                assert(c.book.syncLive(root,*liveFrame,loadErr) && !loadErr);
                assert(c.book.autoSaveHash==liveFrame->save.saveHash && c.book.liveRanch && c.book.units.size()==2);
                assert(c.book.confirmSkill(L"全体恢复",dual.get()).usableCount==1 && c.book.confirmSkill(L"全体恢复",dual.get()).bestSp==30);
                // Toggle reserve on live unit #3 -> persists as RESERVE_UNIT 3 10129, excludes #3 from fodder.
                c.previewId=10129;c.selectedUnit=3;c.act(Controls::monsterUnits);
                render(L"build/ranch-live-units.png");
                c.act(Controls::unitReserve);
                assert(c.book.reserve(10129)==1 && c.book.usable(10129,*dual)==1);
                assert(c.book.confirmSkill(L"全体恢复",dual.get()).usableCount==0 && c.book.confirmSkill(L"全体恢复",dual.get()).reservedCount==1);
                assert(c.book.confirmSkill(L"暗之心",dual.get()).usableCount==1);
                // Reload from disk on same saveHash -> RESERVE_UNIT 3 10129 re-applies cleanly!
                Book autoRestored;assert(autoRestored.load("data") && autoRestored.loadProfile(root));
                autoRestored.aliases[226]=10129;
                assert(autoRestored.autoSaveHash==liveFrame->save.saveHash && autoRestored.reservedUnitKeys.at(3)==10129);
                assert(autoRestored.syncLive(root,*liveFrame,loadErr) && !loadErr && autoRestored.units[0].reserved && !autoRestored.units[1].reserved);
                // An unidentified frame must never attach new units to the previous save.
                const auto identity=liveFrame->save;
                assert(autoRestored.canSaveLive(*liveFrame));
                liveFrame->save={};
                assert(!autoRestored.canSaveLive(*liveFrame));
                liveFrame->units[0].uid=77;
                autoRestored.syncLive(root,*liveFrame,loadErr);
                assert(!autoRestored.hasProfile() && !autoRestored.liveRanch && autoRestored.units.empty());
                assert(autoRestored.waitingForSave && !autoRestored.saveReserves(root));
                assert(!autoRestored.confirmSkill(L"全体恢复",dual.get()).usableCount);
                assert(Book::loadActiveSelection(root).autoHash==identity.saveHash);
                liveFrame->save=identity;
                liveFrame->units[0].uid=3;
                assert(autoRestored.syncLive(root,*liveFrame,loadErr) && autoRestored.units[0].reserved);
                // If UID 3 now belongs to a DIFFERENT species (e.g. new game), RESERVE_UNIT does NOT falsely reserve it!
                autoRestored.aliases[158]=10003;
                liveFrame->units[0].rawSpecies=158;
                assert(autoRestored.syncLive(root,*liveFrame,loadErr) && !loadErr && !autoRestored.units[0].reserved);
                // Switching to a second auto save hash isolates completely!
                liveFrame->units[0].rawSpecies=226;
                liveFrame->save.saveHash=dqm4::v1::ranch::fnv1a64("other|default_slot|p2");
                assert(!c.book.canSaveLive(*liveFrame));
                strcpy_s(liveFrame->save.protagonist,"SaveB");
                assert(c.book.syncLive(root,*liveFrame,loadErr) && !loadErr);
                assert(c.book.reservedUnitKeys.empty() && c.book.reserve(10129)==0);
                auto h1=c.book.hexHash(dqm4::v1::ranch::fnv1a64("76561198104094054|default_slot|p1"));
                auto h2=c.book.hexHash(liveFrame->save.saveHash);
                c.act(Controls::setProfile+0);
                std::filesystem::remove(root/L"profile.ini");
                std::filesystem::remove(root/(L"save-"+h1+L".txt"));
                std::filesystem::remove(root/(L"save-"+h2+L".txt"));
                c.book.aliases.clear();
            }
            c.skillQuery.clear();c.skillSort=Controls::recommended;
            c.frozen=s;c.act(Controls::routes);
            std::cout<<"Local profile isolation, auto save sync, individual confirmation, SP ranking and persistence OK\n";
        }
        // Route lookup must work without adding a wish, and preserve back navigation.
        {
            auto wishes=c.pins.counts;
            c.act(Controls::jump,10029);
            assert(c.tab==Controls::dex && c.selected==10029 && c.infoMode==Controls::monsterRoute);
            render(L"build/dex-synthesis-tree.png");
            auto parent=std::find_if(c.hits.begin(),c.hits.end(),[](const auto& hit){
                return hit.action==Controls::jump && hit.id!=10029;
            });
            assert(parent!=c.hits.end());
            Species parentId=parent->id;
            c.act(Controls::jump,parentId);
            assert(c.selected==parentId && c.infoMode==Controls::monsterRoute && c.pins.counts==wishes);
            c.act(Controls::back);
            assert(c.selected==10029 && c.infoMode==Controls::monsterRoute);
            c.act(Controls::back);
            c.act(Controls::goals);c.goalsMode=0;c.previewId=10029;
            render(L"build/planning-synthesis-tree.png");
            assert(std::any_of(c.hits.begin(),c.hits.end(),[](const auto& hit){return hit.action==Controls::jump && hit.id==10029;}));
            c.act(Controls::routes);
            c.routeRecipeOpen=true;
            c.act(Controls::selectRouteTarget,10029);
            assert(c.treeView && !c.routeRecipeOpen && c.routeSkillIdx==-1);
        }
        c.act(Controls::inspectRecipe,10029);c.act(Controls::chooseRecipe,0);
        assert(c.book.chosen.at(10029)==0 && !c.book.plan.missing.empty());
        assert(c.book.availability(c.book.entries.at(10029).recipes[1],s.get()).starts_with(L"材料已齐"));
        render(L"build/recipes.png");
        c.act(Controls::chooseRecipe,0);c.act(Controls::detail);
        assert(c.tab==Controls::routes && c.book.chosen.empty());
        s->inventory[10271].owned=1;c.populate();assert(!c.book.plan.missing.empty());
        assert(c.book.availability(c.book.entries.at(10029).recipes[1],s.get())==L"还缺 1 只");
        assert(!c.book.nextAction.starts_with(L"可直接配种"));
        s->inventory[10029]={Record::recruited,1};c.populate();assert(c.book.plan.steps.empty());
        c.act(Controls::remove,10029);
        for(Species id:{10053u,10088u,10333u,10331u})s->inventory[id]={Record::recruited,1};
        c.act(Controls::inc,10035);assert(c.book.plan.steps.size()==1 && c.book.plan.steps[0].starts_with(L"四祖"));
        c.act(Controls::remove,10035);
        for(Species id:{10004u,10005u,10116u})s->inventory[id]={Record::recruited,1};
        c.act(Controls::inc,10008);c.act(Controls::inc,10294);
        assert(c.book.plan.used[10004]==1 && c.book.plan.missing[10004]==1);
        c.act(Controls::prioritize,10294);
        assert(c.book.lines.front().starts_with(L"优先") && c.book.plan.used[10004]==1);
        c.act(Controls::prefer);assert(c.preferenceOpen && c.book.preference==0);
        assert(c.estimates[0].breed==int(c.book.plan.steps.size()) && c.estimates[0].missing==c.book.plan.unmet);
        auto beforeCompare=c.book.revision;
        c.populate();assert(c.estimateRevision==beforeCompare && c.book.revision==beforeCompare);
        render(L"build/route-preference.png");
        press(538,279);assert(!c.preferenceOpen && c.book.preference==1);
        Snapshot sample{};
        for(auto& [id,e]:c.book.entries)sample.inventory[id]={Record::unseen,0};
        field::Pins familyGoal;familyGoal.counts[10004]=1;
        c.book.dirty=true;c.book.refresh(sample,familyGoal);
        assert(c.book.plan.families.at("demon")==1 && c.book.plan.families.at("dragon")==1);
        assert(!c.book.plan.actions.at(0).stocked);
        {
            auto held=std::make_shared<Snapshot>(sample);
            for(Species id:{10008u,10010u})held->inventory[id]={Record::recruited,1};
            auto& book=c.book;
            book.reserves[10008]=1;book.dirty=true;book.refresh(*held,familyGoal);
            assert(book.plan.families.at("demon")==1 && !book.plan.families.contains("dragon"));
            assert(book.availability(book.entries.at(10004).recipes.front(),held.get())==L"还缺 1 只");
            held->inventory[10008].owned=2;book.refresh(*held,familyGoal);
            assert(book.plan.families.empty() && book.plan.actions.at(0).stocked);
            field::Pins goals;goals.counts={{10004,1},{10008,1}};
            held->inventory[10004]={Record::recruited,1};held->inventory[10005]={Record::recruited,1};
            held->inventory[10008]={Record::unseen,0};book.reserves={{10004,1}};
            book.chosen[10008]=0;book.preference=3;book.dirty=true;book.refresh(*held,goals);
            assert(book.plan.missing.at(10004)==1 && book.plan.used.at(10004)==1);
            assert(field::Field({dqm4::v1::Status::ready,held}).shortage(10004,book.needs)==1);
            held->inventory[10004].owned=2;book.refresh(*held,goals);
            assert(book.plan.missing.empty() && book.plan.used.at(10004)==2);
            book.chosen.erase(10008);book.reserves.clear();book.dirty=true;
            std::cout<<"Protected family materials, overlapping collection goals and field shortage OK\n";
        }
        std::cout<<"Recipe selection, repeated-parent counts and family needs OK\n";
        field::Pins hunt;hunt.counts[10004]=1;
        c.book.preference=3;c.book.dirty=true;c.book.refresh(sample,hunt);
        assert(c.book.plan.steps.empty() && c.book.plan.missing.at(10004)==1);
        assert(c.book.fieldHint.find(L"夜晚")!=std::wstring::npos);
        assert(c.book.partner(10271,10029)==L"＋ 原型杀戮者");
        c.book.chosen[10004]=0;c.book.dirty=true;c.book.refresh(sample,hunt);
        assert(!c.book.plan.steps.empty());
        c.book.chosen.clear();
        c.frozen=std::make_shared<Snapshot>(sample);c.pins=hunt;c.book.dirty=true;c.act(Controls::routes);
        render(L"build/hunt.png");
        press(390,279);assert(c.selected==10004 && c.infoMode==Controls::habitats);
        c.act(Controls::detail);assert(c.tab==Controls::routes);
        std::cout<<"Hunt preference, hunt hints and manual recipe precedence OK\n";
        auto begin=Clock::now();
        for(int pref=0;pref<4;++pref)for(auto& [id,e]:c.book.entries){
            field::Pins goal;goal.counts[id]=1;
            c.book.preference=pref;c.book.dirty=true;
            c.book.refresh(sample,goal);
            assert(!c.book.lines.empty());
            assert(!c.book.plan.steps.empty() || c.book.plan.missing.contains(id));
            for(auto [x,n]:c.book.plan.used)assert(n==0);
        }
        std::cout<<"2320 full-catalog route cases OK in "<<std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-begin).count()<<" ms\n";
        auto snapshot=std::make_shared<Snapshot>(sample);
        snapshot->inField=true;snapshot->inventory.clear();
        Species raw=1;
        for(auto& [id,e]:c.book.entries){
            c.book.bind(raw,e.label);
            snapshot->inventory[raw++]={Record::recruited,int(id%4)};
        }
        Reading data{dqm4::v1::Status::ready,snapshot};
        c.book.checkAt=GetTickCount64()+10000;c.book.update(data);
        for(auto& [id,e]:c.book.entries)assert(data.data->lookup(id).owned==int(id%4));
        std::cout<<"580 simulated inventory translations OK\n";
        {
            assert(c.art.skillCtx.talents.contains(L"觉醒术士") && c.art.skillCtx.talents.at(L"觉醒术士").inputs.size()==2);
            const auto& ctx=c.art.skillCtx;
            const auto& talents=ctx.talents;
            assert(talents.at(L"攻击力提升４").kind==SkillNode::evolve);
            assert(c.art.innateSkill.at(10002)==L"和心");
            size_t random=0,rewards=0,pairs=0,recipes=0;
            for(const auto& [key,node]:talents){
                assert(!node.owners.empty() || !node.inputs.empty() || node.kind==SkillNode::reward);
                for(auto oid:node.owners)assert(c.book.entries.contains(oid));
                for(const auto& sub:node.inputs)assert(talents.contains(sub));
                if(node.kind==SkillNode::reward){++rewards;assert(!node.requirement.empty());}
                if(node.kind==SkillNode::random)random+=node.owners.size();
                if(!node.inputs.empty())++recipes;
                if(node.optionalPair())++pairs;
            }
            assert(random==419 && rewards==7 && pairs==5 && recipes==54);
            Snapshot stock{};
            field::Pins goals;goals.toggleSkill(L"伟大咒文ＳＰ");
            auto own=[&](const wchar_t* key){
                stock.inventory[talents.at(key).owners.front()]={Record::recruited,1};
            };
            own(L"光之心");own(L"冰结之心");own(L"异常解除");own(L"ＨＰ恢复");
            c.book.refresh(stock,goals,&ctx);
            auto picks=[&](const wchar_t* key){return c.book.skillChoices.at(key);};
            using Names=std::vector<std::wstring>;
            assert(picks(L"神圣暴雪ＳＰ")==Names({L"冰结之精髓",L"光之精髓"}));
            assert(picks(L"超恢复ＳＰ").front()==L"全体恢复");
            for(auto oid:talents.at(L"水之心").owners)assert(!c.book.skillSources.contains(oid));
            stock.inventory.clear();own(L"水之心");own(L"风之心");own(L"异常解除");
            c.book.refresh(stock,goals,&ctx);
            assert(picks(L"神圣暴雪ＳＰ")==Names({L"水之精髓",L"风之精髓"}));
            assert(picks(L"超恢复ＳＰ")==Names({L"全体恢复",L"异常解除"}));
            stock.inventory.clear();own(L"黄剑");own(L"蓝剑");own(L"绿剑");
            stock.inventory[talents.at(L"黄剑").owners.front()]={Record::recruited,2};
            own(L"暗之心");own(L"爆炸之心");own(L"气息");own(L"暴雪");
            goals={};goals.toggleSkill(L"剑豪ＳＰ");c.book.refresh(stock,goals,&ctx);
            assert(picks(L"剑豪ＳＰ")==Names({L"爆冰剑技",L"风雷剑技"}));
            assert(picks(L"黑暗爆炎ＳＰ")==Names({L"暗之精髓",L"爆炸之精髓"}));
            assert(picks(L"大吐息ＳＰ")==Names({L"冰狱",L"吐息至尊"}));
            assert(std::any_of(c.book.tips.begin(),c.book.tips.end(),[](const auto& t){return t.second.find(L"黄剑 ×2")!=std::wstring::npos;}));
            goals={};goals.toggleSkill(L"水之防护");goals.toggleSkill(L"奇迹防护ＳＰ");
            own(L"水之防护");c.book.refresh(stock,goals,&ctx);
            assert(c.book.skillSources.at(10003).find(L"随机")!=std::wstring::npos);
            assert(!c.book.synergyNotes.contains(10003));
            assert(std::any_of(c.book.lines.begin(),c.book.lines.end(),[](const auto& l){return l.find(L"奇迹防护ＳＰ")!=std::wstring::npos;}));
            assert(std::any_of(c.book.tips.begin(),c.book.tips.end(),[](const auto& t){return t.second.find(L"100 枚小徽章")!=std::wstring::npos;}));
            std::cout<<"318 skill sources, random/reward labels, constrained pairs and inventory replanning OK\n";
            c.pins={};c.pins.counts[10004]=1;c.pins.labels[10004]=c.book.entries.at(10004).label;
            assert(c.pins.toggleMonsterSkill(10004,L"攻击力提升４"));
            assert(c.pins.toggleMonsterSkill(10004,L"觉醒术士"));
            c.pins.toggleSkill(L"伟大咒文ＳＰ");
            assert(c.pins.saveSkills(root/L"skills.txt"));
            field::Pins reloaded;reloaded.counts[10004]=1;reloaded.loadSkills(root/L"skills.txt");
            assert(reloaded.hasSkill(L"伟大咒文ＳＰ") && reloaded.hasMonsterSkill(10004,L"攻击力提升４") && reloaded.hasMonsterSkill(10004,L"觉醒术士"));
            c.book.preference=0;c.book.dirty=true;c.book.refresh(sample,c.pins,&c.art.skillCtx);
            assert(!c.book.skillSources.empty());
            bool foundSkillLine=false;
            for(auto& l:c.book.lines)if(l.find(L"技能目标")!=std::wstring::npos){foundSkillLine=true;break;}
            assert(foundSkillLine);
            c.goalsMode=0;c.act(Controls::goals);render(L"build/goals_build.png");
            c.act(Controls::startBindSkill,10004);c.act(Controls::finishBindSkill);
            assert(c.tab==Controls::goals && !c.selected && c.previewId==10004);
            c.act(Controls::goalsSubTab,1);
            c.act(Controls::removeSkillGoal,0);assert(c.pins.skills.empty());
            c.act(Controls::undoWish);assert(c.pins.skills==reloaded.skills);
            c.previewTalent(c.previewSkill,true);
            c.act(Controls::viewSkillRoute,0);
            assert(c.tab==Controls::routes && c.treeView && c.routeSkillIdx==0);
            press(80,592);
            assert(c.tab==Controls::goals && c.goalsMode==1 && c.skillLocked);
            c.act(Controls::goalsSubTab,0);
            c.act(Controls::startBindSkill,10004);c.act(Controls::jump,10004);
            c.act(Controls::remove,10004);c.act(Controls::back);
            assert(c.tab==Controls::goals && !c.bindMonster && c.history.empty() && !c.pins.counts.contains(10004));
            c.pins=reloaded;c.book.dirty=true;
            c.act(Controls::routes);c.treeView=false;c.act(Controls::selectRouteSkill,0);
            assert(c.treeView && c.routeSkillIdx==0);render(L"build/skill_tree.png");
            size_t allRows=c.routeRowMap.size();
            c.act(Controls::toggleRouteFocus);assert(c.routeFocusOnly && c.routeRowMap.size()<allRows && !c.routeRowMap.empty());
            c.act(Controls::toggleRouteFocus);assert(!c.routeFocusOnly && c.routeRowMap.size()==allRows);
            auto darkIdx=std::find(c.art.talentOrder.begin(),c.art.talentOrder.end(),L"黑暗爆炎ＳＰ");
            assert(darkIdx!=c.art.talentOrder.end());
            c.act(Controls::drillSkill,Species(darkIdx-c.art.talentOrder.begin()));
            assert(c.skillDrillStack.size()==1 && c.skillDrillStack.back()==L"黑暗爆炎ＳＰ");
            render(L"build/skill_tree_drill.png");
            c.act(Controls::drillSkillBack);assert(c.skillDrillStack.empty());
            c.pins={};c.pins.skills={L"攻击力提升４"};
            auto stocked=std::make_shared<Snapshot>(sample);
            stocked->inventory[10004]={Record::recruited,1};
            Individual carrier;carrier.species=10004;carrier.uid=17;carrier.skills={{L"攻击力提升２",140}};
            c.book.activeSlot=1;c.book.units={carrier};c.book.reserves.clear();c.book.dirty=true;
            c.frozen=stocked;c.page=0;c.populate();
            assert(c.book.skillRoutes.at(L"攻击力提升４").steps.size()==2);
            assert(c.book.skillRoutes.at(L"攻击力提升４").nextTraining.find(L"还差 60 SP")!=std::wstring::npos);
            render(L"build/route-allocation.png");
            c.pins.counts={{10004,1},{10008,1},{10029,2}};
            c.pins.monsterSkills[10004]={L"攻击力提升２",L"全体恢复"};
            stocked->inventory[10029]={Record::recruited,2};
            c.book.preference=0;c.book.priority=0;c.book.dirty=true;c.populate();
            c.act(Controls::showTraining);
            assert(c.trainingOpen && c.book.training.size()==4);
            render(L"build/training-progress.png");
            auto nextSkill=std::find_if(c.book.training.begin(),c.book.training.end(),[](const auto& r){return r.target==10004;});
            assert(nextSkill!=c.book.training.end() && nextSkill->skill==L"全体恢复" && !nextSkill->complete());
            press(766,188+81*int(nextSkill-c.book.training.begin()));
            assert(!c.trainingOpen && c.routeFocusOnly && c.routeSkillIdx>=0 && !c.routeRowMap.empty());
            assert(c.pins.allWantedSkills().at(c.routeSkillIdx)==L"全体恢复");
            for(auto idx:c.routeRowMap)assert(c.book.lineGroup[idx]==L"S:全体恢复");
            c.pins.counts[10005]=1;c.act(Controls::showTraining);c.act(Controls::trainingNext);
            render(L"build/training-next.png");assert(c.trainingPage==1);
            c.act(Controls::trainingPrev);assert(c.trainingPage==0);
            c.act(Controls::showTraining);assert(!c.trainingOpen);
            c.act(Controls::prefer);assert(c.preferenceOpen);
            render(L"build/route-comparison.png");
            c.act(Controls::prefer);assert(!c.preferenceOpen && c.book.preference==0);
            std::filesystem::remove(root/L"skills.txt");
            std::cout<<"Skill wishlist, monster builds, skill routes, focus filter and drill-down OK\n";
        }
        std::filesystem::remove(root/L"route.ini");
        std::cout<<"Chinese catalog, recipes, four ancestors, duplicate parents, allocation and replan OK\n";
        {
            // Training planner (metal carry, lock, 3-tier EXP queue, graduation, SP evolution, persistence & UI)
            auto trainDir=root/L"dqm4-training-test";
            std::filesystem::create_directories(trainDir);
            Controls tc;tc.offline=true;tc.directory=trainDir;
            tc.book.load(L"data");tc.art.load(L"data");
            tc.book.autoSaveHash=0x1122334455667788ULL;tc.book.activeSlot=1;tc.book.waitingForSave=false;
            // Species 10132 = 金属猎人 (has 金属猎人 + 1~2次行动), 10001 = 史莱姆
            auto makeUnit=[](uint32_t uid,Species sp,int lv,int party,int sz=1,std::wstring sk=L"",int skSp=0,int unspent=0){
                Individual u;u.uid=uid;u.species=sp;u.level=lv;u.party=party;u.size=sz;u.plus=0;u.unspentSp=unspent;u.synced=true;
                if(!sk.empty())u.skills.push_back({sk,skSp});
                return u;
            };
            tc.book.units={
                makeUnit(1,10001,15,1,1,L"史莱姆源力",10,0),
                makeUnit(2,10132,12,2,1,L"大力士",50,0), // 金属猎人 + 魔神斩
                makeUnit(3,10001,12,3,1,L"火之心",60,40), // Lv.12 + 60+40=100 SP -> auto-detects 火之精髓 ready!
                makeUnit(4,10001,10,3,1), // Lv.10 ready!
                makeUnit(5,10001,4,3,1),
                makeUnit(6,10001,5,3,1),
                makeUnit(7,10001,6,3,1),
                makeUnit(8,10001,7,3,1),
                makeUnit(9,10001,3,3,1),
                makeUnit(10,10001,2,3,1)
            };
            Snapshot snap{};snap.inField=true;
            snap.inventory[10001]={Record::recruited,9};
            snap.inventory[10132]={Record::recruited,1};
            tc.book.refresh(snap,tc.pins,&tc.art.skillCtx);
            tc.advisor.update(tc.book,tc.art,true,{});
            tc.trainer.sync(tc.advisor,tc.book,tc.art,tc.pins,trainDir);
            assert(tc.trainer.initialized && !tc.trainer.carryPool.empty());
            assert(tc.trainer.carryPool.front().uid==2); // 金属猎人 beats plain 史莱姆
            // Lock carry #2 and add 8 manual trainees -> 3 front(100%), 4 bench(50%), 1 paddock(25%)
            tc.trainer.toggleLockCarry(2);
            for(size_t i=2;i<tc.book.units.size();++i)tc.trainer.addOrUpdateTrainee(tc.book.units[i],tc.art);
            // Set unit #4 explicitly to Lv.10 goal so it is graduated
            for(auto& g:tc.trainer.manualTrainees)if(g.uid==4){g.kind=TraineeGoal::goalLevel;g.targetValue=10;}
            tc.trainer.persist();
            tc.trainer.sync(tc.advisor,tc.book,tc.art,tc.pins,trainDir);
            assert(tc.trainer.slotsUsed[0]==4 && tc.trainer.slotsUsed[1]==4);
            assert(tc.trainer.paddockSlots.size()==1);
            assert(tc.trainer.totalReady()>=2); // unit #3 (SP 60+40>=100) and unit #4 (Lv.10>=10)
            // Rotate graduated out -> paddock trainee promotes into active slots
            int rotated=tc.trainer.rotateGraduated();
            assert(rotated>=1);
            tc.trainer.sync(tc.advisor,tc.book,tc.art,tc.pins,trainDir);
            assert(tc.trainer.paddockSlots.empty());
            // Persistence reload check + save isolation check
            TrainingPlanner reloaded;
            reloaded.sync(tc.advisor,tc.book,tc.art,tc.pins,trainDir);
            assert(reloaded.lockedCarries.size()==1 && reloaded.lockedCarries.front()==2);
            tc.book.autoSaveHash=0x9988776655443322ULL;
            reloaded.sync(tc.advisor,tc.book,tc.art,tc.pins,trainDir);
            assert(reloaded.lockedCarries.empty() && reloaded.manualTrainees.empty());
            // UI render test for 代练养成 + picker + paddock + 抓怪 scene
            tc.book.autoSaveHash=0x1122334455667788ULL;
            tc.tab=Controls::nearby;tc.advisorOpen=true;tc.trainingView=true;tc.partyView=false;
            tc.trainer.sync(tc.advisor,tc.book,tc.art,tc.pins,trainDir);
            Bitmap tbmp(Controls::width,Controls::height,PixelFormat32bppARGB);
            Graphics tg(&tbmp);
            tc.paint(tg);
            tc.act(Controls::trainOpenPicker);tc.paint(tg);
            tc.act(Controls::trainOpenPaddock);tc.paint(tg);
            tc.act(Controls::partyToggle);tc.act(Controls::partyScene,2);tc.paint(tg);
            assert(std::wstring(PartyPlanner::scenes[2])==L"抓怪");
            {
                auto beforeRise=tc.frozen;
                auto inventory=std::make_shared<Snapshot>();
                for(const auto& [id,entry]:tc.book.entries)
                    inventory->inventory[id]={Record::recruited,entry.rank=="E"?1:0};
                tc.frozen=inventory;tc.populate();tc.act(Controls::riseShow);tc.paint(tg);
                assert(tc.riseView && !tc.rises.empty());
                assert(tbmp.Save(L"build/ranch-upgrades.png",&png)==Ok);
                for(const auto& t:tc.rises){
                    std::set<Species> used;
                    for(int i=0;i<int(t.nodes.size());++i){
                        const auto& n=t.nodes[i];
                        if(n.end==i+1){
                            assert(tc.book.entries.at(n.id).rank=="E" && used.insert(n.id).second);
                        }else{
                            Species a=t.nodes[i+1].id,b=t.nodes[t.nodes[i+1].end].id;
                            const auto& recipes=tc.book.entries.at(n.id).recipes;
                            assert(std::any_of(recipes.begin(),recipes.end(),[&](const Recipe& r){return tc.book.matches(r,a,b);}));
                        }
                    }
                }
                tc.act(Controls::riseTree,0);tc.paint(tg);
                assert(tc.trailView && tc.itinerary.nodes.size()>=3);
                const auto material=tc.itinerary.nodes.back().id;
                tc.act(Controls::trailUpgrades,material);tc.paint(tg);
                auto& picker=tc.desk.picker;
                assert(picker.active && picker.group==TrailPicker::upgrades && !picker.paths.empty());
                for(const auto& result:picker.paths){
                    bool used=false;
                    for(int i=1;i<int(result.nodes.size());++i)if(result.nodes[i].end==i+1 && result.nodes[i].id==material)used=true;
                    assert(used);
                    for(int i=1;i<int(result.nodes.size());++i)if(result.nodes[i].end>i+1){
                        auto part=result.branch(i);
                        assert(part.nodes.front().parent==-1 && !part.nodes.front().depth);
                        assert(part.upstream.contains(result.nodes[0].id) && part.nodes.front().end==int(part.nodes.size()));
                        auto assembled=result;
                        assert(assembled.replaceBranch(i,part) && assembled.samePlan(result));
                    }
                    auto steps=result.pairings();
                    assert(!steps.empty() && steps.size()==result.nodes.size()/2 && steps.back().child==result.nodes[0].id);
                    std::set<Species> supply;
                    for(int i=1;i<int(result.nodes.size());++i)if(result.nodes[i].end==i+1)supply.insert(result.nodes[i].id);
                    std::multiset<Species> available(supply.begin(),supply.end());
                    for(auto [a,b,target]:steps){
                        for(auto id:{a,b}){auto it=available.find(id);assert(it!=available.end());available.erase(it);}
                        available.insert(target);
                    }
                    assert(available.size()==1 && *available.begin()==result.nodes.front().id);
                }
                assert(tbmp.Save(L"build/tree-material.png",&png)==Ok);
                {Bitmap view(1366,810);{Graphics g(&view);tc.desk.paint(tc,g,1366,810);}
                 assert(view.Save(L"build/tree-upgrades.png",&png)==Ok);}
                tc.desk.invoke(tc,{{},TrailDesk::pickTarget,int(picker.picked()),{}});
                assert(!picker.active && tc.itinerary.nodes.front().id==picker.picked());
                tc.act(Controls::trailReturn);tc.act(Controls::trailFind);
                auto invokePicker=[&](TrailDesk::Command cmd,int index=0){
                    tc.desk.invoke(tc,{{},cmd,index,{}});tc.paint(tg);
                };
                invokePicker(TrailDesk::pickGroup,TrailPicker::ranch);
                invokePicker(TrailDesk::pickRank,3);
                {Bitmap view(1366,810);{Graphics g(&view);tc.desk.paint(tc,g,1366,810);}
                 assert(view.Save(L"build/tree-stock.png",&png)==Ok);}
                auto cardLink=std::find_if(tc.desk.links.begin(),tc.desk.links.end(),[](auto& l){return l.cmd==TrailDesk::fromMaterial;});
                assert(cardLink!=tc.desk.links.end());
                auto box=cardLink->rect;assert(tc.desk.hit(box.x+box.w/2,box.y+box.h/2)==&*cardLink);
                picker.query=tc.book.name(material);picker.restart();picker.refresh(tc);
                invokePicker(TrailDesk::fromMaterial,int(material));
                assert(picker.stockFilter && picker.query.empty() && !picker.rank && !picker.results.empty());
                invokePicker(TrailDesk::pickGroup,TrailPicker::team);
                assert(!picker.material && !picker.stockFilter);
                invokePicker(TrailDesk::pickGroup,TrailPicker::ranch);
                assert(picker.query==tc.book.name(material) && picker.rank==3);
                invokePicker(TrailDesk::pickGroup,TrailPicker::upgrades);
                assert(picker.material==material && picker.stockFilter && !picker.results.empty());
                invokePicker(TrailDesk::cancelBrowse);
                assert(picker.group==TrailPicker::ranch && picker.rank==3 && picker.picked()==material &&
                       picker.query==tc.book.name(material) && !picker.material);
                auto reserves=tc.book.reserves;tc.book.reserves[material]=1;
                picker.invalidate();tc.paint(tg);
                assert(!picker.freeCount(material) && !picker.stockNotes(tc,material).empty());
                auto blockedLink=std::find_if(tc.desk.links.begin(),tc.desk.links.end(),[&](auto& l){
                    return l.cmd==TrailDesk::checkStock && l.index==int(material);
                });
                assert(blockedLink!=tc.desk.links.end());
                invokePicker(TrailDesk::checkStock,int(material));assert(picker.picked()==material);
                invokePicker(TrailDesk::manageRanch,int(material));
                assert(!tc.trailView && tc.inRanch() && tc.infoMode==Controls::monsterUnits &&
                       tc.ids.size()==1 && tc.ids.front()==material);
                assert(tc.ranchAvailable.at(material)<=0);
                assert(std::none_of(tc.hits.begin(),tc.hits.end(),[&](auto& h){
                    return h.action==Controls::trailUpgrades && h.id==material;
                }));
                tc.act(Controls::back);tc.paint(tg);
                assert(tc.trailView && picker.active && picker.picked()==material);
                invokePicker(TrailDesk::freeOnly);assert(picker.onlyFree && !picker.picked());
                invokePicker(TrailDesk::freeOnly);assert(!picker.onlyFree && picker.picked()==material);
                invokePicker(TrailDesk::fromMaterial,int(material));
                assert(picker.results.empty() && picker.materialUnavailable);
                {Bitmap view(1024,600);{Graphics g(&view);tc.desk.paint(tc,g,1024,600);}
                 assert(view.Save(L"build/tree-reserved.png",&png)==Ok);}
                assert(std::any_of(tc.desk.links.begin(),tc.desk.links.end(),[](auto& l){return l.cmd==TrailDesk::clearFind && l.index==2;}));
                invokePicker(TrailDesk::clearFind,2);
                assert(!picker.material && !picker.results.empty() && picker.group==TrailPicker::upgrades);
                for(auto& route:picker.paths)for(int i=1;i<int(route.nodes.size());++i)
                    if(route.nodes[i].end==i+1)assert(route.nodes[i].id!=material);
                invokePicker(TrailDesk::cancelBrowse);assert(picker.picked()==material && picker.rank==3);
                tc.book.reserves=std::move(reserves);
                invokePicker(TrailDesk::cancelBrowse);assert(!tc.trailView && tc.riseView);
                tc.act(Controls::partyToggle);
                tc.frozen=beforeRise;tc.populate();tc.paint(tg);
            }
            // Dual-track stage blueprint + SP precursor tracker + metal carry tests
            {
                const auto& archs=StageGuide::archetypes();
                assert(archs.size()==4);
                for(const auto& arch:archs){
                    for(int stIdx=0;stIdx<4;++stIdx){
                        for(const auto& sc:arch.slots){
                            assert(tc.book.entries.contains(sc.speciesAt(stIdx)));
                            for(const wchar_t* sk:sc.skillsAt(stIdx))if(sk && *sk)assert(tc.art.talentInfo.contains(sk));
                            auto plan=StageGuide::loadout(sc,stIdx,tc.art);
                            assert(!plan.adjusted && plan.wish().size()==3);
                            assert(plan.move==sc.primaryMove[stIdx] && plan.sp>0 && !plan.explanation.empty());
                            const auto& stats=tc.art.profiles.at(sc.speciesAt(stIdx));
                            const auto& move=tc.art.abilities.at(plan.move);
                            // Flag offensive presets fighting the monster's stronger stat for manual review.
                            if(move.tags.contains(L"攻击") && plan.skills[1].starts_with(L"智力提升"))
                                assert(stats.cap[5]>=stats.cap[2]);
                            if(move.tags.contains(L"攻击") && plan.skills[1].starts_with(L"攻击力提升"))
                                assert(stats.cap[2]>=stats.cap[5]);
                        }
                    }
                }
                // Check SP precursor tracking: unit with 攻击力提升１ (20 SP + 10 unspent) -> missing 55 SP for 攻击力提升２
                Individual preU;
                preU.uid=99;preU.species=6+Book::offset;preU.party=2;preU.size=1;preU.level=12;
                preU.unspentSp=10;preU.skills={{L"攻击力提升１",20}};preU.synced=true;
                tc.book.units.push_back(preU);
                auto skAsset=StageGuide::trackSkillAsset(L"攻击力提升３",L"属性凹点",tc.book,tc.art);
                assert(skAsset.state==1 && skAsset.carrierUid==99 && skAsset.precursorTree==L"攻击力提升１");
                assert(skAsset.requiredSp==85 && skAsset.missingSp==55);
                // Stage detection across 4 stages
                Exploration ex;ex.catalog(tc.book);ex.manual=true;
                assert(StageGuide::detectStage(ex)==0);
                ex.toggleRegion(2); // 大木地区 -> S2
                assert(StageGuide::detectStage(ex)==1);
                ex.toggleRegion(4); // 大树地区 -> S3
                assert(StageGuide::detectStage(ex)==2);
                ex.toggleRegion(5); // 魔界 -> S4
                assert(StageGuide::detectStage(ex)==3);
                // Blueprint evaluation + dynamic action queue
                auto ev=StageGuide::evaluate(0,1,ex,tc.book,tc.art);
                assert(!ev.actions.empty());
                bool hasTrainSp=false;
                for(const auto& a:ev.actions)if(a.kind==BlueprintAction::kindTrainSp && a.trainUid==99)hasTrainSp=true;
                assert(hasTrainSp);
                // Metal carry recommendations for all 3 tiers
                for(int t=0;t<3;++t){
                    auto recs=StageGuide::recommendMetalCarries(t,ex,tc.book,tc.art);
                    assert(!recs.empty());
                    for(const auto& r:recs){
                        assert(tc.book.entries.contains(r.species));
                        assert(tc.art.talentInfo.contains(r.recSkills[0]));
                        assert(tc.art.talentInfo.contains(r.recSkills[1]));
                    }
                }
                // UI render (checklist + slot 3-skill view) + one-click train SP + apply + undo
                tc.act(Controls::stageToggle);tc.paint(tg);
                tc.act(Controls::stageArch,0);tc.act(Controls::stageTier,0);
                tc.act(Controls::stageSlot,1);tc.paint(tg);
                assert(tbmp.Save(L"build/stage-breath.png",&png)==Ok);
                auto preview=StageGuide::evaluate(0,0,tc.exploration,tc.book,tc.art);
                assert(preview.slots[1].target==10263 && preview.slots[1].focus.find(L"火之气息")!=std::wstring::npos);
                assert(preview.slots[1].skills[1].targetName==L"敏捷提升２");
                assert(preview.slots[1].skills[0].summary.find(L"目标固有")!=std::wstring::npos);
                const auto beforeStageSkills=tc.pins.monsterSkills;
                tc.act(Controls::stageApply);
                const auto recommended=StageGuide::loadout(archs[0].slots[1],0,tc.art).wish();
                assert(tc.pins.monsterSkills.at(10263)==recommended);
                tc.act(Controls::undoWish);
                assert(tc.pins.monsterSkills==beforeStageSkills);
                tc.act(Controls::stageArch,0);tc.act(Controls::stageTier,1);tc.paint(tg);
                tc.act(Controls::stageSlot,0);tc.paint(tg);
                auto pinsBefore=tc.pins.counts;
                tc.act(Controls::stageApply);
                assert(tc.pins.counts.size()>pinsBefore.size());
                assert(tc.pins.hasMonsterSkill(132+Book::offset,L"攻击力提升３"));
                tc.act(Controls::undoWish);
                assert(tc.pins.counts==pinsBefore);
                const Species stageTarget=132+Book::offset;
                tc.act(Controls::trailStagePreview);
                assert(tc.trailView && tc.itinerary.nodes.front().id==stageTarget && tc.desk.proposal);
                assert(tc.pins.counts==pinsBefore && tc.itinerary.nodes.front().keep.size()==1 && tc.itinerary.loadout().size()==3);
                tc.act(Controls::trailReturn);
                assert(tc.inAdvisor() && tc.stageView && tc.stageSlotIdx==0 && tc.stageTierIdx==1);
                tc.act(Controls::stageApplySlot);
                assert(tc.inAdvisor() && tc.stageView && tc.trailView && tc.itinerary.nodes.front().id==stageTarget);
                assert(tc.pins.hasMonsterSkill(stageTarget,L"攻击力提升３"));
                tc.act(Controls::trailReturn);tc.paint(tg);
                assert(tc.stageSlotIdx==0 && tc.stageTierIdx==1 && tc.stageRightMode==1);
                assert(tbmp.Save(L"build/slot-plan.png",&png)==Ok);
                tc.act(Controls::trailOpen,stageTarget);tc.paint(tg);
                assert(tc.trailView && tc.itinerary.nodes.size()>=3);
                assert(tbmp.Save(L"build/full-trail.png",&png)==Ok);
                auto& desk=tc.desk;
                auto invoke=[&](TrailDesk::Command cmd,int index=0,std::wstring key=L""){
                    desk.invoke(tc,{{},cmd,index,key});tc.paint(tg);
                };
                invoke(TrailDesk::fold);assert(desk.visible.size()==1);
                invoke(TrailDesk::locate,2);
                assert(desk.visible.size()>=3 && tc.itinerary.focus==2);
                auto pickedId=tc.itinerary.nodes[2].id;
                auto card=desk.card(2);
                invoke(TrailDesk::section,1);
                assert(desk.page.tab==1 && tc.trailView && tc.stageView);
                invoke(TrailDesk::skill,0,L"攻击力提升３");
                assert(std::any_of(desk.links.begin(),desk.links.end(),[](auto& l){return l.key==L"攻击力提升２";}));
                invoke(TrailDesk::skill,0,L"攻击力提升２");
                invoke(TrailDesk::back);assert(desk.page.talent==L"攻击力提升３");
                invoke(TrailDesk::back);assert(desk.page.talent.empty() && desk.page.tab==1);
                invoke(TrailDesk::section,3);invoke(TrailDesk::inspect,int(stageTarget));
                assert(desk.page.other==stageTarget);
                invoke(TrailDesk::back);assert(!desk.page.other && desk.page.tab==3);
                invoke(TrailDesk::section,4);
                assert(desk.card(2).x==card.x && desk.card(2).y==card.y);
                assert(tc.trailView && tc.itinerary.focus==2 && tc.itinerary.nodes[2].id==pickedId);
                tc.act(Controls::trailPick,1);tc.act(Controls::trailPin);
                assert(tc.trailFixed && tc.storedTrail.anchor==1 && !tc.trailError);
                tc.act(Controls::trailRoot);
                auto originalGoals=tc.pins.monsterSkills;
                tc.act(Controls::trailSolo);tc.paint(tg);
                assert(tc.trailTrial==1 && !tc.trailFixed && tc.itinerary.nodes.front().keep.size()==3);
                tc.act(Controls::trailSolo);tc.paint(tg);
                assert(tc.trailTrial==2 && tc.itinerary.nodes.front().keep.empty());
                tc.act(Controls::trailPin);assert(tc.storedTrail.anchor==1 && tc.pins.monsterSkills==originalGoals);
                tc.act(Controls::trailSaved);tc.act(Controls::trailPick,1);
                auto oldHash=tc.book.autoSaveHash;
                auto pinnedSize=tc.itinerary.nodes.size();
                tc.book.waitingForSave=true;tc.syncTrail();
                assert(tc.trailPath.empty() && tc.itinerary.nodes.empty() && tc.storedTrail.nodes.empty());
                tc.book.waitingForSave=false;
                tc.book.autoSaveHash=0x9876;tc.syncTrail();
                assert(tc.storedTrail.nodes.empty() && tc.itinerary.nodes.empty() && !tc.trailView);
                tc.book.autoSaveHash=oldHash;tc.syncTrail();
                assert(tc.storedTrail.anchor==1 && tc.storedTrail.nodes.size()==pinnedSize);
                tc.act(Controls::trailSaved);
                auto blockedTmp=tc.trailPath;blockedTmp+=L".tmp";
                assert(std::filesystem::create_directory(blockedTmp));
                tc.act(Controls::trailPin);
                assert(tc.trailError && tc.trailFixed && tc.storedTrail.anchor==1);
                tc.act(Controls::trailRoot);tc.act(Controls::trailPin);
                assert(tc.trailError && tc.storedTrail.anchor==1 && tc.itinerary.anchor==1);
                assert(std::filesystem::remove(blockedTmp));
                tc.act(Controls::trailSaved);tc.act(Controls::trailPin);tc.act(Controls::trailReturn);tc.paint(tg);
                assert(tc.storedTrail.nodes.empty() && !tc.trailView);
                Trail decoded;
                assert(decoded.load(tc.trailPath,tc.book) && decoded.nodes.empty());
                std::ofstream(tc.trailPath)<<"TRAIL1 4 0 0 0 0 0\n10132 -1 0 a b 0\n10132 0 0 a b 0\n10132 0 0 a b 0\n10132 1 0 a b 0\n";
                assert(!decoded.load(tc.trailPath,tc.book));
                std::ofstream(tc.trailPath)<<"TRAIL1 0 0 0 0 0 0 trailing";
                assert(!decoded.load(tc.trailPath,tc.book));
                tc.act(Controls::planMonster,stageTarget);tc.paint(tg);
                assert(tc.tab==Controls::routes && tc.routeTarget==stageTarget && tc.routeSkillIdx==-1 && tc.treeView);
                const auto& branches=tc.book.branchNeeds.at(tc.book.plan.actions.size()-1);
                assert(branches[0].size()==1 && branches[1].size()==1);
                assert(branches[0][0].carry==L"攻击力提升２" && branches[0][0].firstSp==85);
                assert(branches[1][0].carry==L"ＨＰ提升１" && branches[1][0].firstSp==100);
                for(int side=0;side<2;++side){
                    const auto& task=branches[side].front();
                    assert(task.random && !task.generations && !task.formula.empty());
                    assert(tc.book.goalRoutes.at(tc.routeTarget).at(task.target).sources.at(task.skill).missing==1);
                    auto link=std::find_if(tc.hits.begin(),tc.hits.end(),[&](auto h){
                        return h.rect.x>450 && h.action==Controls::findPlace && h.id==task.donor;
                    });
                    assert(link!=tc.hits.end());
                    if(side==0){
                        tc.hover=int(link-tc.hits.begin());tc.paint(tg);
                        assert(tbmp.Save(L"build/branch-training.png",&png)==Ok);
                        tc.hover=-1;tc.paint(tg);
                    }
                }
                const auto& sword=tc.book.skillRoutes.at(L"剑术").sources.at(L"剑术");
                assert(sword.innate==1 && !sword.missing && sword.picks.empty());
                for(const auto& key:tc.pins.monsterSkills.at(tc.routeTarget)){
                    assert(std::any_of(tc.routeRowMap.begin(),tc.routeRowMap.end(),[&](size_t idx){
                        return tc.book.lineGroup.at(idx)==L"S:"+key;
                    }));
                }
                {
                    const auto parent=tc.book.entries.at(tc.routeTarget).recipes.front().parents.front();
                    auto carrier=makeUnit(155,parent,17,3,1,L"攻击力提升２",135);
                    carrier.skills.push_back({L"火之心",12});
                    carrier.skills.push_back({L"ＨＰ提升１",75});
                    tc.book.units.push_back(carrier);
                    auto old=tc.frozen;
                    auto fixture=std::make_shared<Snapshot>();
                    fixture->inventory[parent]={Record::recruited,1};
                    tc.frozen=fixture;tc.book.dirty=true;tc.populate();tc.paint(tg);
                    assert(tc.book.parentIds.at({tc.routeTarget,parent}).front()==155);
                    auto hit=std::find_if(tc.hits.begin(),tc.hits.end(),[&](auto h){return h.action==Controls::jump && h.id==parent;});
                    assert(hit!=tc.hits.end());
                    assert(tbmp.Save(L"build/inheritance-plan.png",&png)==Ok);
                    tc.hover=int(hit-tc.hits.begin());tc.paint(tg);
                    assert(tbmp.Save(L"build/parent-skills.png",&png)==Ok);
                    tc.hover=-1;tc.frozen=old;tc.book.units.pop_back();tc.book.dirty=true;tc.populate();tc.paint(tg);
                }
                auto skillHit=std::find_if(tc.hits.begin(),tc.hits.end(),[](auto hit){return hit.action==Controls::planSkill;});
                assert(skillHit!=tc.hits.end());
                tc.act(skillHit->action,skillHit->id);tc.paint(tg);
                assert(tc.isRouteSkillActive() && !tc.routeRowMap.empty());
                assert(tbmp.Save(L"build/slot-skill.png",&png)==Ok);
                tc.act(Controls::selectRouteTarget,tc.routeTarget);
                assert(!tc.isRouteSkillActive() && tc.activeRouteMonster()==10132);
                tc.act(Controls::back);
                assert(tc.inAdvisor());
                tc.act(Controls::undoWish);
                // Send precursor carrier #99 directly to TrainingPlanner with goalSp
                tc.act(Controls::stageTrainSkill,1); // slot 0, skill 1 (攻击力提升３ -> precursor 攻击力提升１)
                assert(tc.trainingView);
                bool queued99=false;
                for(const auto& g:tc.trainer.manualTrainees)
                    if(g.uid==99 && g.kind==TraineeGoal::goalSp && g.skillTree==L"攻击力提升１" && g.targetValue==85)queued99=true;
                assert(queued99);
                // Training guide UI render + add EXP carry
                tc.act(Controls::trainToggle);tc.act(Controls::trainOpenGuide);tc.paint(tg);
                tc.act(Controls::trainGuideWish,0);
                assert(tc.pins.counts.size()>pinsBefore.size());
                tc.act(Controls::undoWish);
                assert(tc.pins.counts==pinsBefore);
            }
            std::filesystem::remove_all(trainDir);
            std::cout<<"Training planner, metal carry, stage builds, 3-tier EXP queue, graduation, persistence and scout scene OK\n";
        }
        std::filesystem::remove(root/L"display.ini");std::filesystem::remove(root/L"targets.txt");std::filesystem::remove(root);
    }
    GdiplusShutdown(token);std::cout<<"Controls, persistence, reset and rendering OK\n";
}
