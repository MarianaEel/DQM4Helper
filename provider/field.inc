// DQM4 Companion integration with Flat World v4.3.0's existing field callbacks.
// Game thread only. No renderer, settings menu, writes to game properties or save files.
#include "retail_bridge.hpp"
#include "ranch_query.hpp"
#include "../include/dqm4/catalog.hpp"
namespace companion {
using namespace dqm4::internal;
static RetailBridge* host=nullptr;
static uint64_t generation=0, seq=0, lastFrame=0;
static bool fieldActive=false;
static bool matchesBuild(const wchar_t* path){
    auto file=wcsrchr(path,L'\\');
    if(!file || _wcsicmp(file+1,L"DragonQuestMonsters4-Win64-Shipping.exe"))return false;
    DWORD unused=0;
    DWORD size=GetFileVersionInfoSizeW(path,&unused);
    if(!size)return false;
    std::vector<unsigned char> bytes(size);
    VS_FIXEDFILEINFO* info=nullptr;
    UINT length=0;
    if(!GetFileVersionInfoW(path,0,size,bytes.data()) ||
       !VerQueryValueW(bytes.data(),L"\\",reinterpret_cast<void**>(&info),&length)
       || length<sizeof(*info) || info->dwFileVersionMS!=0x10000 || info->dwFileVersionLS!=0x10000)return false;
    std::filesystem::path root(path);
    for(int i=0;i<6;++i)root=root.parent_path();
    std::ifstream manifest(root/L"appmanifest_3681610.acf");
    for(std::string line;std::getline(manifest,line);){
        std::istringstream row(line);std::string k,v;
        if(row>>std::quoted(k)>>std::quoted(v) && k=="buildid")return v=="26482399";
    }
    return false;
}
static bool start(){
    try{
        wchar_t path[1024]{};
        if(!GetModuleFileNameW(nullptr,path,1024) || !matchesBuild(path))return false;
        static RetailBridge bridge;
        generation=GetTickCount64();
        if(!bridge.start(26482399,generation))return false;
        host=&bridge;
        return true;
    }catch(...){return false;}
}
static void viewport(float& w,float& h){
    w=1920;h=1080;
    HWND wnd=GetForegroundWindow();DWORD pid=0;
    RECT r{};
    if(wnd && GetWindowThreadProcessId(wnd,&pid) && pid==GetCurrentProcessId()
       && GetClientRect(wnd,&r) && r.right>=200 && r.bottom>=200){
        w=float(r.right);h=float(r.bottom);
    }
}
static void publish(const OverlayCamera& cam,std::span<const OverlayMonsterInfo> actors){
    if(!host)return;
    Input meta{generation,++seq,Origin::steam,fieldActive,0,0,{},{}};
    viewport(meta.width,meta.height);
    for(const auto& a:actors){
        auto it=g_LibraryCache.find(a.kindId);
        if(it==g_LibraryCache.end())continue;
        const auto& value=it->second;
        meta.valid[Species(a.kindId)]={value.libraryOK,value.libraryOK && value.ownedCount>=0};
    }
    // Fixed build, localized species only. Never accept queries from another process.
    struct Directory {
        wire::Handle gate{OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,wire::gate)};
        wire::Handle file{CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(CatalogNames),CatalogNames::key)};
        CatalogNames* table=file.h?static_cast<CatalogNames*>(MapViewOfFile(file.h,FILE_MAP_WRITE,0,0,sizeof(CatalogNames))):nullptr;
        size_t index=1;
        std::vector<int> known;
        ~Directory(){if(table)UnmapViewOfFile(table);}
        void scan(){
            if(!table || !gate.h || index>=619)return;
            for(int n=0;n<5 && index<619;++n){
                std::wstring label;
                int id=int(index);
                if(SafeReadLocalizedString(g_DtMonsterKindName,g_PosMonsterKindName,id,619,7,label) && !label.empty()){
                    auto name=utf8(label);
                    if(!name.empty() && name.size()<128){
                        wire::Guard lock(gate.h,0);
                        if(lock.result!=WAIT_OBJECT_0 && lock.result!=WAIT_ABANDONED)return;
                        std::memcpy(table->label[id],name.c_str(),name.size()+1);
                        if(std::find(known.begin(),known.end(),id)==known.end())known.push_back(id);
                    }
                }
                ++index;
            }
        }
    };
    static Directory directory;
    auto& observed=directory.known;
    static std::map<Species,Stock> stock;
    static size_t cursor=0;
    static uint64_t inventoryTick=0;
    const auto now=GetTickCount64();
    if(!fieldActive){
        stock.clear();directory.index=1;
        inventoryTick=0;
    }else{
        directory.scan();
        for(const auto& a:actors){
            if(std::find(observed.begin(),observed.end(),a.kindId)==observed.end())observed.push_back(a.kindId);
        }
        if(now-inventoryTick>=20 && !observed.empty()){
            inventoryTick=now;
            for(size_t i=0;i<(std::min)(size_t(12),observed.size());++i){
                auto id=observed[cursor++%observed.size()];
                if(meta.valid.contains(Species(id)))continue;
                bool seen=false,got=false;int32_t count=-1;
                Stock row{};
                if(SafeQueryMonsterLibrary(id,&seen,&got,&count)){
                    row.record=got?Record::recruited:seen?Record::seen:Record::unseen;
                    if(count>=0 && (got || count==0))row.owned=count;
                }
                stock[Species(id)]=row;
            }
        }
        for(auto& [id,row]:stock)if(!meta.valid.contains(id))meta.extra.emplace(id,row);
    }
    if(fieldActive){
        Snapshot stamp{meta.session,meta.sequence,true,{},{},meta.origin};
        try {
            auto batch=scene::scan.capture(cam,meta.width,meta.height);
            if(batch.scope){
                static treasure::Source source;
                source.send(stamp,batch.scope,batch.items,scene::scan.info);
            }
        }catch(...){scene::scan.scanned=false;}
        try {
            ranch_query::publish(stamp);
        }catch(...){}
    }
    host->frame(meta,cam,actors);
}
}
void SetOverlayFieldAllowed(bool allowed){
    using namespace companion;
    if(allowed!=fieldActive){
        fieldActive=allowed;
        companion::scene::scan.scanned=false;
        companion::scene::scan.camera=nullptr;
        companion::scene::scan.currentWorld=nullptr;
        g_LibraryCache.clear();
        g_CachedFieldMonsters.clear();
        g_LastMonsterActorScanTick=0;
        lastFrame=0;
        if(host && !host->start(26482399,++generation))host=nullptr;
        seq=0;
    }
    if(!allowed)publish(OverlayCamera{},{});
}
bool IsMonsterOverlayActive(){return companion::fieldActive && companion::host;}
void SetOverlayLanguage(int32_t,const OverlayOfficialLabels&){}
void PublishOverlayFrame(const OverlayCamera& cam,std::vector<OverlayMonsterInfo>&& actors){
    companion::publish(cam,actors);
}
