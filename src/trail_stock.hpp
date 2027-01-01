#pragma once
#include "trail.hpp"

namespace hud {
// A pinned recipe keeps its shape until the player accepts a local replacement.
// Only suggest an actual individual with a direct hand-off to the next generation.
struct StockShortcut {
    Species species=0;
    uint32_t uid=0;
    bool main=false;
    std::vector<std::wstring> keep;
    std::wstring key;
    Trail branch()const{
        Trail result;
        auto& n=result.nodes.emplace_back();
        n.id=species;n.preferred=uid;n.keep=keep;n.end=1;
        n.note=main?L"选用主力个体":L"指定牧场个体";
        return result;
    }
    static std::map<int,StockShortcut> find(const Trail& t,const Book& book,const Snapshot& snap,
                                          const field::Pins& pins,const SkillContext& ctx,
                                          const std::vector<Trail::Status>& states){
        std::map<int,StockShortcut> result;
        if(t.nodes.size()!=states.size() || states.empty() || t.limited || !book.hasProfile() || book.waitingForSave)return result;
        Trail::Supply supply(book,snap,pins,t.nodes.front().id,t.nodes.front().practice(),&t.nodes,nullptr,&states);
        supply.protect(book,t.team);
        for(int j=1;j<int(states.size());++j){
            if(states[j].covered)continue;
            if(states[j].ready)--supply.available[t.nodes[j].id];
            if(states[j].source())supply.blocked.insert(states[j].source());
            if(t.nodes[j].specified())supply.blocked.insert(t.nodes[j].preferred);
        }
        for(int i=1;i<int(states.size());++i){
            auto& s=states[i];auto& n=t.nodes[i];auto& parent=t.nodes[n.parent];
            if(s.covered || s.alternative || n.specified() || n.remakeCount || n.practice() ||
               parent.keep.empty() || parent.practice() || states[n.parent].invalid || states[n.parent].materials)continue;
            const bool flexible=t.flexibleSlot(book,i)!=nullptr;
            // A plain copy might be available, while a *different* copy can
            // pass the final skill. Don't let a spare with no relevant talent
            // hide that option, even in a species-locked slot.
            std::set<std::wstring> direct;
            for(int j=n.parent+1;j<parent.end;j=t.nodes[j].end)if(auto used=book.findUnit(states[j].source()))
                for(auto& key:parent.keep)if(used->hasSkill(key))direct.insert(key);
            // An absent donor can be replaced by a second copy of a skill
            // already on the other parent. Its invested SP still transfers.
            if(direct.size()==parent.keep.size() && s.source())continue;
            std::tuple<int,bool,int,int> best{};
            for(auto& u:book.units){
                const bool same=u.species==n.id;
                if(!u.uid || u.locked() || supply.blocked.contains(u.uid) || (!same && (!flexible || s.source())) ||
                   !book.entries.contains(u.species) || book.precious(u.species) || !t.compatible(book,i,u.species))continue;
                auto count=snap.lookup(u.species).owned.value_or(0);
                if(count<=0 || (book.reserves.contains(u.species) && count<=book.reserves.at(u.species)) ||
                   (!u.needsConsent() && supply.available[u.species]+int(same && s.ready)<=0))continue;
                StockShortcut option;option.species=u.species;option.uid=u.uid;option.main=u.party==1;
                int sp=0;
                std::set<std::wstring> replaced;
                for(const auto& key:parent.keep)if((!direct.contains(key) || !s.source()) && u.hasSkill(key)){
                    if(auto it=ctx.talents.find(key);it!=ctx.talents.end())
                        replaced.insert(it->second.inputs.begin(),it->second.inputs.end());
                    if(option.key.empty())option.key=key;
                    option.keep.push_back(key);sp+=std::max(0,u.skillSp(key));
                }
                if(option.key.empty())continue;
                auto rank=std::tuple(int(option.keep.size()),!option.main,sp,u.level);
                if(rank<=best)continue;
                bool fits=true;
                for(auto& key:n.keep){
                    if(replaced.contains(key) || std::find(option.keep.begin(),option.keep.end(),key)!=option.keep.end())continue;
                    if(!u.hasSkill(key)){fits=false;break;}
                    option.keep.push_back(key);
                }
                if(!fits || option.keep.size()>3)continue;
                best=rank;result[i]=std::move(option);
            }
            if(auto it=result.find(i);it!=result.end())supply.blocked.insert(it->second.uid);
        }
        return result;
    }
};

// Compare a complete route with the current one. A shorter path that asks for
// party members is always an explicit offer, never a background edit.
struct StockRoute {
    Trail route;
    int saved=0;
    bool offered()const{return !route.nodes.empty();}
    std::wstring label()const{return saved?L"少配 "+std::to_wstring(saved)+L" 次":L"补齐材料";}
    static bool needsRepair(const Trail::Remaining& cost,const std::vector<Trail::Status>& states){
        return cost.unknown || cost.hunts || std::any_of(states.begin(),states.end(),
            [](auto& s){return !s.covered && (s.unverified || s.invalid);});
    }
    static StockRoute find(const Trail& t,const Book& book,const Snapshot& snap,const field::Pins& pins,
                           const SkillContext& ctx,const HuntAccess& access,const std::vector<Trail::Status>& states){
        if(states.empty() || states.size()!=t.nodes.size() || !book.hasProfile() || book.waitingForSave ||
           states[0].ready || t.nodes[0].practice() || t.nodes[0].keep.empty() || !t.upstream.empty() ||
           t.anchor || t.limited || std::any_of(t.nodes.begin(),t.nodes.end(),[](auto& n){
               return n.specified() || n.remakeCount;
           }))return {};
        auto before=t.remaining(book,states);
        const bool repair=needsRepair(before,states);
        if(before.pairs<(repair?1:2))return {};
        auto& goal=t.nodes.front();std::set<uint32_t> relevant;
        for(auto& u:book.units)if(u.uid && u.needsConsent() && !t.team.protectedUnit(u) && u.species!=goal.id &&
            book.entries.contains(u.species) && !book.precious(u.species)){
            for(auto& key:goal.keep){
                auto it=ctx.talents.find(key);
                if(u.hasSkill(key) || (it!=ctx.talents.end() && std::any_of(it->second.inputs.begin(),it->second.inputs.end(),
                    [&](auto& k){return u.hasSkill(k);})))relevant.insert(u.uid);
            }
        }
        const bool released=std::any_of(book.units.begin(),book.units.end(),[](const auto& u){
            return (u.party==1 || u.party==2) && u.guard==Individual::Guard::allow && !u.locked();
        });
        if(relevant.empty() && !released)return {};
        std::set<uint32_t> known;
        for(auto& s:states){
            if(s.candidate)relevant.insert(s.candidate);
            if(s.source())known.insert(s.source());
        }
        Trail::Supply stock(book,snap,pins,goal.id,false,nullptr,relevant.empty()?nullptr:&relevant);
        stock.protect(book,t.team);
        if(stock.approved.empty() && !released)return {};
        StockRoute result;auto& route=result.route;
        if(!route.skilledPair(book,stock,ctx,goal.id,goal.keep) &&
           !route.skillChain(book,stock,ctx,goal.id,goal.keep,before.pairs-int(!repair),known))return {};
        route.aim=t.aim;route.team=t.team;route.estimated=access.estimated;
        auto proposed=route.check(book,snap,pins,access,&ctx);
        bool usesMain=false;
        for(int i=1;i<int(route.nodes.size());++i)if(proposed[i].candidate){
            auto unit=book.findUnit(proposed[i].candidate);
            if(!unit || !stock.approved.contains(unit->uid))return {};
            route.nodes[i].choose(*unit);usesMain=true;
        }
        if(!usesMain){
            if(!released || std::none_of(proposed.begin()+1,proposed.end(),[&](const auto& state){
                auto u=book.findUnit(state.uid);
                return u && u->guard==Individual::Guard::allow;
            }))return {};
        }
        // A consent preview may include both party members. Compare their
        // actual points once both UIDs are explicit, before showing its cost.
        const bool knownBalances=std::all_of(route.nodes.begin(),route.nodes.end(),[&](const auto& n){
            if(!n.mainAllowed())return true;
            auto unit=book.findUnit(n.preferred);
            return unit && unit->unspentSp>=0;
        });
        if(knownBalances)route.planTransfers(book,snap,pins,ctx,access);
        auto accepted=route.check(book,snap,pins,access,&ctx);
        for(int i=0;i<int(accepted.size());++i){
            auto& s=accepted[i];
            if(s.invalid || s.unverified || s.candidate || (!s.covered && !s.ready && route.nodes[i].end==i+1))return {};
        }
        auto after=route.remaining(book,accepted);
        if(after.rare>before.rare || after.pairs>before.pairs || (!repair && after.pairs==before.pairs) ||
           after.unknown || after.hunts)return {};
        result.saved=before.pairs-after.pairs;
        return result;
    }
};
}
