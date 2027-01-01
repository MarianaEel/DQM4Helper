#pragma once
#include "../src/trail_hud.hpp"

static void testFieldActions(const CLSID* png=nullptr){
    Book b;assert(b.load("data"));b.activeSlot=1;
    Profiles art;art.load("data");art.online=false;
    Snapshot snap{};snap.inField=true;
    field::Pins pins;HuntAccess access;Trail tree;TrailHud guide;
    constexpr Species sailor=10296,crow=10138,tail=10258;
    const std::wstring flame=L"爆炸之心",blast=L"爆炸之精髓",mind=L"智力提升１",mind2=L"智力提升２";
    const std::wstring mind3=L"智力提升３",mp=L"ＭＰ提升１",mp2=L"ＭＰ提升２";
    auto add=[&](Species id,uint32_t uid,int level,int spare,std::vector<LearnedSkill> skills){
        auto& unit=b.units.emplace_back();unit.species=id;unit.uid=uid;unit.level=level;unit.party=3;
        unit.synced=true;unit.unspentSp=spare;unit.skills=std::move(skills);
        auto& stock=snap.inventory[id];stock.record=Record::recruited;stock.owned=stock.owned.value_or(0)+1;
    };
    auto node=[&](Species id,int parent,int end,std::vector<std::wstring> keep){
        auto& n=tree.nodes.emplace_back();n.id=id;n.parent=parent;n.end=end;n.keep=std::move(keep);
        n.depth=parent<0?0:tree.nodes[parent].depth+1;
        n.note=end>int(tree.nodes.size())?L"技能配种 · 选回亲本":L"使用牧场个体";
    };
    node(sailor,-1,5,{blast,mind3,mp2});node(sailor,0,4,{blast,mind2});
    node(sailor,1,3,{flame,mind});node(crow,1,4,{mind});node(tail,0,5,{mp});
    pins.monsterSkills[sailor]=tree.nodes[0].keep;pins.counts[sailor]=1;
    add(sailor,101,17,34,{{flame,50},{mind,0}});
    add(crow,102,14,30,{{mind,0}});add(tail,103,15,69,{{mp,0},{mind,0}});
    auto fresh=[&](int limit=6,bool compact=false){
        guide.refresh(b,art,tree,snap,pins,access,7);
        assert(guide.current(b,7) && !guide.current(b,8));
        return guide.panel(b,art,tree,snap,limit,compact);
    };
    auto has=[](const Panel& p,const std::wstring& label,const std::wstring& val){
        return std::any_of(p.rows.begin(),p.rows.end(),[&](auto& r){return r.name==label && r.quantity==val;});
    };
    std::vector<Panel> stages;
    auto growing=fresh();
    assert(growing.action==L"培养亲本" && growing.step==L"第 1/2 次配种" && growing.rows.size()==4);
    assert(has(growing,L"陆行水手",L"再攒 36 SP") && has(growing,L"巨鸦",L"再攒 35 SP"));
    assert(has(growing,flame,L"已投 50 / 100") && has(growing,mind,L"已投 0 / 85"));
    assert(growing.clue.find(L"64 SP")!=std::wstring::npos && growing.clue.find(L"71 SP")!=std::wstring::npos);
    stages.push_back(growing);
    assert(fresh(6,true).summary==L"陆行水手 再攒 36 SP");
    ++b.revision;assert(!guide.current(b,7));
    b.units[0].party=1;
    auto choice=fresh();
    assert(choice.action==L"决定是否用队员" && has(choice,L"陆行水手",L"出战 · 待选用") && choice.rows.size()==2);
    assert(!guide.states[2].uid && guide.states[2].candidate && guide.missing.empty());
    b.units[0].guard=Individual::Guard::lock;
    assert(has(fresh(),L"陆行水手",L"已保护") && !guide.states[2].source());
    b.units[0].guard=Individual::Guard::allow;
    assert(fresh().action==growing.action);
    add(crow,105,9,400,{});assert(has(fresh(),L"巨鸦 Lv.14",L"再攒 35 SP"));
    b.units.back().level=14;assert(has(fresh(),L"巨鸦 #102",L"再攒 35 SP"));
    b.units.pop_back();snap.inventory[crow].owned=1;
    b.units[0].skills[1].sp=-1;
    b.units[1].level=7;
    auto uncertain=fresh();
    assert(uncertain.action==L"核对亲本 SP" && has(uncertain,L"陆行水手",mind+L" 投入未知"));
    b.units[0].skills[1].sp=0;b.units[1].level=14;
    b.units[0].unspentSp=-1;
    assert(fresh().action==L"核对亲本 SP");
    b.units[0].unspentSp=70;b.units[1].unspentSp=65;
    b.units[0].skills[0].sp=-1;assert(fresh().action==L"核对亲本 SP");b.units[0].skills[0].sp=50;
    auto allocate=fresh();
    assert(allocate.action==L"分配技能点" && allocate.rows.size()==5);
    assert(allocate.rows[0].name==L"陆行水手" && has(allocate,flame,L"+50 SP") && has(allocate,mind,L"+20 SP"));
    assert(allocate.rows[3].name==L"巨鸦" && allocate.rows[4].name==mind && allocate.rows[4].quantity==L"+65 SP");
    stages.push_back(allocate);
    auto shortCard=fresh(4);
    assert(shortCard.rows.size()==3 && shortCard.clue.find(L"另有")!=std::wstring::npos);
    b.units[0].unspentSp=0;b.units[0].skills={{flame,100},{mind,20}};
    auto partial=fresh();assert(partial.rows.size()==2 && partial.rows[0].name==L"巨鸦" && has(partial,mind,L"+65 SP"));
    b.units[1].skills[0].sp=65;b.units[1].unspentSp=0;
    access.breeding=false;assert(fresh().action!=L"回牧场配种");access.breeding=true;
    b.units[1].level=7;
    assert(has(fresh(),L"巨鸦",L"Lv.7 → 10"));b.units[1].level=14;
    auto breeding=fresh();
    assert(breeding.action==L"回牧场配种" && breeding.rows[0].name==L"陆行水手 × 巨鸦");
    assert(has(breeding,L"子代选回",L"陆行水手") && has(breeding,L"保留技能",blast) && has(breeding,L"",mind2));
    assert(breeding.clue.find(L"尾食怪")!=std::wstring::npos);
    auto detail=guide.panel(b,art,tree,snap,6,false,true);
    assert(detail.rows[0].name==L"陆行水手 #101 × 巨鸦 #102");
    assert(detail.clue.find(L"尾食怪 #103")!=std::wstring::npos);
    stages.push_back(breeding);
    // A sighting on a later branch temporarily takes precedence. Losing
    // sight of it must restore the actual pair without touching the route.
    access.places[tail]=L"原木地区 · 涡流海底 白天";
    auto originalTail=b.units.back();b.units.pop_back();snap.inventory[tail].owned=0;
    // The original was bred. Wild copies cannot supply its specific MP skill.
    assert(fresh().action==breeding.action && !guide.missing.contains(tail));
    constexpr Species pearl=10180;
    tree.nodes[4].id=pearl;access.places[pearl]=L"原木地区 · 盛夏海岸 白天/夜晚";
    snap.inventory[pearl]={Record::seen,0};
    assert(fresh().action==breeding.action && guide.missing.contains(pearl) && guide.missing.at(pearl)==1);
    snap.visible={{pearl,"",.5f,.5f}};
    auto catchNow=guide.panel(b,art,tree,snap,6);
    assert(catchNow.action==L"先抓附近的材料" && has(catchNow,L"珍珠史莱姆",L"缺 1 只") && has(catchNow,L"抓后核对",mp));
    snap.visible.clear();assert(guide.panel(b,art,tree,snap,6).action==breeding.action);
    tree.anchor=4;auto trip=fresh();assert(trip.action==L"捕获材料" && trip.clue==access.places.at(pearl));
    snap.inventory[pearl].owned.reset();assert(fresh().action!=trip.action && guide.missing.empty());
    tree.nodes[4].id=tail;tree.anchor=0;snap.inventory[tail].owned=1;b.units.push_back(originalTail);
    // The first offspring replaces a same-species parent at equal count.
    b.units.erase(b.units.begin(),b.units.begin()+2);
    snap.inventory[sailor].owned=0;snap.inventory[crow].owned=0;
    add(sailor,104,1,0,{{blast,0},{mind2,0}});
    auto second=fresh();
    assert(second.step==L"第 2/2 次配种" && second.action==L"培养亲本" && guide.states[1].ready && guide.states[2].covered);
    assert(has(second,L"陆行水手",L"Lv.1 → 10 · 再攒 200 SP") && !has(second,mind,L"已投 0 / 85"));
    assert(std::count_if(second.rows.begin(),second.rows.end(),[](auto& r){return r.name==L"陆行水手";})==1);
    tree.anchor=1;assert(fresh().action==L"培养亲本");tree.anchor=0;
    b.units.back().level=10;b.units.back().skills={{blast,0},{mind2,200}};
    b.units.front().skills={{mp,100},{mind,0}};
    auto last=fresh();
    assert(last.action==breeding.action && last.rows.size()==5 && last.step==second.step);
    b.units.back().skills={{blast,0},{mind3,0},{mp2,0}};
    const auto aim=TrailWork::goal(art,tree);
    assert(aim.sp>0 && fresh().action==L"培养成品");
    b.units.back().unspentSp=aim.sp;assert(fresh().action==L"分配技能点");
    b.units.back().skills[0].sp=aim.sp;assert(fresh().action==L"目标已完成");
    // A repeated leaf needs two distinct catches. A missing time window or
    // unknown inventory must never turn into an immediate catch instruction.
    b.units.clear();tree={};pins={};access={};snap.inventory.clear();
    node(sailor,-1,3,{blast});node(sailor,0,2,{flame});node(sailor,0,3,{flame});
    snap.inventory[sailor]={Record::seen,0};
    access.hints[sailor]={HuntAccess::Hint::timeWindow,L"原木地区 · 盛夏海岸 夜晚",L"夜晚"};
    assert(has(fresh(),L"陆行水手",L"仅夜晚") && guide.missing.empty());
    access.hints[sailor].state=HuntAccess::Hint::limited;
    access.places[sailor]=access.hints.at(sailor).place;
    auto both=fresh();assert(has(both,L"陆行水手",L"缺 2 只") && both.rows.size()==1);
    tree.anchor=2;assert(has(fresh(),L"陆行水手",L"缺 1 只"));
    tree.anchor=0;add(sailor,106,16,0,{{flame,50}});
    assert(has(fresh(),L"陆行水手",L"另抓 1 只") && guide.missing.at(sailor)==1);
    add(sailor,107,18,0,{{flame,50}});
    assert(fresh().action==L"回牧场配种");
    assert(fresh(6,true).height()==34 && growing.height()==212);
    assert(Panel{}.height()==82);
    std::cout<<"Field task cards: SP, spending, level gates, consent, catches, branch focus and offspring OK\n";
    if(png){
        Bitmap preview(1484,504);
        {
            Graphics g(&preview);configure(g);g.Clear(Color(0xff243752));g.ScaleTransform(1.75f,1.75f);
            int x=6;
            for(auto card:stages){
                card.box={x,8,274,card.height()};paintPanel(g,card);x+=281;
            }
        }
        assert(preview.Save(L"build/field-actions.png",png)==Ok);
    }
}
