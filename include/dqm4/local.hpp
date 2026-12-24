#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstring>
#include "v1.hpp"

namespace dqm4::v1 {
namespace wire {
#ifdef DQM4_ISOLATED_TEST
inline constexpr auto notification=L"Local\\DQM4.Companion.tests.updated";
inline constexpr auto name=L"Local\\DQM4.Companion.tests.frames";
inline constexpr auto gate=L"Local\\DQM4.Companion.tests.gate";
#else
inline constexpr auto notification=L"Local\\DQM4.Companion.v1.updated";
inline constexpr auto name=L"Local\\DQM4.Companion.v1.frames";
inline constexpr auto gate=L"Local\\DQM4.Companion.v1.gate";
#endif
inline constexpr unsigned magic=0x314D5144;
struct Item { uint32_t id,record; int32_t owned; };
struct Marker { uint32_t id; float x,y; int32_t level; char label[128]; };
struct Packet {
    uint32_t tag,size,origin,field;
    uint64_t timestamp,session,sequence;
    uint32_t items,markers;
    Item inventory[1024];
    Marker visible[256];
};
static_assert(sizeof(Packet)==49200);
struct Handle {
    HANDLE h;
    explicit Handle(HANDLE value):h(value){}
    Handle(const Handle&)=delete;
    ~Handle(){if(h)CloseHandle(h);}
};
struct Guard {
    HANDLE h;
    DWORD result;
    explicit Guard(HANDLE value,DWORD timeout=5):h(value),result(WaitForSingleObject(h,timeout)){}
    Guard(const Guard&)=delete;
    ~Guard(){if(result==WAIT_OBJECT_0 || result==WAIT_ABANDONED)ReleaseMutex(h);}
};
inline Reading decode(const Packet& p, uint64_t now) {
    const Reading invalid{Status::disconnected,nullptr};
    if(p.tag!=magic || p.size!=sizeof(p) || p.origin>2 || p.field>1 ||
       p.items>1024 || p.markers>256 || (!p.field && p.markers) ||
       !p.session || !p.sequence || now<p.timestamp) return invalid;
    if(now-p.timestamp>=2000) return {Status::stale,nullptr};
    auto s=std::make_shared<Snapshot>();
    s->session=p.session; s->sequence=p.sequence; s->inField=p.field!=0;s->origin=Origin(p.origin);
    for(unsigned i=0;i<p.items;++i){
        const auto& row=p.inventory[i];
        if(row.record>3 || row.owned < -1 || (row.owned>0 && (row.record==1 || row.record==2))) return invalid;
        Stock value{Record(row.record),{}};
        if(row.owned>=0)value.owned=row.owned;
        if(!s->inventory.emplace(row.id,value).second)return invalid;
    }
    for(unsigned i=0;i<p.markers;++i) {
        const auto& a=p.visible[i];
        if(!(a.x>=0 && a.x<=1 && a.y>=0 && a.y<=1) || !std::memchr(a.label,0,sizeof(a.label)) ||
           !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,a.label,-1,nullptr,0))return invalid;
        Actor actor{a.id,a.label,a.x,a.y};
        if(a.level>0)actor.level=a.level;
        s->visible.push_back(std::move(actor));
    }
    return {Status::ready,s,std::chrono::milliseconds(now-p.timestamp)};
}
}

// Open for one copy only. A client cannot keep the last provider's mapping alive.
class LocalReader final : public Reader {
public:
    Reading read() const override {
        wire::Packet p;
        {
            wire::Handle gate(OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,wire::gate));
            if(!gate.h)return {Status::waiting,nullptr};
            wire::Guard guard(gate.h);
            if(guard.result!=WAIT_OBJECT_0)return {Status::waiting,nullptr};
            wire::Handle file(OpenFileMappingW(FILE_MAP_READ,FALSE,wire::name));
            if(!file.h)return {Status::disconnected,nullptr};
            auto src=MapViewOfFile(file.h,FILE_MAP_READ,0,0,sizeof(p));
            if(!src)return {Status::disconnected,nullptr};
            std::memcpy(&p,src,sizeof(p));
            UnmapViewOfFile(src);
        }
        return wire::decode(p,GetTickCount64());
    }
};
}
