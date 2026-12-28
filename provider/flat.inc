#pragma once
// Curve-only MPC override adapted from Flat World (MIT).
// Zeroes only MPC_Field_Curve curvature scalars when the companion flat-world toggle is on.
namespace companion::flatworld {
struct CurveCol {
    uint64_t fname=0;
    bool isCurve=false,hasTotalMult=false;
    struct Param { uint64_t fn; float def; int role; }; // 1=totalMult, 2=curveCoeff, 3=distantSink
    std::vector<Param> params;
    std::unordered_map<uint64_t,int> roles;
};
struct TrackedInst {
    void* ptr=nullptr;
    int32_t index=-1,serial=0;
    uint64_t objFName=0,clsFName=0;
};
static std::mutex g_mtx;
static std::unordered_map<void*,CurveCol> g_cols;
static std::unordered_map<void*,TrackedInst> g_insts;
static std::unordered_map<void*,std::unordered_map<uint64_t,float>> g_vanilla;
static std::unordered_set<void*> g_inited;
static thread_local bool g_inOverride=false;
static std::atomic<uint32_t> g_wantPct{100};
static std::atomic<uint32_t> g_appliedPct{100};
static constexpr int kFastSlots=4;
static std::atomic<void*> g_fastInsts[kFastSlots]{};
static std::atomic<bool> g_fastOverflow{false};
static HANDLE g_mapFile=nullptr;
static volatile uint32_t* g_mapView=nullptr;
static uint64_t g_lastOpenTry=0;

static void syncFastSlotsLocked(){
    int i=0;
    for(auto& [ptr,_]:g_insts){
        if(i<kFastSlots)g_fastInsts[i++].store(ptr,std::memory_order_relaxed);
    }
    bool over=int(g_insts.size())>kFastSlots;
    for(;i<kFastSlots;++i)g_fastInsts[i].store(nullptr,std::memory_order_relaxed);
    g_fastOverflow.store(over,std::memory_order_release);
}
static bool isTrackedFast(void* inst){
    if(!inst)return false;
    if(g_fastOverflow.load(std::memory_order_acquire))return true;
    for(int i=0;i<kFastSlots;++i)if(g_fastInsts[i].load(std::memory_order_relaxed)==inst)return true;
    return false;
}

static int curveRole(const std::wstring& n){
    if(n==L"TotalOffsetMultiplier")return 1;
    if(n==L"CurveCoefficient" || n==L"CurveCoefficientMin" ||
       n==L"AdditionalCurveCoefficientRatePerCameraHeightUnit")return 2;
    if(n==L"DistantViewSinkDistance")return 3;
    return 0;
}
static float computeScaled(const CurveCol& col,int role,float orig,uint32_t pct){
    if(pct>=100)return orig;
    float s=float(pct)/100.f;
    if(role==1 || role==3)return orig*s;
    if(role==2)return pct==0?0.f:(col.hasTotalMult?orig:orig*s);
    return orig;
}
static void* resolveCol(void* inst){
    if(!inst || !g_WeakGet)return nullptr;
    __try { return g_WeakGet(static_cast<uint8_t*>(inst)+0x2c); }
    __except(EXCEPTION_EXECUTE_HANDLER){ return nullptr; }
}
static bool worldValid(void* inst){
    if(!inst || !g_WeakIsValid)return false;
    __try { return g_WeakIsValid(static_cast<uint8_t*>(inst)+0x34)!=0; }
    __except(EXCEPTION_EXECUTE_HANDLER){ return false; }
}
static bool instAlive(const TrackedInst& t){
    if(!t.ptr || !g_UObjectChunksPtr || !g_UObjectNumPtr)return false;
    if(!SafeIsSlotStillAlive(reinterpret_cast<FUObjectItem**>(*g_UObjectChunksPtr),*g_UObjectNumPtr,t.ptr,t.index,t.serial))return false;
    uint64_t fn=0;
    if(!SafeReadUObjectFName(t.ptr,&fn) || fn!=t.objFName)return false;
    return worldValid(t.ptr);
}
static bool readInstMeta(void* inst,int32_t* outIdx,int32_t* outSer,uint64_t* outFn,uint64_t* outCn){
    __try {
        int32_t idx=*reinterpret_cast<int32_t*>(static_cast<uint8_t*>(inst)+0x0c);
        uint64_t fn=*reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(inst)+0x18);
        void* cls=*reinterpret_cast<void**>(static_cast<uint8_t*>(inst)+0x10);
        uint64_t cn=cls?*reinterpret_cast<uint64_t*>(static_cast<uint8_t*>(cls)+0x18):0;
        if(!g_UObjectChunksPtr || !g_UObjectNumPtr)return false;
        int32_t total=*g_UObjectNumPtr;
        if(idx<0 || idx>=total)return false;
        auto** chunks=reinterpret_cast<FUObjectItem**>(*g_UObjectChunksPtr);
        if(!chunks)return false;
        auto* chunk=chunks[idx/65536];
        if(!chunk)return false;
        const auto& slot=chunk[idx%65536];
        if(slot.Object!=inst)return false;
        *outIdx=idx;*outSer=slot.SerialNumber;*outFn=fn;*outCn=cn;
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){ return false; }
}
static bool registerInstLocked(void* inst){
    if(!inst)return false;
    int32_t idx=-1,ser=0;uint64_t fn=0,cn=0;
    if(!readInstMeta(inst,&idx,&ser,&fn,&cn))return false;
    auto it=g_insts.find(inst);
    if(it!=g_insts.end()){
        if(it->second.index==idx && it->second.serial==ser &&
           it->second.objFName==fn && it->second.clsFName==cn)return true;
        // Address was recycled for a new UMaterialParameterCollectionInstance.
        g_vanilla.erase(inst);
        g_inited.erase(inst);
    }
    g_insts[inst]={inst,idx,ser,fn,cn};
    syncFastSlotsLocked();
    return true;
}
static bool readScalarArray(void* col,FCollectionScalarParameter** outArr,int32_t* outNum){
    __try {
        *outArr=*reinterpret_cast<FCollectionScalarParameter**>(static_cast<uint8_t*>(col)+0x38);
        *outNum=*reinterpret_cast<int32_t*>(static_cast<uint8_t*>(col)+0x40);
        return *outArr!=nullptr && *outNum>0 && *outNum<1024;
    } __except(EXCEPTION_EXECUTE_HANDLER){ return false; }
}
static bool readScalarEntry(const FCollectionScalarParameter* arr,int32_t i,uint64_t* outFn,float* outDef){
    __try {
        *outFn=arr[i].ParameterName;
        *outDef=arr[i].DefaultValue;
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){ return false; }
}
static CurveCol* inspectLocked(void* col){
    uint64_t fn=0;
    if(!col || !SafeReadUObjectFName(col,&fn))return nullptr;
    auto it=g_cols.find(col);
    if(it!=g_cols.end() && it->second.fname==fn)return &it->second;
    CurveCol info{};info.fname=fn;
    auto cname=FNameToWString(fn);
    if(cname==L"MPC_Field_Curve")info.isCurve=true;
    FCollectionScalarParameter* arr=nullptr;int32_t num=0;
    if(readScalarArray(col,&arr,&num)){
        for(int32_t i=0;i<num;++i){
            uint64_t pfn=0;float def=0.f;
            if(!readScalarEntry(arr,i,&pfn,&def))break;
            auto pn=FNameToWString(pfn);
            int role=curveRole(pn);
            if(role==1){info.isCurve=true;info.hasTotalMult=true;}
            else if(role==2 && pn==L"CurveCoefficient")info.isCurve=true;
            if(role){
                info.params.push_back({pfn,def,role});
                info.roles[pfn]=role;
            }
        }
    }
    if(!info.isCurve){info.params.clear();info.roles.clear();}
    g_cols[col]=std::move(info);
    return &g_cols[col];
}
static bool safeSet(void* inst,uint64_t fn,float v){
    __try { return g_OrigSetScalar(inst,fn,v); }
    __except(EXCEPTION_EXECUTE_HANDLER){ return false; }
}
static void safeUpdateRender(void* inst){
    if(!g_OrigUpdateRenderState)return;
    __try { g_OrigUpdateRenderState(inst,0); } __except(EXCEPTION_EXECUTE_HANDLER){}
}
static bool safeGet(void* inst,uint64_t fn,float* out){
    if(!g_OrigGetScalar)return false;
    __try { return g_OrigGetScalar(inst,fn,out); }
    __except(EXCEPTION_EXECUTE_HANDLER){ return false; }
}
static void applyTo(void* inst,uint32_t pct){
    if(!inst || !worldValid(inst))return;
    void* col=resolveCol(inst);
    if(!col)return;
    std::vector<std::pair<uint64_t,float>> work;
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        auto* info=inspectLocked(col);
        if(!info || !info->isCurve)return;
        auto& van=g_vanilla[inst];
        for(auto& pm:info->params){
            auto vit=van.find(pm.fn);
            float orig=pm.def;
            if(vit!=van.end()){
                orig=vit->second;
            }else{
                float live=pm.def;
                g_inOverride=true;
                bool got=safeGet(inst,pm.fn,&live);
                g_inOverride=false;
                orig=got?live:pm.def;
                van[pm.fn]=orig;
            }
            work.push_back({pm.fn,computeScaled(*info,pm.role,orig,pct)});
        }
    }
    if(work.empty())return;
    g_inOverride=true;
    for(auto& [fn,val]:work)safeSet(inst,fn,val);
    safeUpdateRender(inst);
    g_inOverride=false;
}
static void pollFlag(){
    if(!g_mapView){
        uint64_t now=GetTickCount64();
        if(now-g_lastOpenTry<500)return;
        g_lastOpenTry=now;
        g_mapFile=OpenFileMappingW(FILE_MAP_READ,FALSE,L"Local\\DQM4.Companion.flat.1");
        if(g_mapFile)g_mapView=static_cast<volatile uint32_t*>(MapViewOfFile(g_mapFile,FILE_MAP_READ,0,0,sizeof(uint32_t)));
    }
    if(g_mapView){
        uint32_t v=*g_mapView;
        if(v>100)v=100;
        g_wantPct.store(v,std::memory_order_relaxed);
    }
}
static bool drifted(void* inst,uint32_t pct){
    if(pct>=100 || !inst || !worldValid(inst))return false;
    void* col=resolveCol(inst);
    if(!col)return false;
    struct Check { uint64_t fn; float expected; };
    std::vector<Check> checks;
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        auto* info=inspectLocked(col);
        if(!info || !info->isCurve)return false;
        auto vitMap=g_vanilla.find(inst);
        for(const auto& pm:info->params){
            float orig=pm.def;
            if(vitMap!=g_vanilla.end()){
                auto vit=vitMap->second.find(pm.fn);
                if(vit!=vitMap->second.end())orig=vit->second;
            }
            checks.push_back({pm.fn,computeScaled(*info,pm.role,orig,pct)});
        }
    }
    bool changed=false;
    for(const auto& c:checks){
        float live=0.f;
        g_inOverride=true;
        bool got=safeGet(inst,c.fn,&live);
        g_inOverride=false;
        if(got && std::fabs(live-c.expected)>1e-4f){
            std::lock_guard<std::mutex> lock(g_mtx);
            g_vanilla[inst][c.fn]=live;
            changed=true;
        }
    }
    return changed;
}
static uint64_t g_lastVerifyTick=0;
static void sync(){
    pollFlag();
    uint32_t want=g_wantPct.load(std::memory_order_relaxed);
    const bool pctChanged=(want!=g_appliedPct.load(std::memory_order_relaxed));
    const uint64_t now=GetTickCount64();
    const bool verifyNow=(!pctChanged && want<100 && (now-g_lastVerifyTick)>=1000);
    if(!pctChanged && !verifyNow)return;
    g_lastVerifyTick=now;
    if(pctChanged)g_appliedPct.store(want,std::memory_order_relaxed);
    std::vector<void*> list;
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        bool evicted=false;
        for(auto it=g_insts.begin();it!=g_insts.end();){
            if(!instAlive(it->second)){
                g_vanilla.erase(it->first);g_inited.erase(it->first);
                it=g_insts.erase(it);evicted=true;
            }else{
                list.push_back(it->first);++it;
            }
        }
        if(evicted)syncFastSlotsLocked();
    }
    for(void* inst:list){
        if(pctChanged || drifted(inst,want))applyTo(inst,want);
    }
}
static bool __fastcall hookSetScalar(void* inst,uint64_t fn,float val){
    if(g_inOverride || !inst)return g_OrigSetScalar(inst,fn,val);
    float out=val;
    if(void* col=resolveCol(inst)){
        std::lock_guard<std::mutex> lock(g_mtx);
        auto* info=inspectLocked(col);
        if(info && info->isCurve){
            auto rit=info->roles.find(fn);
            if(rit!=info->roles.end()){
                registerInstLocked(inst);
                g_vanilla[inst][fn]=val;
                uint32_t pct=g_wantPct.load(std::memory_order_relaxed);
                out=computeScaled(*info,rit->second,val,pct);
            }
        }
    }
    return g_OrigSetScalar(inst,fn,out);
}
static bool __fastcall hookGetScalar(void* inst,uint64_t fn,float* outVal){
    bool ok=g_OrigGetScalar(inst,fn,outVal);
    if(!ok || !inst || !outVal || g_inOverride || !isTrackedFast(inst))return ok;
    std::lock_guard<std::mutex> lock(g_mtx);
    auto it=g_vanilla.find(inst);
    if(it!=g_vanilla.end()){
        auto vit=it->second.find(fn);
        if(vit!=it->second.end())*outVal=vit->second;
    }
    return ok;
}
static void __fastcall hookUpdateRender(void* inst,uint8_t recreate){
    if(g_inOverride){g_OrigUpdateRenderState(inst,recreate);return;}
    bool initNow=false,isCurve=false;
    if(void* col=resolveCol(inst)){
        std::lock_guard<std::mutex> lock(g_mtx);
        auto* info=inspectLocked(col);
        if(info && info->isCurve){
            isCurve=true;
            registerInstLocked(inst);
            if(g_inited.insert(inst).second)initNow=true;
        }
    }
    g_OrigUpdateRenderState(inst,recreate);
    pollFlag();
    uint32_t want=g_wantPct.load(std::memory_order_relaxed);
    if(isCurve && want<100 && (initNow || recreate || drifted(inst,want)))applyTo(inst,want);
    sync();
}
static void install(uint8_t* setScalar,uint8_t* getScalar,uint8_t* updateRender){
    if(!setScalar || !updateRender)return;
    if(InstallDetour(setScalar,(void*)hookSetScalar,18,(void**)&g_OrigSetScalar)){
        if(getScalar)InstallDetour(getScalar,(void*)hookGetScalar,15,(void**)&g_OrigGetScalar);
        InstallDetour(updateRender,(void*)hookUpdateRender,14,(void**)&g_OrigUpdateRenderState);
    }
}
}
