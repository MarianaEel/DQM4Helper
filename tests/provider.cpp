#define NOMINMAX
#define DQM4_HOST_TYPES
#define DQM4_ISOLATED_TEST
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <cassert>
#include "overlay.h"
#include "pins.hpp"
struct Library {bool libraryOK; int ownedCount;};
static std::map<int,Library> g_LibraryCache;
static std::vector<int> g_CachedFieldMonsters;
static uint64_t g_LastMonsterActorScanTick=0;
static int owned=2;
static bool SafeQueryMonsterLibrary(int id,bool* seen,bool* got,int* count){
    if(id!=42)return false;
    *seen=*got=true;*count=owned;return true;
}
static void** g_DtMonsterKindName=nullptr;
static void** g_PosMonsterKindName=nullptr;
static bool SafeReadLocalizedString(void**,void**,int id,int,int,std::wstring& name){
    if(id!=3)return false;
    name=L"史莱姆";return true;
}
#include "scene.hpp"
#include "curve.hpp"
#include "field.inc"
#include "ring.hpp"
int wmain(int argc,wchar_t** argv){
    using namespace dqm4::internal;
    testCurveTravel();
    fixture::testLoot();
    if(argc==2) {
        if(!companion::matchesBuild(argv[1]))return 2;
        std::cout<<"Steam executable version and manifest OK\n";
    }
    testRing(argc==2?argv[1]:nullptr);
    assert(!companion::matchesBuild(L"other.exe")); assert(!companion::start());
    RetailBridge bridge; LocalReader client;
    companion::host=&bridge;
    assert(bridge.start(26482399,++companion::generation));
    SetOverlayFieldAllowed(false);
    assert(!client.read().data->inField);
    SetOverlayFieldAllowed(true);
    fixture::Field fieldData;
    fieldData.discover();
    OverlayCamera cam{};cam.valid=true;
    OverlayMonsterInfo monster;monster.kindId=42;monster.worldX=1000;monster.ownedCount=2;
    monster.seen=monster.recruited=true;monster.name=L"中文测试";
    g_LibraryCache[42]={true,2};
    PublishOverlayFrame(cam,{monster});
    CatalogNames table;assert(table.read() && std::string(table.label[3])=="史莱姆");
    auto snapshot=client.read();
    treasure::Reader containers;
    treasure::Frame packet{};
    treasure::Diagnostics info{};
    assert(snapshot.data && containers.read(*snapshot.data,packet,&info));
    assert(info.layout && info.actors==1 && info.usable==1 && info.fixed==1 && !info.random);
    assert(packet.count==1 && packet.items[0].reward==treasure::Reward::medal && packet.items[0].meters==10);
    for(int value:{1,10,0}){
        fieldData.jar.put(0x2a0,value);
        PublishOverlayFrame(cam,{monster});
        assert(containers.read(*client.read().data,packet) && packet.count==(value==0?1u:0u));
    }
    ++slots[1].serial;
    PublishOverlayFrame(cam,{monster});
    assert(containers.read(*client.read().data,packet) && !packet.count);
    fieldData.discover();
    fixture::Blob secondWorld;
    secondWorld.put(0x10,fieldData.worldClass.data);
    fieldData.camera.put(0x20,secondWorld.data);
    auto previous=packet.floor;
    PublishOverlayFrame(cam,{monster});
    assert(containers.read(*client.read().data,packet) && !packet.count && packet.floor!=previous);
    fieldData.camera.put(0x20,fieldData.level.data);
    fieldData.table.put(0x30,nullptr);
    PublishOverlayFrame(cam,{monster});
    assert(containers.read(*client.read().data,packet) && packet.count==1 && packet.items[0].reward==treasure::Reward::unknown);
    std::cout<<"Field fixture to IPC: confirmed pot, opening, collected, refill, unload, missing table OK\n";
    assert(snapshot.data && snapshot.data->visible.size()==1 && snapshot.data->lookup(42).owned==2);
    assert(field::center(*snapshot.data,1.77f)->species==42);
    field::Pins pins; pins.edit(42,3);
    assert(field::Field(snapshot).cards(pins.needs())[0].shortage==1);
    auto temp=std::filesystem::temp_directory_path()/(L"DQM4-test-"+std::to_wstring(GetCurrentProcessId())+L".txt");
    pins.labels[42]="中文测试";assert(pins.save(temp));pins.edit(42,-1);assert(pins.save(temp));
    field::Pins loaded;loaded.load(temp);assert(loaded.counts.at(42)==2);
    assert(loaded.labels.at(42)=="中文测试");
    std::filesystem::remove(temp);
    owned=1;Sleep(60);PublishOverlayFrame(cam,{});
    auto remote=client.read().data;
    assert(remote && remote->visible.empty() && remote->lookup(42).owned==1);
    SetOverlayFieldAllowed(false);
    assert(!client.read().data->inField && client.read().data->inventory.empty());
    SetOverlayFieldAllowed(true);
    g_LibraryCache[42]={false,-1};
    PublishOverlayFrame(cam,{monster});
    assert(!client.read().data->lookup(42).owned);
    bridge.stop();
    assert(!client.read().data);
    std::cout<<"Field callbacks, reader, pins, refresh, invalidation OK\n";
}
