#pragma once
#include "loot.hpp"

// Steam 26482399 only. Resolve field names against the loaded reflected types.
// No LoadAsset, writes, or calls on a background thread.
namespace companion::scene {
using namespace loot;
using Ptr=const unsigned char*;
template<class T> T read(Ptr base,size_t offset,T fallback={}){
    if(!base)return fallback;
    __try {
        T value;
        std::memcpy(&value,base+offset,sizeof(T));
        return value;
    } __except(EXCEPTION_EXECUTE_HANDLER){return fallback;}
}
inline uint32_t name(const wchar_t* text){
    uint64_t id=0;
    if(g_NameCtor)g_NameCtor(&id,text,0); // FNAME_Find
    return uint32_t(id);
}
inline Ptr parent(Ptr type){return read<Ptr>(type,0x40);}
inline Ptr baseType(Ptr type,uint32_t id){
    if(id)for(int i=0;type && i<32;++i,type=parent(type))
        if(read<uint32_t>(type,0x18)==id)return type;
    return nullptr;
}
struct Column {
    int offset=-1,size=0;
    uint32_t type=0;
    bool valid() const{return offset>=0 && size>0;}
};
struct BoolColumn {
    int offset=-1;
    unsigned char mask=0;
    bool valid() const{return offset>=0 && mask!=0;}
    bool readFrom(Ptr obj,bool fallback=false) const {
        if(!obj || !valid())return fallback;
        return (read<unsigned char>(obj,offset)&mask)!=0;
    }
};
struct Layout {
    int next=0;
    Column field(Ptr type,uint32_t key) const {
        if(!next || !key)return {};
        int limit=read<int>(type,0x58);
        if(limit<=0 || limit>65536)return {};
        auto f=read<Ptr>(type,0x50);
        for(int i=0;f && i<512;++i,f=read<Ptr>(f,next)){
            if(read<uint32_t>(f,next+8)!=key)continue;
            auto offset=read<int>(f,next+0x2c,-1);
            auto size=read<int>(f,next+0x1c);
            if(offset<0 || size<=0 || size>limit || offset>limit-size)return {};
            return {offset,size,read<uint32_t>(read<Ptr>(f,8),0)};
        }
        return {};
    }
    BoolColumn boolField(Ptr type,uint32_t key) const {
        if(!next || !key)return {};
        for(int depth=0;type && depth<16;++depth,type=parent(type)){
            int limit=read<int>(type,0x58);
            if(limit<=0 || limit>65536)continue;
            auto f=read<Ptr>(type,0x50);
            for(int i=0;f && i<512;++i,f=read<Ptr>(f,next)){
                if(read<uint32_t>(f,next+8)!=key)continue;
                auto offset=read<int>(f,next+0x2c,-1);
                auto size=read<int>(f,next+0x1c);
                if(offset<0 || size!=1 || offset>=limit)return {};
                for(int base:{next+0x58,next+0x54,next+0x50,next+0x5c,next+0x60}){
                    auto fieldSize=read<unsigned char>(f,base);
                    auto byteOff=read<unsigned char>(f,base+1);
                    auto byteMask=read<unsigned char>(f,base+2);
                    auto fieldMask=read<unsigned char>(f,base+3);
                    bool powerOfTwo=byteMask!=0 && (byteMask&(byteMask-1))==0;
                    if(fieldSize==1 && byteOff<4 && (powerOfTwo || byteMask==0xff) &&
                       (fieldMask==byteMask || fieldMask==0xff) && offset+byteOff<limit){
                        return {offset+byteOff,byteMask};
                    }
                }
                return {offset,0xff};
            }
        }
        return {};
    }
    bool calibrate(Ptr actorClass){
        auto root=name(L"RootComponent");
        for(int n:{0x18,0x20}){
            next=n;
            auto c=field(actorClass,root);
            if(c.offset==0x1b8 && c.size==8)return true;
        }
        next=0;
        return false;
    }
};
inline bool copyText(Ptr data,wchar_t* buffer,int* size){
    __try {
        auto s=*reinterpret_cast<const FString*>(data);
        if(s.Num<0 || s.Num>192 || s.Max<s.Num || s.Max>4096)return false;
        *size=s.Num?s.Num-1:0;
        if(s.Num){
            if(!s.Data || s.Data[*size]!=0)return false;
            std::memcpy(buffer,s.Data,sizeof(wchar_t)*s.Num);
        }
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool stringAt(Ptr data,std::wstring& out){
    wchar_t buffer[192]{};
    int size=0;
    if(!data || !copyText(data,buffer,&size) || std::wcslen(buffer)!=size_t(size))return false;
    out.assign(buffer,size);
    return true;
}
inline bool medal(const std::wstring& s){
    return s==L"ちいさなメダル" || s==L"小さなメダル" || s==L"Mini Medal" || s==L"小徽章";
}
inline Kind container(const std::wstring& s){
    if(s==L"茶宝箱" || s==L"木箱" || s==L"木の宝箱" || s==L"Wooden Chest" || s==L"Crate")return Kind::crate;
    if(s==L"宝箱" || s==L"緑宝箱" || s==L"赤宝箱" || s==L"Chest" || s==L"Treasure chest" ||
       s.find(L"宝箱")!=std::wstring::npos)return Kind::chest;
    return Kind::pot;
}
inline void addOutcome(Plan& p,Kind kind,const std::wstring& category,const std::wstring& item,bool quantityOK){
    auto reward=Reward::other;
    if(category!=L"擬態" && (medal(item) || medal(category)))
        reward=quantityOK?Reward::medal:Reward::unknown;
    // A disguised monster may have no symbol. Keep its ordinal, but use
    // the actual medal slot to classify a mixed pool.
    if(!p.slots || reward==Reward::medal)p.kind=kind;
    p.outcomes[p.slots++]=reward;
}
inline void record(Plans& plans,const std::wstring& zone,std::wstring key,const Plan& plan){
    if(zone.empty() || key.empty())return;
    auto prefix=zone+L"!";
    if(key.find(L'!')==std::wstring::npos)key=prefix+key;
    if(!key.starts_with(prefix) || key.size()>189)return;
    auto [it,inserted]=plans.emplace(std::move(key),plan);
    if(!inserted && it->second!=plan)it->second={};
}
struct Sheet {
    Ptr rows=nullptr,structure=nullptr;
    int count=0,cursor=0;
    Plans plans;
    Column area,id;
    struct Slot {Column chance,kind,item,symbol,amount;};
    std::array<Slot,10> slots{};
    bool random=false;
    uint32_t stringType=0,nameType=0;
    bool text(Ptr row,Column col,std::wstring& out) const {
        if(!col.valid())return false;
        if(col.size==16 && (!col.type || !stringType || col.type==stringType))
            return stringAt(row+col.offset,out);
        if(col.size==8 && nameType && col.type==nameType){
            out=FNameToWString(read<uint64_t>(row,col.offset));
            return out.size()<=191;
        }
        return false;
    }
    void bind(Ptr table,Ptr cls,const Layout& layout,bool dynamic){
        auto rowType=layout.field(cls,name(L"RowStruct"));
        Ptr type=rowType.size==8?read<Ptr>(table,rowType.offset):nullptr;
        Ptr map=type?table+rowType.offset+8:nullptr;
        auto data=read<Ptr>(map,0);
        int n=read<int>(map,8);
        if(!data || !type || n<1 || n>65536 || read<int>(map,12)<n || read<int>(map,0x34,-1)!=0){
            *this={};return;
        }
        if(data==rows && n==count && type==structure)return;
        *this={};
        random=dynamic;
        area=layout.field(type,name(L"field_map_id"));
        id=layout.field(type,name(L"id"));
        if(!area.valid() || !id.valid())return;
        stringType=name(L"StrProperty");nameType=name(L"NameProperty");
        static constexpr const wchar_t* suffix[]={L"one",L"two",L"three",L"four",L"five",L"six",L"seven",L"eight",L"nine",L"ten"};
        for(int i=0;i<(random?10:1);++i){
            auto find=[&](std::wstring key){
                if(random)key+=std::wstring(L"_")+suffix[i];
                return layout.field(type,name(key.c_str()));
            };
            auto& s=slots[i];
            s={random?find(L"probability"):Column{},find(random?L"spawn_kind":L"kind"),
               find(L"item"),find(L"symbol"),find(random?L"max_num":L"num")};
            if((random && s.chance.size!=4) || !s.item.valid() || !s.kind.valid() || !s.symbol.valid())return;
        }
        mapOffset=rowType.offset+8;
        rows=data;structure=type;count=n;
    }
    void parse(Ptr row){
        std::wstring zone,key;
        if(!row || !text(row,area,zone) || !text(row,id,key) || zone.empty() || key.empty())return;
        Plan p{};
        p.random=random;
        for(auto& slot:slots){
            if(random && read<int>(row,slot.chance.offset)<=0)continue;
            std::wstring symbol,item,kind;
            if(!text(row,slot.symbol,symbol) || !text(row,slot.item,item) || !text(row,slot.kind,kind))return;
            auto k=container(symbol);
            bool pot=symbol==L"壺" || symbol==L"壷" || symbol==L"つぼ" || symbol.starts_with(L"ツボ") || symbol==L"Pot";
            addOutcome(p,k,kind,item,random || !pot || (slot.amount.size==4 && read<int>(row,slot.amount.offset)>0));
            if(!random)break;
        }
        record(plans,zone,std::move(key),p);
    }
    // Dense, read-only UDataTable rows. Consume in bounded slices, and never
    // publish a partial index (a later conflicting row must suppress the star).
    void step(Ptr table){
        if(!rows)return;
        if(!table || read<Ptr>(table,mapOffset)!=rows || read<int>(table,mapOffset+8)!=count ||
           read<Ptr>(table,mapOffset-8)!=structure || read<int>(table,mapOffset+0x34,-1)!=0){
            *this={};return;
        }
        if(cursor>=count)return;
        auto end=(std::min)(cursor+96,count);
        for(;cursor<end;++cursor)parse(read<Ptr>(rows,24ull*cursor+8));
    }
    int mapOffset=0;
    const Plans& ready() const {
        static const Plans none;
        return cursor==count?plans:none;
    }
};
}
