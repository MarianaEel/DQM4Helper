#pragma once
#include "placements.hpp"
#include "field_query.hpp"
#include "field_maps.hpp"

namespace companion::scene {
// Steam 26482399 keeps compiled placements separately from the source
// UDataTables. These are static reward definitions, never save flags or rolls.
struct RuntimeSheet {
    struct Dense {
        Ptr data=nullptr;
        int count=0;
        bool operator==(const Dense&) const =default;
    };
    static Dense dense(Ptr map,int limit){
        auto data=read<Ptr>(map,0);
        int n=read<int>(map,8);
        if(!data || n<=0 || n>limit || read<int>(map,12)<n ||
           read<int>(map,0x34,-1)!=0)return {};
        return {data,n};
    }
    struct Area {
        int id;
        Ptr entry;
        Dense rows;
        bool operator==(const Area&) const =default;
    };
    Ptr owner=nullptr;
    Dense outer;
    std::vector<Area> areas;
    size_t area=0;
    int cursor=0;
    Plans plans;

    static Ptr table(bool random){
        static auto image=supported();
        if(!image)return nullptr;
        auto obj=read<Ptr>(image,random?0xabe7fb0:0xabf66b0);
        return read<Ptr>(obj,0)==image+(random?0x98e60d0:0x98e6060)?obj:nullptr;
    }
    // Called during actor discovery. Each entry is an integer map ID
    // followed by a TMap<FString, placement>. Reject sparse or stale maps.
    void bind(Ptr obj){
        if(!obj){*this={};return;}
        auto maps=dense(obj+0x18,256);
        std::vector<Area> next;
        int remaining=65536;
        for(int i=0;i<maps.count;++i){
            auto entry=maps.data+0x60ull*i;
            int id=read<int>(entry,0,-1);
            if(unsigned(id)>=std::size(fieldMaps))continue;
            auto rows=dense(entry+8,remaining);
            if(!rows.data)continue;
            next.push_back({id,entry,rows});
            remaining-=rows.count;
        }
        if(obj==owner && outer==maps && areas==next)return;
        *this={};
        owner=obj;outer=maps;areas=std::move(next);
    }
    void parse(Ptr entry,int zone,bool random){
        auto row=entry+0x10;
        std::wstring key,id;
        if(read<int>(row,8,-1)!=zone || !stringAt(entry,key) || key.empty() ||
           !stringAt(row+0x10,id) || key!=id)return;
        Plan p{};
        p.random=random;
        if(!random){
            int symbol=read<int>(row,0x40,-1);
            std::wstring kind,item;
            if(symbol<0 || !stringAt(row+0x48,kind) || !stringAt(row+0x58,item))return;
            auto k=symbol==15?Kind::crate:(symbol==0 || symbol==16)?Kind::chest:Kind::pot;
            addOutcome(p,k,kind,item,(symbol!=1 && symbol!=20) || read<int>(row,0x68)>0);
        }else{
            for(int i=0;i<10;++i){
                auto slot=row+0x40+0x40*i;
                if(read<int>(slot,0)<=0)continue;
                std::wstring symbol,kind,item;
                if(!stringAt(slot+8,symbol) || !stringAt(slot+0x18,kind) || !stringAt(slot+0x28,item))return;
                addOutcome(p,container(symbol),kind,item,true);
            }
        }
        record(plans,fieldMaps[zone],std::move(key),p);
    }
    const Plans& step(Ptr obj,bool random){
        static const Plans empty;
        if(!obj || obj!=owner || dense(obj+0x18,256)!=outer){*this={};return empty;}
        int budget=96;
        while(budget && area<areas.size()){
            auto& a=areas[area];
            if(read<int>(a.entry,0,-1)!=a.id || dense(a.entry+8,65536)!=a.rows){*this={};return empty;}
            int end=(std::min)(a.rows.count,cursor+budget);
            budget-=end-cursor;
            for(;cursor<end;++cursor)parse(a.rows.data+(random?0x300ull:0x88ull)*cursor,a.id,random);
            if(cursor==a.rows.count){++area;cursor=0;}
        }
        return area==areas.size()?plans:empty;
    }
};
}
