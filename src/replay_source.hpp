#pragma once
#include "flat_source.hpp"
namespace demo {
class Replay final : public dqm4::v1::Reader {
    dqm4::internal::Channel channel_;
    bool timeout_=false;
    std::uint64_t seq_=0;
public:
    Replay() {channel_.begin(1);}
    void step(int stage,int width,int height) {
        using namespace dqm4::internal;
        flat::OverlayCamera camera{};
        camera.valid=true; camera.fovDeg=90;
        Input frame{1,++seq_,Origin::replay,stage!=1,float(width),float(height),{},{}};
        std::vector<flat::OverlayMonsterInfo> monsters;
        auto add=[&](int id,const wchar_t* name,double y,double z,Record record,int count){
            flat::OverlayMonsterInfo m;
            m.kindId=id; m.name=name; m.worldX=1024; m.worldY=y; m.worldZ=z;
            m.seen=record!=Record::unseen; m.recruited=record==Record::recruited;
            m.ownedCount=count;
            monsters.push_back(m);
            frame.valid[Species(id)]={true,true};
        };
        add(1,L"史莱姆骑士",-624.64,-21.6,Record::recruited,stage==2?2:1);
        add(2,L"小恶魔",-149.5,-194.4,Record::seen,0);
        add(3,L"龙",213,86.4,Record::unseen,0);
        add(4,L"史莱姆",647.2,-97.2,Record::recruited,3);
        channel_.publish(adapt(frame,camera,monsters));
        timeout_=stage==4;
    }
    dqm4::v1::Reading read() const override {
        return channel_.at(dqm4::v1::Clock::now()+std::chrono::seconds(timeout_?3:0));
    }
};
}
