#pragma once
#include "../provider/ring_cooldown.hpp"

// Exercise the real provider on isolated pages. With a retail path, read the
// relevant bytes from disk instead of building a fixture. Never run game code.
static void testRing(const wchar_t* exe){
    using namespace companion::ring;
    auto mem=static_cast<unsigned char*>(VirtualAlloc(nullptr,vanilla+4096,MEM_RESERVE,PAGE_NOACCESS));
    assert(mem);
    std::ifstream file;
    if(exe)file.open(exe,std::ios::binary);
    auto fill=[&](uint32_t rva,const void* fixture,size_t length){
        assert(VirtualAlloc(mem+rva,length,MEM_COMMIT,PAGE_READWRITE));
        if(exe){
            file.seekg(rva-0xc00);
            assert(file.read(reinterpret_cast<char*>(mem+rva),std::streamsize(length)));
        }else std::memcpy(mem+rva,fixture,length);
    };
    double vanillaSeconds=1800;
    fill(vanilla,&vanillaSeconds,8);
    const char duration[]="\xe8\x8d\x84\xda\xff\xc7\x00\x00\x00\x34\x43";
    fill(0x5adc10e,duration,11);
    for(auto site:sites){
        fill(site.rva,&site.opcode,4);
        auto offset=site.displacement(vanilla);
        fill(site.rva+4,&offset,4);
    }
    assert(matches(mem));
    Connection ui,provider;
    ui.send(30);
    assert(provider.open(false));
    Override setting;
    setting.update(provider.view,mem);
    assert(ui.status()==1 && !setting.seconds && matches(mem));
    ui.send(0);
    mem[sites[2].rva]^=1;
    Override invalid;
    invalid.update(provider.view,mem);
    assert(!invalid.seconds && ui.status()==-1);
    mem[sites[2].rva]^=1;
    assert(matches(mem));
    for(auto site:sites){
        DWORD old;
        assert(VirtualProtect(mem+site.rva,8,PAGE_READONLY,&old));
    }
    for(int mins:{0,1,7,29,30,0}){
        ui.send(mins);
        setting.update(provider.view,mem);
        assert(ui.status()==1 && setting.seconds && *setting.seconds==mins*60.);
        for(auto site:sites){
            int32_t displacement;
            std::memcpy(&displacement,mem+site.rva+4,4);
            assert(uintptr_t(mem)+site.rva+8+displacement==uintptr_t(setting.seconds));
            assert(!std::memcmp(mem+site.rva,&site.opcode,4));
            MEMORY_BASIC_INFORMATION page{};
            assert(VirtualQuery(mem+site.rva,&page,sizeof(page)) && page.Protect==PAGE_READONLY);
        }
        assert(!std::memcmp(mem+vanilla,&vanillaSeconds,8) && !std::memcmp(mem+0x5adc10e,duration,11));
    }
    setting.update(nullptr,mem);
    assert(*setting.seconds==1800.);
    for(LONG value:{0L,-1L,32L}){
        ui.view->request=value;
        setting.update(provider.view,mem);
        assert(*setting.seconds==1800.);
    }
    VirtualFree(mem,0,MEM_RELEASE);
    VirtualFree(setting.seconds,0,MEM_RELEASE);
    std::cout<<"Ring cooldown: "<<(exe?"retail":"fixture")<<" sites, duration, defaults, IPC, disconnect OK\n";
}
