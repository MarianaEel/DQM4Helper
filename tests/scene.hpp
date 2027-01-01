#pragma once
#include <array>
#include <deque>
#include <unordered_map>
#include <cstring>
struct FString {const wchar_t* Data;int Num,Max;};
struct FUObjectItem {void* obj;int serial;};
static constexpr uint32_t kSkipObjectFlags=0x18030;
static int numObjects=8;
static int* g_UObjectNumPtr=&numObjects;
static FUObjectItem slots[8]{};
static void* chunk=slots;
static void** chunks=&chunk;
static void*** g_UObjectChunksPtr=&chunks;
static bool SafeIsSlotStillAlive(FUObjectItem**,int n,void* obj,int idx,int serial){
    return idx>=0 && idx<n && slots[idx].obj==obj && slots[idx].serial==serial;
}
static bool SafeReadCompWorldPos(void* p,double* x,double* y,double* z){
    if(!p)return false;
    auto position=static_cast<double*>(p);
    *x=position[0];*y=position[1];*z=position[2];return true;
}
static auto g_NameCtor=+[](uint64_t* id,const wchar_t* text,int){
    static std::map<std::wstring,size_t> names;
    *id=names.emplace(text,names.size()+1).first->second;
};
static std::wstring FNameToWString(uint64_t){return {};}
#include "scene.inc"

namespace fixture {
using namespace companion::scene;
using namespace companion::loot;
struct Blob {
    alignas(8) unsigned char data[1024]{};
    template<class T> void put(size_t n,T v){
        assert(n+sizeof(T)<=sizeof(data));
        std::memcpy(data+n,&v,sizeof(T));
    }
    void text(int n,const wchar_t* s){
        auto length=int(std::wcslen(s))+1;
        put(n,FString{s,length,length});
    }
    void init(const wchar_t* label,Ptr super=nullptr){
        put(0x18,name(label));put(0x40,super);put(0x58,1024);
    }
};
struct Field {
    Blob actor,access,examine,pot,worldClass,world,levelClass,level,camera,jar,dt,table,rowType,map,row;
    double pos[3]={1000,0,0};
    std::deque<Blob> fields;
    void column(Blob& cls,const wchar_t* key,int offset,int size=16){
        auto& f=fields.emplace_back();
        f.put(0x18,read<Ptr>(cls.data,0x50));f.put(0x20,name(key));f.put(0x34,size);f.put(0x44,offset);
        cls.put(0x50,f.data);
    }
    Field(){
        actor.init(L"Actor");column(actor,L"RootComponent",0x1b8,8);
        access.init(L"FieldAccessObject",actor.data);column(access,L"_access_actor_component",0x280,8);
        examine.init(L"FieldExamineBase",access.data);column(examine,L"_guide_type",0x2a4,4);
        pot.init(L"FieldPotObject",examine.data);
        worldClass.init(L"World");world.put(0x10,worldClass.data);
        levelClass.init(L"Level");level.put(0x10,levelClass.data);level.put(0x20,world.data);
        camera.put(0x20,level.data);
        jar.put(0x10,pot.data);jar.put(0x20,level.data);jar.put(0x1b8,pos);
        jar.text(0x260,L"镇!罐1");jar.put(0x270,1);jar.put(0x2a0,0);
        dt.init(L"DataTable");column(dt,L"RowStruct",0x28,8);
        rowType.init(L"FixedRow");
        column(rowType,L"field_map_id",0);column(rowType,L"id",16);column(rowType,L"symbol",32);
        column(rowType,L"item",48);column(rowType,L"kind",64);column(rowType,L"num",80,4);
        table.put(0x10,dt.data);table.put(0x18,name(L"DT_FieldFixedItemPlacement"));
        table.put(0x28,rowType.data);table.put(0x30,map.data);table.put(0x38,1);table.put(0x3c,1);
        map.put(8,row.data);row.text(0,L"镇");row.text(16,L"罐1");row.text(32,L"壺");
        row.text(48,L"ちいさなメダル");row.text(64,L"道具");row.put(80,1);
    }
    void discover(){
        slots[1]={jar.data,1};slots[2]={table.data,2};
        scan.begin();
        scan.observe(jar.data,pot.data,1,1);
        scan.observe(table.data,dt.data,2,2);
        scan.finish();scan.camera=camera.data;
    }
};
inline void testRuntimeLoot(){
    Field f;
    Blob table,area,row,contact,closet;
    table.put(0x18,area.data);table.put(0x20,1);table.put(0x24,1);
    area.put(0,16);area.put(8,row.data);area.put(0x10,1);area.put(0x14,1);
    row.text(0,L"1");row.put(0x18,16);row.text(0x20,L"1");
    row.put(0x50,5);row.text(0x58,L"道具");row.text(0x68,L"ちいさなメダル");
    contact.init(L"FieldContactGetObject",f.access.data);
    f.column(contact,L"_shadow_effect_niagara_component",0x358,8);
    closet.init(L"FieldClosetObject",f.examine.data);
    f.jar.put(0x10,contact.data);f.jar.text(0x260,L"拠点_ちいさなメダル交換所!1");
    slots[1]={f.jar.data,1};
    static Ptr compiled=nullptr;
    compiled=table.data;
    Scan local;
    local.runtimeTable=[](bool dynamic)->Ptr{return dynamic?nullptr:compiled;};
    OverlayCamera cam{};cam.valid=true;
    auto discover=[&](Blob& cls){
        f.jar.put(0x10,cls.data);
        local.begin();local.observe(f.jar.data,cls.data,1,1);local.finish();local.camera=f.camera.data;
    };
    auto visible=[&](){return local.capture(cam,1920,1080).items;};
    discover(contact);
    auto items=visible();
    assert(local.info.fixed==1 && items.size()==1 && items[0].kind==Kind::pickup && items[0].reward==Reward::medal);
    f.jar.put(0x360,1);assert(visible().empty());
    f.jar.put(0x360,0);assert(visible().size()==1);
    f.jar.put(0x270,0);assert(visible().empty());f.jar.put(0x270,1);
    f.jar.text(0x260,L"洞くつ!1");assert(visible().empty());
    f.jar.text(0x260,L"拠点_ちいさなメダル交換所!1");
    discover(closet);items=visible();
    assert(items.size()==1 && items[0].kind==Kind::searchable && items[0].reward==Reward::medal);
    f.jar.put(0x2a0,10);assert(visible().empty());f.jar.put(0x2a0,0);
    compiled=nullptr;assert(visible().empty() && !local.info.fixed);
    row.put(0x50,1);row.put(0x78,1);
    compiled=table.data;discover(f.pot);items=visible();
    assert(items.size()==1 && items[0].kind==Kind::pot && items[0].reward==Reward::medal);
    compiled=nullptr;
    // Positive-weight random slots keep their compact ordinals even if the
    // first is an untyped mimic. An unavailable roll never confirms gold.
    row.put(0x50,2);row.text(0x58,L"");row.text(0x68,L"擬態");row.text(0x78,L"ちいさなメダル");
    row.put(0xd0,1);row.text(0xd8,L"茶宝箱");row.text(0xe8,L"道具");row.text(0xf8,L"小さなメダル");
    RuntimeSheet random;random.bind(table.data);
    auto& plans=random.step(table.data,true);
    assert(plans.size()==1);
    auto& p=plans.begin()->second;
    assert(p.kind==Kind::crate && p.slots==2 && decide(p,{})==Reward::unknown);
    assert(decide(p,{false,0})==Reward::other && decide(p,{false,1})==Reward::medal);
    assert(decide(p,{true,1})==Reward::unknown);
    area.put(0x3c,1);random.bind(table.data);assert(random.step(table.data,true).empty());
    std::cout<<"Runtime placement fallback: pickup, investigate, pot, map, unload, random roll OK\n";
}
inline void testLoot(){
    testRuntimeLoot();
    for(auto kind:{Kind::root,Kind::flower}){
        PlantMarkers plants;
        Sample unwatered{11,kind,0,true,1000,200,10,{}};
        auto visible=[&](){std::vector<Sample> items;plants.append(items);return items.size();};
        plants.beginFrame(true);
        plants.observe(unwatered,true,false);
        plants.observe(unwatered,true,false);
        assert(visible()==1);
        plants.beginFrame(false);
        plants.observe(unwatered,true,true);
        assert(!visible());
        plants.beginFrame(false);
        plants.observe(unwatered,true,false);
        assert(visible()==1);
        Sample watered=unwatered;watered.id=12;
        plants.observe(watered,false,true);
        assert(!visible());
        plants.beginFrame(false);
        plants.observe(unwatered,true,false);
        assert(!visible());
        auto nearby=unwatered;nearby.x+=500;
        plants.observe(nearby,true,false);
        assert(visible()==1);
        plants.beginFrame(true);
        plants.observe(unwatered,true,false);
        assert(visible()==1);
    }
    std::cout<<"Roots and flowers: transition, completed twin, stale copy and world reset OK\n";
    for(auto kind:{Kind::root,Kind::flower}){
        Field f;
        Blob plantType,type,component,before,after,plant;
        plantType.init(L"FieldPlantBase",f.actor.data);
        f.column(plantType,L"_mesh_01",0x250,8);
        f.column(plantType,L"_mesh_02",0x258,8);
        type.init(kind==Kind::root?L"FieldCampRoot":L"FieldFlower",plantType.data);
        component.init(L"SceneComponent");f.column(component,L"bVisible",0x120,1);
        before.put(0x10,component.data);after.put(0x10,component.data);
        before.put(0x120,1);after.put(0x120,0);
        plant.put(0x10,type.data);plant.put(0x20,f.level.data);plant.put(0x1b8,f.pos);
        plant.put(0x250,before.data);plant.put(0x258,after.data);
        slots[3]={plant.data,1};
        Scan local;
        local.begin();local.observe(plant.data,type.data,3,1);local.finish();local.camera=f.camera.data;
        OverlayCamera camera{};camera.valid=true;
        auto objects=[&](){return local.capture(camera,1920,1080).items;};
        auto initial=objects();
        assert(initial.size()==1 && initial.front().kind==kind && initial.front().meters==10);
        after.put(0x120,1);assert(objects().empty());
        before.put(0x120,0);assert(objects().empty());
        after.put(0x120,0);before.put(0x120,1);assert(objects().empty());
        local.currentWorld=nullptr;assert(objects().size()==1);
        ++slots[3].serial;assert(objects().empty());
    }
    assert(!supported());
    assert(checkedRoll(true,false,true,0,1).roll==0);
    assert(checkedRoll(true,false,false,0,1).roll<0);
    assert(checkedRoll(true,false,true,0,0).roll<0);
    assert(checkedRoll(true,false,true,10,1).roll<0);
    assert(!checkedRoll(false,true,true,0,1).taken);
    Plans fixed,random;
    random[L"x"]={Kind::crate,true,2,{Reward::other,Reward::medal}};
    OverlayCamera cam{};cam.valid=true;
    std::vector<Sample> rows={{1,Kind::chest,0,true,1000,0,0,L"x"}};
    auto sample=[&](Check c){return project(1,cam,1920,1080,rows,fixed,random,[&](auto&,bool dynamic){assert(dynamic);return c;}).items;};
    assert(sample({})[0].reward==Reward::unknown);
    assert(sample({false,0}).empty());
    assert(sample({false,1})[0].reward==Reward::medal && sample({false,1})[0].kind==Kind::crate);
    assert(sample({true,-1}).empty());
    rows.push_back({2,Kind::chest,1,false,1000,0,0,L"x"});
    assert(sample({false,1}).empty());
    rows[1].state=0;rows[1].eligible=true;assert(sample({false,1}).empty());
    rows.pop_back();rows.front().x=-500;assert(sample({}).empty());
    rows.front().x=1000;rows.front().z=1400;assert(sample({}).empty());
    rows.clear();
    for(int i=1;i<=140;++i)rows.push_back({uint32_t(i),Kind::pot,0,true,1000,0,0,std::to_wstring(i)});
    assert(sample({}).size()==128);
    Field data;
    Layout layout;
    assert(layout.calibrate(data.actor.data));
    data.actor.put(0x50,nullptr);
    Layout failed;
    assert(!failed.calibrate(data.actor.data));
    Blob randomType,entry;
    randomType.init(L"RandomRow");
    data.column(randomType,L"field_map_id",0);data.column(randomType,L"id",16);
    entry.text(0,L"町");entry.text(16,L"町!箱");
    int i=0;
    for(auto suffix:{L"one",L"two",L"three",L"four",L"five",L"six",L"seven",L"eight",L"nine",L"ten"}){
        int at=32+64*i;
        auto add=[&](std::wstring prefix,int offset,int size=16){
            data.column(randomType,(prefix+suffix).c_str(),at+offset,size);
        };
        add(L"probability_",0,4);add(L"spawn_kind_",8);add(L"symbol_",24);add(L"item_",40);
        entry.put(at,i==0 || i==3?1:0);
        entry.text(at+8,i==0?L"擬態":L"道具");entry.text(at+24,L"茶宝箱");entry.text(at+40,L"小さなメダル");
        ++i;
    }
    data.table.put(0x28,randomType.data);data.map.put(8,entry.data);
    Sheet sheet;
    sheet.bind(data.table.data,data.dt.data,layout,true);
    assert(sheet.ready().empty());
    sheet.step(data.table.data);
    auto plan=sheet.ready().at(L"町!箱");
    assert(plan.slots==2 && plan.kind==Kind::crate && decide(plan,{false,0})==Reward::other);
    assert(decide(plan,{false,1})==Reward::medal && decide(plan,{false,3})==Reward::unknown);
    sheet.step(nullptr);assert(sheet.ready().empty());
    // Fixed chest with num==0 still counts as a confirmed medal; fixed pot with num==0 stays unknown.
    {
        Field fixedCase;
        fixedCase.row.text(32,L"黒宝箱");fixedCase.row.text(48,L"");fixedCase.row.text(64,L"ちいさなメダル");fixedCase.row.put(80,0);
        Sheet fixedSheet;
        fixedSheet.bind(fixedCase.table.data,fixedCase.dt.data,layout,false);
        fixedSheet.step(fixedCase.table.data);
        auto chestPlan=fixedSheet.ready().at(L"镇!罐1");
        assert(chestPlan.kind==Kind::chest && decide(chestPlan,{})==Reward::medal);
        fixedCase.row.text(32,L"壺");
        Sheet potSheet;
        potSheet.bind(fixedCase.table.data,fixedCase.dt.data,layout,false);
        potSheet.step(fixedCase.table.data);
        auto potPlan=potSheet.ready().at(L"镇!罐1");
        assert(potPlan.kind==Kind::pot && decide(potPlan,{})==Reward::unknown);
    }
    std::cout<<"Random placement table, zero weights, mimic slot, layout rejection and unload OK\n";
    std::cout<<"Container roll, duplicates, camera and limits OK\n";
}
}
