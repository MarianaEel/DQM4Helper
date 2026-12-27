#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "../third_party/flat/projection.hpp"
#include "channel.hpp"
#include <span>
#include <set>
#include <algorithm>
namespace dqm4::internal {
inline std::string utf8(const std::wstring& value) {
    if(value.empty() || value.size()>256 || value.find(L'\0')!=std::wstring::npos) return {};
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),int(value.size()),nullptr,0,nullptr,nullptr);
    if(!n) return {};
    std::string out(n,'\0');
    WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value.data(),int(value.size()),out.data(),n,nullptr,nullptr);
    return out;
}
// Never infer query success from the upstream default values (false, false, 0).
struct Validity { bool library=false, count=false; };
struct Input {
    std::uint64_t session, sequence;
    Origin origin;
    bool inField;
    float width, height;
    std::map<Species,Validity> valid;
    std::map<Species,Stock> extra; // additional verified species, not necessarily on screen
};
inline Snapshot adapt(const Input& meta, const flat::OverlayCamera& cam,
                      std::span<const flat::OverlayMonsterInfo> monsters) {
    Snapshot s{meta.session,meta.sequence,meta.inField,meta.extra,{},meta.origin};
    if(!s.inField) return s;
    struct Projected { Actor actor; float distance; };
    std::vector<Projected> projected;
    for(const auto& m:monsters) {
        if(m.kindId<0) continue;
        auto id=Species(m.kindId);
        auto it=meta.valid.find(id);
        if(it!=meta.valid.end() && !meta.extra.contains(id)) {
            Stock value{};
            if(it->second.library)
                value.record=m.recruited?Record::recruited:m.seen?Record::seen:Record::unseen;
            if(it->second.count && m.ownedCount>=0) value.owned=m.ownedCount;
            auto [pos,added]=s.inventory.emplace(id,value);
            if(!added && (pos->second.record!=value.record || pos->second.owned!=value.owned))
                pos->second={};
        }
        float x=0,y=0,distance=0;
        if(!flat::ProjectWorldToScreen(cam,m.worldX,m.worldY,m.worldZ,meta.width,meta.height,x,y,distance)) continue;
        auto name=utf8(m.name);
        Actor a{id,name.empty()?"未知":name,x/meta.width,y/meta.height};
        if(m.level>0) a.level=m.level;
        projected.push_back({std::move(a),distance});
    }
    std::stable_sort(projected.begin(),projected.end(),[](const auto& a,const auto& b){
        return a.distance<b.distance;
    });
    s.visible.reserve(projected.size());
    for(auto& p:projected) s.visible.push_back(std::move(p.actor));
    return s;
}
}
