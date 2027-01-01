#pragma once
#include "local.hpp"
#include <span>
#include <set>
namespace dqm4::v1::treasure {
// Separate optional stream. Frames replace the full visible set, including empty sets.
enum class Kind:uint32_t { pot=1,chest,crate,root,flower,pickup,searchable };
enum class Reward:uint32_t { unknown=0,medal,other };
enum class State:uint32_t { unknown=0,available,collected };
struct Object {
    uint32_t id;
    Kind kind;
    Reward reward;
    State state;
    float x,y;
    int32_t meters=-1;
};
struct Frame {
    uint32_t tag,bytes,origin,count;
    uint64_t session,sequence,floor,time;
    Object items[128];
};
static_assert(sizeof(Frame)==3632);
// Optional suffix. Older readers still map just Frame.
struct Diagnostics {
    uint32_t version=0,actors=0,usable=0,fixed=0,random=0,layout=0;
    bool operator==(const Diagnostics&) const =default;
};
struct Packet {Frame frame; Diagnostics info;};
constexpr uint32_t magic=0x314C444D;
#ifdef DQM4_ISOLATED_TEST
constexpr auto channel=L"Local\\DQM4.tests.containers.1";
constexpr auto gate=L"Local\\DQM4.tests.containers.lock";
#else
constexpr auto channel=L"Local\\DQM4.Companion.containers.1";
constexpr auto gate=L"Local\\DQM4.Companion.containers.lock";
#endif
inline bool valid(const Frame& f,const Snapshot& s,uint64_t now){
    if(!s.inField || !s.session || !s.sequence || !f.floor || f.tag!=magic || f.bytes!=sizeof(f)
       || f.count>128 || f.origin!=uint32_t(s.origin) || f.session!=s.session || f.sequence!=s.sequence
       || now<f.time || now-f.time>=300)return false;
    std::set<uint32_t> ids;
    for(uint32_t i=0;i<f.count;i++){
        auto& a=f.items[i];
        if(!a.id || !ids.insert(a.id).second || uint32_t(a.kind)<1 || a.kind>Kind::searchable ||
            uint32_t(a.reward)>2 || uint32_t(a.state)>2 || !(a.x>=0 && a.x<=1 && a.y>=0 && a.y<=1)
            || a.meters< -1 || a.meters>9999)return false;
    }
    return true;
}
class Source {
    wire::Handle lock{CreateMutexW(nullptr,FALSE,gate)},file{nullptr};
    void* dst=nullptr;
public:
    Source(){
        if(!lock.h)return;
        wire::Guard hold(lock.h);
        if(hold.result!=WAIT_OBJECT_0 && hold.result!=WAIT_ABANDONED)return;
        file.h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Packet),channel);
        if(!file.h || GetLastError()==ERROR_ALREADY_EXISTS)return;
        dst=MapViewOfFile(file.h,FILE_MAP_WRITE,0,0,sizeof(Packet));
    }
    ~Source(){if(dst)UnmapViewOfFile(dst);}
    bool send(const Snapshot& s,uint64_t floor,std::span<const Object> objects,Diagnostics info={}){
        if(!dst || objects.size()>128)return false;
        Frame f{magic,sizeof(Frame),uint32_t(s.origin),uint32_t(objects.size()),s.session,s.sequence,floor,GetTickCount64(),{}};
        for(size_t i=0;i<objects.size();++i)f.items[i]=objects[i];
        if(!valid(f,s,f.time))return false;
        wire::Guard hold(lock.h,0);
        if(hold.result!=WAIT_OBJECT_0 && hold.result!=WAIT_ABANDONED)return false;
        std::memcpy(dst,&f,sizeof(f));
        std::memcpy(static_cast<char*>(dst)+sizeof(f),&info,sizeof(info));return true;
    }
};
class Reader {
    uint64_t retry=0;
public:
    bool read(const Snapshot& s,Frame& f,Diagnostics* info=nullptr){
        if(info)*info={};
        if(!s.inField || GetTickCount64()<retry)return false;
        wire::Handle lock(OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,gate));
        if(!lock.h){retry=GetTickCount64()+1000;return false;}
        {
            wire::Guard hold(lock.h,0);
            if(hold.result!=WAIT_OBJECT_0)return false;
            wire::Handle file(OpenFileMappingW(FILE_MAP_READ,FALSE,channel));
            if(!file.h)return false;
            auto src=info?MapViewOfFile(file.h,FILE_MAP_READ,0,0,sizeof(Packet)):nullptr;
            Diagnostics extra{};
            if(src)std::memcpy(&extra,static_cast<const char*>(src)+sizeof(f),sizeof(extra));
            else src=MapViewOfFile(file.h,FILE_MAP_READ,0,0,sizeof(f));
            if(!src)return false;
            std::memcpy(&f,src,sizeof(f));UnmapViewOfFile(src);
            if(!valid(f,s,GetTickCount64()))return false;
            if(info && extra.version==1 && extra.actors<=4096 && extra.usable<=extra.actors &&
               extra.fixed<=65536 && extra.random<=65536)*info=extra;
            return true;
        }
    }
};
}
