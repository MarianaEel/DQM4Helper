#pragma once
#include "ranch.hpp"

// Only automatically identified saves are portable. Manual slots and reserve
// settings belong to an installation. The overlay already has a per-user mutex.
namespace hud::shared_ranch {
namespace fs=std::filesystem;
using Path=fs::path;
using Profile=RanchProfile;

inline Path root(){
    wchar_t home[32768]{};
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",home,32768);
    if(!n || n>=32768 || !Path(home).is_absolute())return {};
    return Path(home)/L"DQM4Helper"/L"Ranch";
}
inline bool prepare(const Path& dir){
    if(dir.empty())return false;
    std::error_code ec;
    fs::create_directories(dir,ec);
    return !ec;
}
inline auto stamp(const Path& file){
    std::error_code ec;
    auto time=fs::last_write_time(file,ec);
    return ec?fs::file_time_type::min():time;
}
// A restored old file can have a brand new filesystem timestamp.
inline auto observation(const Path& file){
    std::ifstream in(file);
    std::string tag;
    int y,m,d,h,min,n;
    long long minute=0;
    if((in>>tag>>y>>m>>d>>h>>min>>n) && tag=="DQM4-26482399" && n>0 &&
        y>=2020 && y<=9999 && m>=1 && m<=12 && d>=1 && d<=31 && h>=0 && h<24 && min>=0 && min<60)
        minute=((((y*100LL+m)*100+d)*100+h)*100+min);
    return std::make_pair(minute,stamp(file));
}
inline bool publish(const Path& dir,const Path& local){
    if(!prepare(dir))return false;
    auto dest=dir/local.filename(),tmp=dest;
    tmp+=L".incoming";
    if(!CopyFileW(local.c_str(),tmp.c_str(),FALSE))return false;
    if(MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING))return true;
    DeleteFileW(tmp.c_str());
    return false;
}
inline bool activate(const Path& dir,uint64_t hash,const std::wstring& label){
    return hash && prepare(dir) && Profile::saveActiveAuto(dir,hash,label);
}

// Change the active identity on the game thread, never from a pending write
// for an earlier save. Retry when the shared directory was unavailable.
struct Session {
    Path dir=root();
    uint64_t active=0;
    ULONGLONG retry=0;
    void observe(uint64_t hash,const std::wstring& label,ULONGLONG now){
        if(!hash || hash==active || now<retry)return;
        if(activate(dir,hash,label))active=hash;
        else retry=now+5000;
    }
};

inline bool manual(const Path& dir){
    std::ifstream in(dir/L"profile.ini");
    std::string tag,mode;
    return (in>>tag>>mode) && (tag=="DQM4-profile-v1" || (tag=="DQM4-profile-v2" && mode=="slot"));
}
template<class UI,class Reader>
auto offline(const Path& local,const Path& shared,UI& ui,Reader read){
    if(shared.empty())return read(local,ui);
    const auto sel=Profile::loadActiveSelection(shared);
    auto& book=ui.book;
    auto localFile=book.currentSnapshotPath(local);
    auto remoteTime=stamp(shared/L"profile.ini");
    // An explicit manual selection after the last game session stays local.
    if(!book.autoSaveHash && stamp(local/L"profile.ini")>remoteTime && manual(local))return read(local,ui);
    if(sel.autoHash && sel.autoHash!=book.autoSaveHash){
        // Never infer the current save from a different save's file date.
        ui.reserveLoadError=!book.loadProfile(local,shared);
        localFile=book.currentSnapshotPath(local);
    }
    if(!book.autoSaveHash)return read(local,ui);
    const auto remoteFile=book.currentSnapshotPath(shared);
    const bool preferLocal=observation(localFile)>observation(remoteFile);
    auto result=read(preferLocal?local:shared,ui);
    bool fromLocal=preferLocal;
    if(!result){
        fromLocal=!preferLocal;
        result=read(fromLocal?local:shared,ui);
    }
    if(result){
        const bool ready=!fromLocal || publish(shared,localFile);
        if(ready && !sel.autoHash)activate(shared,book.autoSaveHash,book.autoLabel);
    }
    return result;
}
}
