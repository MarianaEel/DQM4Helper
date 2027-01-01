#include <unordered_map>
#include <tuple>
#include "placements.hpp"
#include "field_query.hpp"
#include "runtime_placements.hpp"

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
enum class Type {ignore,table,pot,chest,root,flower,pickup,searchable};
// Streaming can leave a pre-watering copy beside the finished one. A positive
// after-only observation wins at this location until this field session ends.
// Invisible, unloaded and transitional meshes never mark anything completed.
struct PlantMarkers {
    using Spot=std::tuple<Kind,long long,long long,long long>;
    std::set<Spot> finished;
    std::map<Spot,Sample> current;
    void beginFrame(bool changedWorld){
        current.clear();
        if(changedWorld)finished.clear();
    }
    void observe(const Sample& sample,bool before,bool after){
        Spot spot{sample.kind,std::llround(sample.x),std::llround(sample.y),std::llround(sample.z)};
        if(after && !before)finished.insert(spot);
        auto it=current.try_emplace(spot,sample).first;
        if(!before || after || finished.contains(spot))it->second.eligible=false;
    }
    void append(std::vector<Sample>& samples) const {
        for(const auto& [spot,item]:current)if(item.eligible)samples.push_back(item);
    }
};
struct Scan {
    PlantMarkers plants;
    uint32_t pot=0,chest=0,root=0,flower=0,table=0,fixed=0,random=0,world=0,level=0;
    Layout layout;
    uint32_t contact=0,examine=0;
    int access=0,state=0,contactState=0,owner=0;
    int mesh01=0,mesh02=0;
    BoolColumn hiddenCol,eventOnlyCol,visibleCol,hiddenInGameCol;
    std::unordered_map<Ptr,Type> classes;
    Diagnostics info{};
    Ptr previous=nullptr;
    Type last=Type::ignore;
    std::vector<Actor> actors;
    Ref sheets[2]{};
    Sheet catalog[2]{};
    RuntimeSheet runtime[2]{};
    Ptr (*runtimeTable)(bool)=RuntimeSheet::table;
    Ptr camera=nullptr,currentWorld=nullptr;
    uint64_t scope=0;
    bool scanned=false;
    void begin(){
        pot=name(L"FieldPotObject");chest=name(L"FieldTresureBoxObject");
        contact=name(L"FieldContactGetObject");examine=name(L"FieldExamineBase");
        root=name(L"FieldCampRoot");flower=name(L"FieldFlower");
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
            else if(baseType(cls,root))it->second=Type::root;
            else if(baseType(cls,flower))it->second=Type::flower;
            else if(baseType(cls,contact))it->second=Type::pickup;
            else if(baseType(cls,examine))it->second=Type::searchable;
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
        }else if(actors.size()<4096){
            Kind k=t==Type::pot?Kind::pot:t==Type::chest?Kind::chest:t==Type::root?Kind::root:
                   t==Type::flower?Kind::flower:t==Type::pickup?Kind::pickup:Kind::searchable;
            actors.push_back({ref,k});
        }
    }
    void finish(){
        if(!layout.next && !actors.empty()){
            for(auto& a:actors){
                if(!a.live())continue;
                auto actorType=baseType(a.cls,name(L"Actor"));
                if(actorType && layout.calibrate(actorType)){
                    hiddenCol=layout.boolField(actorType,name(L"bHidden"));
                    break;
                }
            }
        }
        if(!layout.next)return;
        if(!access || !state || !contactState){
            for(auto& a:actors){
                if(a.kind==Kind::root || a.kind==Kind::flower)continue;
                bool pickup=a.kind==Kind::pickup;
                if(pickup?contactState:state)continue;
                if(!a.live())continue;
                auto component=layout.field(baseType(a.cls,name(L"FieldAccessObject")),name(L"_access_actor_component"));
                if(component.size!=8 || component.offset<0x1e0 || (access && component.offset!=access))continue;
                access=component.offset;
                if(pickup){
                    auto type=baseType(a.cls,contact);
                    auto shadow=layout.field(type,name(L"_shadow_effect_niagara_component"));
                    if(shadow.size==8 && shadow.offset>=access+8 && shadow.offset+12<=read<int>(type,0x58))
                        contactState=shadow.offset+8;
                }else{
                    auto guide=layout.field(baseType(a.cls,examine),name(L"_guide_type"));
                    if(guide.offset>=access+12)state=guide.offset-4;
                }
                if(state && contactState)break;
            }
        }
        if(!mesh01 || !visibleCol.valid()){
            for(auto& a:actors){
                if(a.kind!=Kind::root && a.kind!=Kind::flower)continue;
                auto obj=a.live();
                if(!obj)continue;
                auto plantType=baseType(a.cls,name(L"FieldPlantBase"));
                if(!plantType)break;
                auto m1=layout.field(plantType,name(L"_mesh_01"));
                auto m2=layout.field(plantType,name(L"_mesh_02"));
                auto ev=layout.boolField(plantType,name(L"_is_event_only"));
                if(m1.size==8 && m2.size==8){
                    mesh01=m1.offset;mesh02=m2.offset;eventOnlyCol=ev;
                    Ptr comp=read<Ptr>(obj,mesh01);
                    if(!comp)comp=read<Ptr>(obj,mesh02);
                    if(comp){
                        auto scType=baseType(read<Ptr>(comp,0x10),name(L"SceneComponent"));
                        if(scType){
                            visibleCol=layout.boolField(scType,name(L"bVisible"));
                            hiddenInGameCol=layout.boolField(scType,name(L"bHiddenInGame"));
                        }
                    }
                }
                break;
            }
        }
        for(int i=0;i<2;++i){
            auto data=sheets[i].live();
            if(data)catalog[i].bind(data,baseType(sheets[i].cls,table),layout,i!=0);
            else catalog[i]={};
            if(catalog[i].ready().empty())runtime[i].bind(runtimeTable(i!=0));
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
        plants.beginFrame(w!=currentWorld);
        if(w!=currentWorld){currentWorld=w;++scope;}
        info={1,uint32_t(actors.size()),0,0,0,uint32_t(layout.next!=0 && (state || contactState || mesh01))};
        if(!layout.next)return {scope,{}};
        auto rewards=[&](int i)->const Plans&{
            catalog[i].step(sheets[i].live());
            auto& raw=catalog[i].ready();
            return raw.empty()?runtime[i].step(runtimeTable(i!=0),i!=0):raw;
        };
        auto& fixedPlans=rewards(0);
        auto& randomPlans=rewards(1);
        info.fixed=uint32_t(fixedPlans.size());
        info.random=uint32_t(randomPlans.size());
        std::vector<Sample> samples;
        for(auto& ref:actors){
            auto obj=ref.live();
            if(!obj || worldOf(read<Ptr>(obj,0x20))!=w)continue;
            if(ref.kind==Kind::root || ref.kind==Kind::flower){
                if(!mesh01 || !mesh02 || !visibleCol.valid())continue;
                if(hiddenCol.valid() && hiddenCol.readFrom(obj))continue;
                if(eventOnlyCol.valid() && eventOnlyCol.readFrom(obj))continue;
                Ptr before=read<Ptr>(obj,mesh01),after=read<Ptr>(obj,mesh02);
                if(!before || !after)continue;
                auto compVis=[&](Ptr c){return visibleCol.readFrom(c) && (!hiddenInGameCol.valid() || !hiddenInGameCol.readFrom(c));};
                bool first=compVis(before),second=compVis(after);
                if(!first && !second)continue;
                double x=0,y=0,z=0;
                if(!SafeReadCompWorldPos(read<void*>(obj,0x1b8),&x,&y,&z))continue;
                if(std::abs(x-cam.x)>12000 || std::abs(y-cam.y)>12000 || std::abs(z-cam.z)>1500)continue;
                if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))continue;
                plants.observe({uint32_t(ref.index)+1,ref.kind,0,true,x,y,z,{}},first,second);
                continue;
            }
            int offset=ref.kind==Kind::pickup?contactState:state;
            if(!access || !offset)continue;
            auto status=read<int>(obj,offset,-1);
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
            samples.push_back({uint32_t(ref.index)+1,ref.kind,status,eligible,x,y,z,std::move(key)});
        }
        plants.append(samples);
        info.usable=uint32_t(std::count_if(samples.begin(),samples.end(),[](const auto& s){return s.eligible && s.state==0;}));
        return project(scope,cam,width,height,samples,fixedPlans,randomPlans,lookup);
    }
};
static Scan scan;
}
