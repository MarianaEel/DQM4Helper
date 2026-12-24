#define NOMINMAX
#define DQM4_ISOLATED_TEST
#ifdef DQM4_HOST_TYPES
#include "overlay.h"
#endif
#include "../src/retail_bridge.hpp"
#include "../include/dqm4/treasure.hpp"
#include <cassert>
#include <iostream>
using namespace dqm4::internal;
int main(){
    LocalReader reader;
    {
        RetailBridge bridge;
        assert(!bridge.start(0,1));
        assert(bridge.start(26482399,1));
        Publisher duplicate;
        assert(!duplicate.active());
        flat::OverlayCamera cam{};cam.valid=true;
        flat::OverlayMonsterInfo m{};m.kindId=2;m.worldX=1000;m.name=L"甲";
        Input meta{1,1,Origin::replay,true,1920,1080,{{2,{true,false}}},{{15,{Record::recruited,2}}}};
        assert(!bridge.frame(meta,cam,{&m,1}));
        meta.origin=Origin::steam;
        assert(bridge.frame(meta,cam,{&m,1}));
        auto view=reader.read();
        assert(view.data && view.data->origin==Origin::steam && view.data->visible.at(0).label=="甲");
        assert(!view.data->lookup(2).owned && view.data->lookup(15).owned==2);
        {
            using namespace treasure;
            treasure::Reader objects;treasure::Source src;
            Object pot[]={{42,Kind::pot,Reward::medal,State::available,.3f,.6f,12}};
            auto s=*view.data;Frame frame{};
            assert(src.send(s,1,pot) && objects.read(s,frame) && frame.count==1);
            assert(!valid(frame,s,frame.time+300));
            s.origin=Origin::replay;assert(!objects.read(s,frame));s.origin=Origin::steam;
            ++s.sequence;assert(!objects.read(s,frame));
            pot[0].state=State::collected;
            assert(src.send(s,1,pot) && objects.read(s,frame) && frame.items[0].state==State::collected);
            ++s.sequence;assert(src.send(s,2,{}) && objects.read(s,frame) && !frame.count && frame.floor==2);
            pot[0].x=2;assert(!src.send(s,2,pot));
            s.inField=false;assert(!objects.read(s,frame));
            std::cout<<"Container transport, expiry, origin, pickup and floor switch OK\n";
        }
        assert(!bridge.frame(meta,cam,{&m,1}));
        meta.sequence=2;meta.inField=false;
        assert(bridge.frame(meta,cam,{&m,1}) && reader.read().data->visible.empty());
        bridge.stop();
        assert(!reader.read().data);
    }
    assert(!reader.read().data);
    wire::Packet p{};p.tag=wire::magic;p.size=sizeof(p);p.sequence=p.session=p.timestamp=1;
    assert(wire::decode(p,2001).status==Status::stale);
    p.markers=257;assert(!wire::decode(p,1).data);
    p.field=1;p.markers=1;
    std::memset(p.visible[0].label,'x',128);assert(!wire::decode(p,1).data);
    std::cout<<"Local transport and build gates OK\n";
}
