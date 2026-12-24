#pragma once
#include "loot.hpp"

// Read-only game-thread getters described by Tashi's Minimap Explorer.
// See data/SOURCES.md and data/LICENSE.txt (PolyForm Noncommercial).
namespace companion::scene {
using Bytes=const unsigned char*;
inline Bytes supported(){
    auto image=reinterpret_cast<Bytes>(GetModuleHandleW(nullptr));
    if(!image || GetModuleHandleW(L"DragonQuestMonsters4-Win64-Shipping.exe")!=HMODULE(image))return nullptr;
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    auto pe=reinterpret_cast<const IMAGE_NT_HEADERS64*>(image+dos->e_lfanew);
    if(pe->Signature!=IMAGE_NT_SIGNATURE || pe->FileHeader.TimeDateStamp!=0x6aec8094 ||
       pe->OptionalHeader.SizeOfImage!=0x25b6b000)return nullptr;
    if(std::memcmp(image+0x5bac920,"\x48\x8b\x05\x21\xdd\x44\x05\xc3",8) ||
       std::memcmp(image+0x5886f40,"\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x18\x48\x89\x74\x24\x20",15) ||
       std::memcmp(image+0x58990e0,"\x40\x53\x56\x57\x41\x56\x48\x83\xec\x68\x48\x8b\x05\x0f\x7f\x3f\x05",17))return nullptr;
    return image;
}
struct Key {const wchar_t* text;int length,capacity;};
inline loot::Check query(Bytes image,const Key& arg,bool random,bool& fault){
    using IsTaken=bool(*)(Bytes,const Key*);
    using GetChoice=bool(*)(Bytes,const Key*,bool*,int*,bool*,int*);
    __try {
        auto manager=*reinterpret_cast<Bytes const*>(image+0xaffa648);
        if(!manager)return {};
        auto current=*reinterpret_cast<Bytes const*>(manager+0x5c8);
        if(!current)return {};
        if(!random)return {reinterpret_cast<IsTaken>(image+0x5886f40)(current+0x430,&arg),-1};
        bool taken=false,hasItem=false;
        int index=-1,amount=0;
        bool found=reinterpret_cast<GetChoice>(image+0x58990e0)(current+0x430,&arg,&taken,&index,&hasItem,&amount);
        return loot::checkedRoll(found,taken,hasItem,index,amount);
    } __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){
        fault=true;return {};
    }
}
inline loot::Check lookup(const std::wstring& key,bool random){
    static const auto image=supported();
    static bool fault=false;
    if(!image || fault || key.empty() || key.size()>189)return {};
    return query(image,{key.c_str(),int(key.size()+1),int(key.size()+1)},random,fault);
}
}
