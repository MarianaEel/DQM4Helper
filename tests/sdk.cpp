#define NOMINMAX
#ifdef DQM4_HOST_TYPES
#include "overlay.h"
#endif
#include "../src/flat_source.hpp"
#include <iostream>
#include <thread>
#include <atomic>
#include <type_traits>
using namespace dqm4::internal;
int main(){
    SetConsoleOutputCP(CP_UTF8);
    int count=0;
    auto check=[&](bool ok,const char* label) {
        if(!ok){std::cerr<<"FAIL "<<label<<"\n";std::exit(1);}
        ++count;
        std::cout<<"[通过] "<<label<<"\n";
    };
    static_assert(std::is_const_v<decltype(Reading::data)::element_type>);
    Channel channel;
    const Reader& client=channel;
    check(client.read().status==Status::waiting && !channel.begin(0),"初始状态");
    channel.begin(1);
    flat::OverlayCamera cam{};
    cam.valid=true;cam.fovDeg=90;
    flat::OverlayMonsterInfo m{};
    m.kindId=42;m.name=L"史莱姆";m.worldX=500;m.level=8;
    std::vector<flat::OverlayMonsterInfo> actors{m,m};
    actors.back().worldY=250;
    Input meta{1,1,Origin::replay,true,1920,1080,{},{{99,{Record::recruited,7}}}};
    auto send=[&]{
        channel.publish(adapt(meta,cam,actors));
        ++meta.sequence;
        return client.read().data;
    };
    auto initial=send();
    check(initial && initial->visible.size()==2 && initial->visible[0].x==.5f &&
        initial->visible[1].x==.75f && initial->visible[1].y==.5f,"同种个体独立投影");
    {
        flat::OverlayMonsterInfo farCenter=m,nearSide=m;
        farCenter.kindId=43;farCenter.worldX=2000;farCenter.worldY=0;
        nearSide.kindId=44;nearSide.worldX=500;nearSide.worldY=300;
        auto ordered=adapt(meta,cam,std::vector<flat::OverlayMonsterInfo>{farCenter,nearSide});
        check(ordered.visible.size()==2 && ordered.visible[0].species==44 && ordered.visible[1].species==43,"按离相机距离由近到远排序");
    }
    check(initial->visible[0].label=="史莱姆" && initial->visible[0].level==8,"简中名称与等级");
    check(!initial->lookup(42).owned && initial->lookup(42).record==Record::unknown,"无有效标志不信任默认零值");
    check(initial->lookup(99).owned==7 && !initial->lookup(100).owned,"远处材料和缺失条目");
    meta.valid[42]={true,false};
    auto partial=send();
    check(!partial->lookup(42).owned && partial->lookup(42).record==Record::unseen,"图鉴有效但数量未知");
    meta.valid[42]={true,true};
    auto zero=send();
    check(zero->lookup(42).owned==0 && !initial->lookup(42).owned,"真零与旧快照隔离");
    for(auto& a:actors){a.ownedCount=3;a.recruited=true;}
    check(send()->lookup(42).owned==3,"同种多只不累加种类总数");
    actors.back().ownedCount=4;
    check(!send()->lookup(42).owned,"同一帧互相矛盾时标为未知");
    actors.back().worldX=-50;
    check(send()->visible.size()==1,"过滤相机后方个体");
    cam.valid=false;
    check(send()->visible.empty(),"相机无效不展示坐标");
    cam.valid=true;cam.yaw=90;
    actors.resize(1); actors[0].worldX=0;actors[0].worldY=500;
    meta.width=2560;
    check(std::abs(send()->visible.at(0).x-.5f)<.0001f,"宽屏旋转相机投影");
    channel.disconnect(1);
    check(!send() && client.read().status==Status::disconnected,"断线后旧帧不能恢复会话");
    channel.begin(2);channel.disconnect(1);
    check(client.read().status==Status::waiting,"迟到断线不能清除新会话");
    std::atomic<bool> stop=false,broken=false;
    std::thread writer([&]{
        for(int i=1;i<=5000;++i)
            channel.publish({2,uint64_t(i),true,{{42,{Record::recruited,i}}},{}});
        stop=true;
    });
    do {
        auto page=client.read().data;
        if(page && page->lookup(42).owned!=int(page->sequence)) broken=true;
    }while(!stop);
    writer.join();
    check(!broken && client.read().data->sequence==5000,"并发发布与读取保持同帧一致");
    std::cout<<count<<" 项中间层测试通过\n";
}
