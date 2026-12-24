#pragma once
#include "local.hpp"
namespace dqm4::v1 {
struct CatalogNames {
    char label[619][128]{};
    static constexpr auto key=
#ifdef DQM4_ISOLATED_TEST
        L"Local\\DQM4.Companion.tests.catalog";
#else
        L"Local\\DQM4.Companion.v1.catalog";
#endif
    bool read(){
        wire::Handle gate(OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,wire::gate));
        if(!gate.h)return false;
        wire::Guard lock(gate.h,1);
        if(lock.result!=WAIT_OBJECT_0)return false;
        wire::Handle file(OpenFileMappingW(FILE_MAP_READ,FALSE,key));
        if(!file.h)return false;
        auto src=MapViewOfFile(file.h,FILE_MAP_READ,0,0,sizeof(*this));
        if(!src)return false;
        std::memcpy(this,src,sizeof(*this));UnmapViewOfFile(src);
        for(auto& row:label)row[127]=0;
        return true;
    }
};
}
