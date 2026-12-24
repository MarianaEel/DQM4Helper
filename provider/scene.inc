#include <unordered_map>
#include "placements.hpp"
#include "field_query.hpp"

namespace companion::scene {
struct Ref {
    void* object=nullptr;
    int index=-1,serial=0;
    Ptr cls=nullptr;
    Ptr live() const {
        if(!object || !g_UObjectChunksPtr || !g_UObjectNumPtr ||
           !SafeIsSlotStillAlive(reinterpret_cast<FUObjectItem**>(*g_UObjectChunksPtr),
                                 *g_UObjectNumPtr,object,index,serial))return nullptr;
        Ptr p=static_cast<Ptr>(object);
        if(read<uint32_t>(p,8,kSkipObjectFlags)&kSkipObjectFlags || read<Ptr>(p,0x10)!=cls)return nullptr;
        return p;
    }
};
struct Actor : Ref {
    Kind kind{};
};
enum class Type {ignore,table,pot,chest};
struct Scan {
    uint32_t pot=0,chest=0,table=0,fixed=0,random=0,world=0,level=0;
    Layout layout;
    int access=0,state=0,owner=0;
    std::unordered_map<Ptr,Type> classes;
    Diagnostics info{};
    Ptr previous=nullptr;
    Type last=Type::ignore;
    std::vector<Actor> actors;
    Ref sheets[2]{};
    Sheet catalog[2]{};
    Ptr camera=nullptr,currentWorld=nullptr;
    uint64_t scope=0;
    bool scanned=false;
    void begin(){
        pot=name(L"FieldPotObject");chest=name(L"FieldTresureBoxObject");
        table=name(L"DataTable");fixed=name(L"DT_FieldFixedItemPlacement");random=name(L"DT_FieldRandomItemPlacement");
        world=name(L"World");level=name(L"Level");
        previous=nullptr;classes.clear();actors.clear();sheets[0]={};sheets[1]={};
        scanned=true;
    }
    Type classify(Ptr cls){
        if(!cls)return Type::ignore;
        if(cls==previous)return last;
        previous=cls;
        auto [it,added]=classes.try_emplace(cls,Type::ignore);
        if(added){
            if(baseType(cls,table))it->second=Type::table;
            else if(baseType(cls,pot))it->second=Type::pot;
            else if(baseType(cls,chest))it->second=Type::chest;
        }
        return last=it->second;
    }
    void observe(void* obj,void* klass,int idx,int serial){
        Ptr cls=static_cast<Ptr>(klass);
        auto t=classify(cls);
        if(t==Type::ignore)return;
        auto p=static_cast<Ptr>(obj);
        if(read<uint32_t>(p,8,kSkipObjectFlags)&kSkipObjectFlags)return;
        Ref ref{obj,idx,serial,cls};
        if(t==Type::table){
            auto id=read<uint32_t>(p,0x18);
            if(id && (id==fixed || id==random))sheets[id==random?1:0]=ref;
        }else if(actors.size()<4096)actors.push_back({ref,t==Type::pot?Kind::pot:Kind::chest});
    }
    void finish(){
        if(!layout.next && !actors.empty()){
            auto cls=actors.front().cls;
            if(!actors.front().live())return;
            layout.calibrate(baseType(cls,name(L"Actor")));
            auto component=layout.field(baseType(cls,name(L"FieldAccessObject")),name(L"_access_actor_component"));
            auto guide=layout.field(baseType(cls,name(L"FieldExamineBase")),name(L"_guide_type"));
            if(component.size!=8 || component.offset<0x1e0 || guide.offset<component.offset+8){
                layout={};return;
            }
            access=component.offset;
            state=guide.offset-4;
        }
        if(!layout.next)return;
        for(int i=0;i<2;++i){
            auto data=sheets[i].live();
            if(data)catalog[i].bind(data,baseType(sheets[i].cls,table),layout,i!=0);
            else catalog[i]={};
        }
    }
    Ptr worldOf(Ptr p){
        for(int i=0;p && i<8;++i,p=read<Ptr>(p,0x20)){
            Ptr cls=read<Ptr>(p,0x10);
            if(baseType(cls,world))return p;
            if(auto type=baseType(cls,level)){
                if(!owner && layout.next){
                    auto owning=layout.field(type,name(L"OwningWorld"));
                    if(owning.size==8)owner=owning.offset;
                }
                if(owner)if(auto w=read<Ptr>(p,owner))return w;
            }
        }
        return nullptr;
    }
    Batch capture(const OverlayCamera& cam,float width,float height){
        if(!scanned || !camera)return {};
        auto w=worldOf(camera);
        if(!w)return {};
        if(w!=currentWorld){currentWorld=w;++scope;}
        info={1,uint32_t(actors.size()),0,0,0,uint32_t(layout.next!=0)};
        if(!layout.next)return {scope,{}};
        for(int i=0;i<2;++i)catalog[i].step(sheets[i].live());
        info.fixed=uint32_t(catalog[0].ready().size());
        info.random=uint32_t(catalog[1].ready().size());
        std::vector<Sample> samples;
        for(auto& ref:actors){
            auto obj=ref.live();
            if(!obj || worldOf(read<Ptr>(obj,0x20))!=w)continue;
            auto status=read<int>(obj,state,-1);
            if(status<0 || status>10)continue;
            auto eligible=read<unsigned char>(obj,access-16)==1;
            double x=0,y=0,z=0;
            if(!status){
                if(!eligible || !SafeReadCompWorldPos(read<void*>(obj,0x1b8),&x,&y,&z))continue;
                if(std::abs(x-cam.x)>7500 || std::abs(y-cam.y)>7500 || std::abs(z-cam.z)>1200)continue;
            }
            std::wstring key;
            if(!stringAt(obj+access-32,key) || key.size()>189)continue;
            auto sep=key.find(L'!');
            if(!sep || sep==std::wstring::npos || sep+1>=key.size())continue;
            if(!status)++info.usable;
            samples.push_back({uint32_t(ref.index)+1,ref.kind,status,eligible,x,y,z,std::move(key)});
        }
        return project(scope,cam,width,height,samples,catalog[0].ready(),catalog[1].ready(),lookup);
    }
};
static Scan scan;
}
