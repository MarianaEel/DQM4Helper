#pragma once
#include "ring_channel.hpp"
#include "ranch_query.hpp"
#include <cstring>

namespace companion::ring {
// Steam 26482399. The original 1800.0 is also a UI coordinate limit.
// Redirect only the ring eligibility, remaining-time and expiry reads.
// Never touch the active effect (180.f), the play clock or the save object.
struct Site {
    uint32_t rva,opcode;
    int32_t displacement(uintptr_t target) const {return int32_t(target-(rva+8));}
};
inline constexpr Site sites[]={{0x5ac6fc8,0x352f0f66},{0x5acc238,0x3d100ff2},{0x5adf4d3,0x352f0f66}};
inline constexpr uint32_t vanilla=0x98fd5f8;
using Image=const unsigned char*;

inline bool matches(Image image){
    if(!image || std::memcmp(image+0x5adc10e,"\xe8\x8d\x84\xda\xff\xc7\x00\x00\x00\x34\x43",11))return false;
    constexpr double seconds=original*60.;
    if(std::memcmp(image+vanilla,&seconds,sizeof(seconds)))return false;
    for(auto site:sites){
        auto expected=site.displacement(vanilla);
        if(std::memcmp(image+site.rva,&site.opcode,4) ||
           std::memcmp(image+site.rva+4,&expected,4))return false;
    }
    return true;
}

// A private, non-executable page within positive RIP-relative reach.
inline double* allocate(Image image){
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    auto base=reinterpret_cast<uintptr_t>(image);
    const auto step=uintptr_t(info.dwAllocationGranularity);
    auto pos=(base+vanilla+step)&~(step-1);
    while(pos<base+INT32_MAX){
        MEMORY_BASIC_INFORMATION region{};
        if(!VirtualQuery(reinterpret_cast<void*>(pos),&region,sizeof(region)))break;
        if(region.State==MEM_FREE){
            auto p=VirtualAlloc(reinterpret_cast<void*>(pos),sizeof(double),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
            if(p)return static_cast<double*>(p);
        }
        pos=(reinterpret_cast<uintptr_t>(region.BaseAddress)+region.RegionSize+step-1)&~(step-1);
    }
    return nullptr;
}

// Game thread, once on first opt-in. Acquire all three pages before changing
// any operand. Keep the target alive for the process, even after disconnect.
inline double* install(Image image){
    if(!matches(image))return nullptr;
    auto value=allocate(image);
    if(!value)return nullptr;
    *value=original*60.;
    const auto target=reinterpret_cast<uintptr_t>(value)-reinterpret_cast<uintptr_t>(image);
    DWORD previous[std::size(sites)]{};
    auto operand=[&](size_t i){return const_cast<unsigned char*>(image)+sites[i].rva+4;};
    size_t ready=0;
    for(;ready<std::size(sites);++ready){
        if(!VirtualProtect(operand(ready),4,PAGE_EXECUTE_READWRITE,&previous[ready]))break;
    }
    bool ok=ready==std::size(sites) && matches(image);
    if(ok){
        for(size_t j=0;j<ready;++j){
            const auto offset=sites[j].displacement(target);
            std::memcpy(operand(j),&offset,4);
            FlushInstructionCache(GetCurrentProcess(),operand(j),4);
        }
    }
    while(ready){
        --ready;
        DWORD unused;
        VirtualProtect(operand(ready),4,previous[ready],&unused);
    }
    if(ok)return value;
    VirtualFree(value,0,MEM_RELEASE);
    return nullptr;
}

struct Override {
    double* seconds=nullptr;
    bool failed=false;
    void update(Message* message,Image image){
        const int minutes=message?message->minutes():original;
        if(minutes!=original && !seconds && !failed){
            seconds=install(image);
            failed=!seconds;
        }
        if(seconds)*seconds=minutes*60.;
        if(message)InterlockedExchange(&message->applied,failed && minutes!=original?-1:minutes+1);
    }
};

inline void sync(bool inField){
    static Override setting;
    static ULONGLONG next=0;
    auto now=GetTickCount64();
    if(now<next || (!inField && !setting.seconds))return;
    next=now+200;
    // Release the view between polls so closing the helper restores vanilla.
    Connection link;
    link.open(false);
    static const Image image=ranch_query::supported();
    setting.update(link.view,image);
}
}
