#include "../src/publisher.hpp"
#include "../include/dqm4/treasure.hpp"
#include "../src/replay_source.hpp"
#include "../include/dqm4/json.hpp"
#include <iostream>
#include <string_view>
using namespace dqm4::v1;
int main(int argc,char** argv){
    SetConsoleOutputCP(CP_UTF8);
    std::string_view mode=argc==2?argv[1]:"--once";
    if(mode=="--demo" || mode=="--test-demo" || mode=="--motion"){
        dqm4::internal::Publisher out;
        if(!out.active()){std::cerr<<"已有数据源或无法创建通道。\n";return 2;}
        demo::Replay source;
        std::cout<<"模拟数据，未连接游戏。Ctrl+C 退出。\n"<<std::flush;
        const bool test=mode=="--test-demo";
        if(mode=="--motion"){
            auto start=Clock::now();
            unsigned sent=0;
            for(unsigned i=0;i<480;++i){
                auto due=start+std::chrono::microseconds(i*1000000LL/120);
                while(Clock::now()<due)Sleep(0);
                source.step(i/120,1920,1080);
                auto r=source.read();
                auto s=std::make_shared<Snapshot>(*r.data);
                for(auto& a:s->visible)a.x+=.09f*float(std::sin(i*.035));
                r.data=s;
                if(out.send(r))++sent;
            }
            std::cout<<"sent="<<sent<<"\n";
            return 0;
        }
        treasure::Source objects;
        for(unsigned i=0;!test || i<80;++i){
            unsigned stage=(i/(test?16:60))%5;
            source.step(stage,1024,360);
            // Stop the heartbeat on the last scene, so clients have to expire it.
            if(stage!=4){
                using namespace treasure;
                Object entries[]={{1,test?Kind::pickup:Kind::pot,Reward::medal,stage==2?State::collected:State::available,.72f,.8f,12},
                                  {2,Kind::chest,Reward::unknown,State::available,.34f,.7f}};
                auto scene=source.read();
                if(stage==0 || stage==2)objects.send(*scene.data,1,entries);
                if(stage==3)objects.send(*scene.data,2,{});
                // Only the standalone demo can wait for the reader to release the channel.
                for(int retry=0;!out.send(source.read());++retry){
                    if(retry>=5)return 3;
                    Sleep(1);
                }
            }
            Sleep(50);
        }
        return 0;
    }
    if(mode!="--watch" && mode!="--once"){
        std::cerr<<"DQM4-Feed --once | --watch | --demo\n";return 1;
    }
    LocalReader reader;
    do{
        std::cout<<encode(reader.read())<<std::endl;
        if(mode=="--once")break;
        Sleep(100);
    }while(std::cout);
    return 0;
}
