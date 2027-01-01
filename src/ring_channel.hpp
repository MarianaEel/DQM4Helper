#pragma once
#include <windows.h>

namespace companion::ring {
inline constexpr int original=30;
#ifdef DQM4_ISOLATED_TEST
inline constexpr auto channel=L"Local\\DQM4.Companion.tests.ring.1";
#else
inline constexpr auto channel=L"Local\\DQM4.Companion.ring.1";
#endif
// Zero-initialized memory must never request zero cooldown.
struct Message {
    LONG request,applied; // minutes + 1, 0 = pending, -1 = unavailable
    int minutes(){
        LONG value=InterlockedCompareExchange(&request,0,0);
        return value>=1 && value<=original+1 ? value-1 : original;
    }
};

struct Connection {
    HANDLE file=nullptr;
    Message* view=nullptr;
    Connection()=default;
    Connection(const Connection&)=delete;
    ~Connection(){if(view)UnmapViewOfFile(view);if(file)CloseHandle(file);}
    bool open(bool create){
        if(!file)file=create?CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Message),channel)
                            :OpenFileMappingW(FILE_MAP_WRITE,FALSE,channel);
        if(file && !view)view=static_cast<Message*>(MapViewOfFile(file,FILE_MAP_WRITE,0,0,sizeof(Message)));
        return view!=nullptr;
    }
    void send(int minutes){
        if(open(true))InterlockedExchange(&view->request,minutes+1);
    }
    int status() const {
        if(!view)return -1;
        auto value=InterlockedCompareExchange(&view->applied,0,0);
        return value<0?-1:value==view->request?1:0;
    }
};
}
