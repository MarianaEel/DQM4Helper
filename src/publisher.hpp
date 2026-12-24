#pragma once
#include "../include/dqm4/local.hpp"
namespace dqm4::internal {
using namespace dqm4::v1;
class Publisher {
    wire::Handle gate{CreateMutexW(nullptr,FALSE,wire::gate)};
    wire::Handle file{nullptr};
    wire::Handle updated{CreateEventW(nullptr,FALSE,FALSE,wire::notification)};
    void* dst=nullptr;
public:
    Publisher() {
        if(!gate.h)return;
        wire::Guard lock(gate.h);
        if(lock.result!=WAIT_OBJECT_0 && lock.result!=WAIT_ABANDONED)return;
        file.h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(wire::Packet),wire::name);
        if(!file.h)return;
        if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(file.h);file.h=nullptr;return;}
        dst=MapViewOfFile(file.h,FILE_MAP_WRITE,0,0,sizeof(wire::Packet));
    }
    ~Publisher(){if(dst)UnmapViewOfFile(dst);}
    bool active() const {return dst!=nullptr;}
    bool send(const Reading& r) {
        if(!dst)return false;
        wire::Packet p{};
        if(r.status==Status::ready && r.data) {
            const auto& s=*r.data;
            if(s.inventory.size()>1024 || s.visible.size()>256)return false;
            p.tag=wire::magic; p.size=sizeof(p); p.origin=uint32_t(s.origin);
            p.session=s.session; p.sequence=s.sequence; p.field=s.inField;
            p.timestamp=GetTickCount64()-uint64_t(r.age.count());
            for(auto& [id,row]:s.inventory)
                p.inventory[p.items++]={id,uint32_t(row.record),row.owned.value_or(-1)};
            for(auto& a:s.visible) {
                auto& v=p.visible[p.markers++];
                v.id=a.species;v.x=a.x;v.y=a.y;v.level=a.level.value_or(-1);
                if(a.label.size()>=sizeof(v.label) || a.label.find('\0')!=std::string::npos)return false;
                std::memcpy(v.label,a.label.data(),a.label.size());
            }
        }
        {
            // Don't stall the game thread for an external reader.
            wire::Guard lock(gate.h,0);
            if(lock.result!=WAIT_OBJECT_0 && lock.result!=WAIT_ABANDONED)return false;
            std::memcpy(dst,&p,sizeof(p));
        }
        if(updated.h)SetEvent(updated.h);
        return true;
    }
};
}
