#include "../include/dqm4/json.hpp"
#include <iostream>

// A consumer only needs the public headers and a Reader from its host.
void inspect(const dqm4::v1::Reader& source) {
    std::cout << dqm4::v1::encode(source.read()) << '\n';
}

#ifdef DQM4_SAMPLE
#include "../src/replay_source.hpp"
int main(){
    SetConsoleOutputCP(CP_UTF8);
    demo::Replay demo;
    for(int i=0;i<5;++i){
        demo.step(i,1024,360);
        inspect(demo);
    }
}
#endif
