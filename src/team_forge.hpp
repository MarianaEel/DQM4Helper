#pragma once
#include "team_build.hpp"

namespace hud {
// Inspect a skill independently of a species recipe. These are candidate
// carriers, never an allocation or proof of a valid pair on the monster tree.
struct TeamForge {
    struct Part {
        std::wstring key;
        int need=0,paid=0,spare=-1,eligible=0;
        uint32_t first=0,other=0;
        bool protectedUnit=false,claimed=false,known=false,onBody=false;
        ParentPoints::Split split{};
        bool usable()const{return first && !protectedUnit && !claimed && !onBody;}
        bool enough()const{return usable() && (!need || (known && paid>=need));}
        int gap()const{return std::max(0,need-paid);}
        bool train()const{return usable() && known && gap()>0 && spare>=0 && gap()>spare && !other;}
    };
    struct Page {
        std::wstring key;
        Part current;
        std::vector<Part> inputs;
        std::vector<Species> owners;
        int preferred=-1;
        std::wstring rule;
    };
    std::vector<std::wstring> path;
    Page page;
    int cursor=0,capacity=4;
    bool active()const{return !path.empty();}
    void start(const std::wstring& key){
        path={key};cursor=0;
    }
    void enter(int i){
        if(unsigned(i)>=page.inputs.size() || path.size()>=16)return;
        auto& key=page.inputs[i].key;
        if(std::find(path.begin(),path.end(),key)==path.end()){path.push_back(key);cursor=0;}
    }
    void back(){
        if(!path.empty())path.pop_back();
        cursor=0;
    }
    static std::wstring rule(const SkillNode& skill){
        switch(skill.kind){
        case SkillNode::evolve:return L"双亲在同一棵前置树上合计投入 "+std::to_wstring(skill.requiredSp)+L" SP";
        case SkillNode::combine:return L"两项前置都要点满";
        case SkillNode::pair:return L"任选两项，各自点满";
        case SkillNode::requiredPair:return skill.inputs.empty()?L"核对前置":
            L"点满「"+skill.inputs.front()+L"」，再点满其余任意一项";
        case SkillNode::random:return L"随机携带，捕获后先检查技能树";
        case SkillNode::reward:return skill.requirement.empty()?L"奖励技能，需核对获取条件":skill.requirement;
        default:return skill.owners.empty()?L"尚未收录稳定来源":L"固有技能，合成时记得选留";
        }
    }
    static Part candidates(const Book& book,const TeamStock& stock,const std::wstring& key,int need,bool combine=false,
                           uint32_t body=0,const std::array<std::wstring,3>* desired=nullptr){
        Part result;result.key=key;result.need=need;
        if(!book.hasProfile() || book.waitingForSave)return result;
        const Individual *best=nullptr,*second=nullptr;
        auto score=[&](const Individual& v){
            int paid=v.skillSp(key);
            int overlap=0;
            if(desired)for(auto& skill:*desired)if(v.hasSkill(skill))++overlap;
            return std::tuple{stock.free(v)>0,!stock.taken.contains(v.uid),!v.protectedParent(),
                              overlap,paid>=0,std::min(paid,need),v.unspentSp>=0 && v.unspentSp+paid>=need,
                              paid,v.unspentSp,v.level};
        };
        std::map<Species,int> counts;
        std::set<uint32_t> seen;
        for(auto& v:book.units)if(v.synced && v.uid && v.hasSkill(key) && seen.insert(v.uid).second){
            if(++counts[v.species]<=stock.free(v))++result.eligible;
            if(!best || score(v)>score(*best))best=&v;
        }
        // A precursor already on this build is worth showing. It is never
        // silently released as a parent or shared with another team member.
        if(body && (!best || !stock.free(*best)))if(auto v=book.findUnit(body);v && v->synced && v->hasSkill(key)){
            best=v;result.onBody=true;
        }
        if(!best)return result;
        result.first=best->uid;result.spare=best->unspentSp;
        result.claimed=stock.taken.contains(best->uid);result.protectedUnit=stock.free(*best)==0;
        result.known=best->skillSp(key)>=0;
        result.paid=std::max(0,best->skillSp(key));
        if(combine && result.usable() && result.gap() && result.known){
            // A numeric reserve may leave only one free copy. Re-evaluate
            // alternatives after picking the first parent, across all species.
            for(auto& v:book.units)if(v.uid && v.uid!=best->uid && v.skillSp(key)>0 &&
                stock.free(v)>int(v.species==best->species) && (!second || score(v)>score(*second)))second=&v;
        }
        if(second){
            result.paid+=second->skillSp(key);result.other=second->uid;
            result.spare=result.spare<0 || second->unspentSp<0?-1:result.spare+second->unspentSp;
            if(result.spare>=0)result.split=ParentPoints(best->unspentSp,second->unspentSp).spend(result.gap(),3);
        }
        return result;
    }
    static Part carriers(const Book& book,const TeamStock::Taken& taken,const std::wstring& key,int need,bool combine=false){
        return candidates(book,TeamStock(book,taken),key,need,combine);
    }
    void refresh(const Book& book,const Profiles& art,const std::map<uint32_t,Species>& taken,int target,uint32_t body=0){
        if(!active())return;
        const auto& ctx=art.skillCtx.talents;
        if(!ctx.contains(path.back())){path.clear();return;}
        page={};page.key=path.back();
        auto& skill=ctx.at(page.key);
        page.rule=rule(skill);
        if(path.size()>1){
            const auto& parent=ctx.at(path[path.size()-2]);
            target=parent.requiredSp?parent.requiredSp:skill.maxSp;
        }
        const TeamStock stock(book,taken);
        page.current=candidates(book,stock,page.key,target,path.size()>1 && ctx.at(path[path.size()-2]).kind==SkillNode::evolve,body);
        for(auto& in:skill.inputs)if(ctx.contains(in)){
            int need=skill.requiredSp?skill.requiredSp:ctx.at(in).maxSp;
            page.inputs.push_back(candidates(book,stock,in,need,skill.kind==SkillNode::evolve,body));
        }
        for(auto id:skill.owners)if(book.entries.contains(id))page.owners.push_back(id);
        if(page.inputs.empty()){
            // Wild parents with known locations are more actionable than a
            // remote synthesis-only species that happens to come first.
            std::stable_partition(page.owners.begin(),page.owners.end(),[&](auto id){return !book.entries.at(id).locations.empty();});
        }else{
            auto cost=[](const Part& a){return std::tuple{!a.usable(),!a.known,a.gap()};};
            for(int i=0;i<int(page.inputs.size());++i){
                if(page.inputs[i].enough())continue;
                if(page.preferred<0 || cost(page.inputs[i])<cost(page.inputs[page.preferred]))page.preferred=i;
                if(!i && skill.kind==SkillNode::requiredPair)break;
            }
            int done=int(std::count_if(page.inputs.begin(),page.inputs.end(),[](auto& p){return p.enough();}));
            if(skill.optionalPair() && done>=2 && (skill.kind!=SkillNode::requiredPair || page.inputs.front().enough()))
                page.preferred=-1;
        }
        cursor=std::clamp(cursor,0,std::max(0,count()-1));
    }
    int count()const{return int(page.inputs.empty()?page.owners.size():page.inputs.size());}
    static std::wstring describe(const Book& book,const Part& p){
        auto v=book.findUnit(p.first);
        if(!v || !p.first)return L"未找到已确认的携带者";
        auto text=book.name(v->species)+L" #"+std::to_wstring(p.first);
        if(p.onBody)return L"底板 #"+std::to_wstring(p.first)+(p.known?L" · 已投 "+std::to_wstring(p.paid)+L" SP":L" · 点数待核对")+
            (v->protectedParent()?L" · 保护中":L" · 已为目标队保留");
        if(p.claimed)return text+L" · 目标队已占用";
        if(p.protectedUnit)return text+(v->locked()?L" · 已保留":v->needsConsent()?L" · 主力保护":L" · 已保留或另有用途");
        if(!p.known)return text+L" · SP 待核对";
        if(p.other)text+=L" + #"+std::to_wstring(p.other)+L" 合计";
        return text+L" · "+std::to_wstring(p.paid)+L" SP";
    }
    static std::wstring action(const Part& p){
        if(p.onBody)return L"底板已有前置";
        if(!p.usable())return p.first?L"另找来源":L"查看来源";
        if(!p.known)return L"先核对点数";
        if(p.enough())return L"点数已够";
        if(p.spare<0)return L"差 "+std::to_wstring(p.gap())+L" SP";
        if(p.spare>=p.gap())return L"可投 "+std::to_wstring(p.gap())+L" SP";
        return L"还需攒 "+std::to_wstring(p.gap()-p.spare)+L" SP";
    }
    static std::wstring splitHint(const Part& p){
        if(!p.other || p.spare<0 || !p.gap())return {};
        std::wstring line;
        for(int side=0;side<2;++side){
            if(!p.split.add(side))continue;
            if(!line.empty())line+=L"    ";
            line+=L"#"+std::to_wstring(side?p.other:p.first);
            if(p.split.used[side])line+=L" 现投 "+std::to_wstring(p.split.used[side]);
            if(p.split.earn[side])line+=L" 再攒 "+std::to_wstring(p.split.earn[side]);
        }
        return line+L" SP";
    }
};
}
