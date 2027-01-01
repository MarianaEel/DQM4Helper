#define NOMINMAX
#define DQM4_ISOLATED_TEST
#ifdef DQM4_HOST_TYPES
#include "overlay.h"
#endif
#include "../src/retail_bridge.hpp"
#include "../include/dqm4/treasure.hpp"
#include "../include/dqm4/ranch_wire.hpp"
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
        {
            using namespace ranch;
            ranch::Reader rReader;ranch::Source rSrc;
            auto s=*view.data;
            auto tx=std::make_unique<ranch::Frame>();
            auto rx=std::make_unique<ranch::Frame>();
            tx->save.valid=1;
            tx->save.playSeconds=15800;
            strcpy_s(tx->save.slotName,"default_slot");
            strcpy_s(tx->save.protagonist,"\xE7\x9A\xAE\xE8\x90\xA8\xE7\xBD\x97");
            tx->save.saveHash=fnv1a64("default_slot|p");
            tx->skillCount=27;
            strcpy_s(tx->skillNames[6],"\xE5\x9C\xB0\xE4\xB9\x8B\xE5\xBF\x83");
            strcpy_s(tx->skillNames[26],"\xE5\x8F\xB2\xE8\x8E\xB1\xE5\xA7\x86\xE6\xBA\x90\xE5\x8A\x9B");
            tx->count=2;
            tx->units[0]={3,226,1,1,8,0,8,{6,-1,-1},{10,-1,-1},"sand"};
            tx->units[1]={6,226,3,1,5,0,12,{6,-1,-1},{0,-1,-1},"sand2"};
            assert(rSrc.send(s,*tx) && rReader.read(s,*rx) && rx->count==2 && rx->save.valid==1);
            s.inField=false;
            assert(rSrc.send(s,*tx) && rReader.read(s,*rx) && rx->count==2 && rx->save.valid==1);
            s.inField=true;
            assert(rx->units[0].skillSp[0]==10 && rx->units[1].skillSp[0]==0);
            assert(!rx->positions); // legacy frames have no ordering information
            uint64_t mains[4]{6,0,3,3},bench[4]{0,7,0,0};
            tx->count=4;tx->units[2]={7,226,2,1};tx->units[3]={8,226,3,1};
            PartyPositions capture;
            for(unsigned i=0;i<tx->count;++i)capture.assign(*tx,tx->units[i],mains,bench);
            assert(rSrc.send(s,*tx) && rReader.read(s,*rx));
            PartyPositions decoded;
            assert(decoded.read(*rx,rx->units[0].party)==12 && decoded.read(*rx,rx->units[1].party)==1);
            assert(decoded.read(*rx,rx->units[2].party)==2 && decoded.read(*rx,rx->units[3].party)==0);
            tx->positions|=1;assert(!rSrc.send(s,*tx)); // two UIDs cannot share slot 1
            tx->positions=0;tx->count=2;tx->units[1].party=3;
            assert(rSrc.send(s,*tx) && rReader.read(s,*rx));
            assert(!ranch::valid(*rx,s,rx->time+5000));
            s.origin=Origin::replay;assert(!rReader.read(s,*rx));s.origin=Origin::steam;
            ++s.session;assert(!rReader.read(s,*rx));--s.session;
            tx->units[1].uid=3;assert(!rSrc.send(s,*tx));
            tx->units[1].uid=6;tx->save.saveHash=0;assert(!rSrc.send(s,*tx));
            tx->save.valid=0;
            assert(!rSrc.send(s,*tx) && !rReader.read(s,*rx));
            tx->save.valid=1;tx->save.saveHash=123;
            assert(rSrc.send(s,*tx) && rReader.read(s,*rx));
            tx->save.slotName[0]=0;
            assert(!rSrc.send(s,*tx) && !rReader.read(s,*rx));
            std::cout<<"Ranch transport, save identity, expiry and validation OK\n";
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
