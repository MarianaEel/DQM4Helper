#pragma once
#include "team_build.hpp"

namespace hud {
// Inspect what a synced party can do now. A candidate changes one monster's SP
// or brings one member in. No synthesis, consumption or game-side mutations.
struct TeamTactics {
    enum Role { healing,groupHeal,recovery,sweep,hit,boost,count };
    static constexpr const wchar_t* labels[]={L"单人掉血",L"全队掉血",L"治疗先倒",L"清一群怪",L"集火首领",L"给队友加攻"};
    static constexpr const wchar_t* roles[]={L"治疗",L"群疗",L"救场",L"群攻",L"单攻",L"加攻"};
    static constexpr const wchar_t* rules[]={L"需要能立即为队友回复 HP 的招式。",L"需要当回合生效的全体回复。持续回复和随机治疗不计入。",
        L"移除主治疗后，其他队员还得会治疗或即时复活。",L"需要覆盖敌方全体的主动攻击。",
        L"需要能指定敌方单体的主动攻击。",L"需要能对队友使用的攻击力增益。"};
    static constexpr int bit(int i){return 1<<i;}
    struct Kit {
        uint32_t id=0;
        int size=0,mask=0;
        std::array<std::wstring,count> names;
    };
    struct Option {
        uint32_t id=0;
        Species species=0;
        std::wstring tree,move;
        int goal=0,due=0,earn=0,after=0,removed=0,cells=0,source=0;
        bool unknown=false;
        std::vector<uint32_t> lineup;
        bool later()const{return earn>0 || unknown;}
    };
    std::vector<Kit> main;
    std::map<uint32_t,Species> locks;
    std::vector<Option> choices;
    int topic=-1,selected=0,before=0,healer=-1,cells=0;
    bool incomplete=false;
    bool isCovered(int role)const{return (before&bit(role))!=0;}
    const Option* active()const{return unsigned(selected)<choices.size()?&choices[selected]:nullptr;}
    static int roleMask(const Profiles::Ability& a,const std::wstring& name){
        if(a.cost==L"全部 MP" || a.tags.contains(L"被动") || a.tags.contains(L"下回合"))return 0;
        const bool ally=a.target==L"我方单体" || a.target==L"我方全体";
        int mask=0;
        if(ally && a.tags.contains(L"回血"))mask|=bit(healing)|(a.target==L"我方全体"?bit(groupHeal):0);
        if(ally && name!=L"里扎奥拉尔" && a.tags.contains(L"复活"))mask|=bit(recovery);
        if(a.tags.contains(L"攻击") && a.target==L"敌方全体")mask|=bit(sweep);
        if(a.tags.contains(L"攻击") && a.target==L"敌方单体")mask|=bit(hit);
        if(ally && a.tags.contains(L"加攻"))mask|=bit(boost);
        return mask;
    }
    static Kit scan(const Individual& v,const Profiles& art){
        Kit kit;kit.id=v.uid;kit.size=v.size;
        for(auto& tree:v.skills)if(art.talentInfo.contains(tree.name)){
            for(auto& step:art.talentInfo.at(tree.name).steps){
                if(step.sp>tree.sp || !art.abilities.contains(step.effect))continue;
                int flags=roleMask(art.abilities.at(step.effect),step.effect);
                kit.mask|=flags;
                for(int j=0;j<count;++j)if(flags&bit(j))kit.names[j]=step.effect;
            }
        }
        return kit;
    }
    static std::wstring describe(int mask){
        std::wstring list;
        for(int i=0;i<count;++i)if(mask&bit(i)){
            if(i==healing && (mask&bit(groupHeal)))continue;
            if(!list.empty())list+=L"、";
            list+=roles[i];
        }
        return list.empty()?L"暂无确认":list;
    }
    static int coverage(const std::array<int,4>& kits,int n,int* leader=nullptr){
        int mask=0,best=-1;
        for(int i=0;i<n;++i){
            mask|=kits[i];
            if((kits[i]&bit(healing)) && (best<0 || (!(kits[best]&bit(groupHeal)) && (kits[i]&bit(groupHeal)))))best=i;
        }
        mask&=~bit(recovery);
        if(best>=0)for(int i=0;i<n;++i)
            if(i!=best && (kits[i]&(bit(healing)|bit(recovery))))mask|=bit(recovery);
        if(leader)*leader=best;
        return mask;
    }
    void refresh(const Book& b,const Profiles& art){
        main.clear();choices.clear();cells=before=selected=0;healer=-1;incomplete=false;
        std::array<int,4> base{};
        std::set<uint32_t> seen;
        for(auto& v:b.units)if(v.party==1 && v.synced){
            if(!v.uid || !seen.insert(v.uid).second || v.size<1 || v.size>2 || cells+v.size>4){incomplete=true;continue;}
            if(v.skills.empty() || std::any_of(v.skills.begin(),v.skills.end(),[](auto& skill){return skill.sp<0;}))incomplete=true;
            main.push_back(scan(v,art));cells+=v.size;
            base[main.size()-1]=main.back().mask;
        }
        std::erase_if(locks,[&](const auto& pair){
            auto unit=b.findUnit(pair.first);
            return !unit || unit->species!=pair.second || !unit->synced || unit->party!=1;
        });
        before=coverage(base,int(main.size()),&healer);
        if(unsigned(topic)>=count){
            topic=groupHeal;
            for(int i:{healing,groupHeal,recovery,sweep,hit,boost})if(!isCovered(i)){topic=i;break;}
        }
        if(main.empty() || !b.hasProfile() || b.waitingForSave || isCovered(topic) || (topic==recovery && healer<0))return;
        int locked=0;
        for(int i=0;i<int(main.size());++i)if(locks.contains(main[i].id))locked|=bit(i);
        auto score=[&](const Option& o){
            int losses=before&~o.after;
            int changed=0;
            for(int i=0;i<int(main.size());++i)changed+=bool(o.removed&bit(i));
            return std::tuple{o.later(),bool(losses),o.unknown,o.earn,o.source==1?0:1,4-o.cells,
                              changed,o.due,o.source,o.removed,o.id};
        };
        for(auto& v:b.units){
            if(!v.synced || !v.uid || !b.entries.contains(v.species) || v.size<1 || v.size>2 || !v.party)continue;
            if(v.party==1 && std::none_of(main.begin(),main.end(),[&](auto& k){return k.id==v.uid;}))continue;
            const bool incoming=v.party!=1;
            const auto kit=scan(v,art);
            const int relevant=topic==recovery?bit(healing)|bit(recovery):bit(topic);
            std::optional<Option> best;
            auto consider=[&](int mask,const std::wstring& tree,const std::wstring& move,int goal,int due){
                if(!(mask&relevant))return;
                for(int out=0;out<(incoming?bit(int(main.size())):1);++out){
                    if(out&locked)continue;
                    std::array<int,4> kits{};
                    int n=0,used=0,removed=0;
                    for(int i=0;i<int(main.size());++i){
                        if(out&bit(i)){++removed;continue;}
                        used+=main[i].size;
                        kits[n++]=main[i].id==v.uid?mask:main[i].mask;
                    }
                    if(removed>2 || used+(incoming?v.size:0)>4)continue;
                    if(incoming){used+=v.size;kits[n++]=mask;}
                    int after=coverage(kits,n);
                    if(!(after&bit(topic)) || (isCovered(healing) && !(after&bit(healing))))continue;
                    Option o;
                    o.id=v.uid;o.species=v.species;o.source=v.party;o.removed=out;o.cells=used;o.after=after;
                    o.goal=goal;o.due=due;o.unknown=due>0 && v.unspentSp<0;o.earn=std::max(0,due-std::max(0,v.unspentSp));
                    if(best && score(o)>=score(*best))continue;
                    o.tree=tree;o.move=move;
                    for(int j=0;j<int(main.size());++j)if(!(out&bit(j)))o.lineup.push_back(main[j].id);
                    if(incoming)o.lineup.push_back(v.uid);
                    best=std::move(o);
                }
            };
            if(incoming && (kit.mask&relevant)){
                int key=topic==recovery && !(kit.mask&bit(recovery))?healing:topic;
                consider(kit.mask,{},kit.names[key],0,0);
            }
            for(auto& tree:v.skills)if(tree.sp>=0 && art.talentInfo.contains(tree.name)){
                int mask=kit.mask;
                for(auto& step:art.talentInfo.at(tree.name).steps)if(step.sp>tree.sp && art.abilities.contains(step.effect)){
                    int gained=roleMask(art.abilities.at(step.effect),step.effect);
                    if(!(gained&~mask))continue;
                    mask|=gained;
                    if(gained&relevant)consider(mask,tree.name,step.effect,step.sp,step.sp-tree.sp);
                }
            }
            if(best)choices.push_back(std::move(*best));
        }
        std::stable_sort(choices.begin(),choices.end(),[&](auto& l,auto& r){return score(l)<score(r);});
    }
    // Match existing bodies to the planned roles. Keep all desired skill trees.
    // Prefer an exact match, then a known role, then investment in the desired trees.
    std::optional<TeamBuild> withBodies(const TeamBuild& base,const Book& b,const Profiles& art,bool proposed)const{
        std::vector<uint32_t> ids;
        if(proposed && active())ids=active()->lineup;
        else for(auto& k:main)ids.push_back(k.id);
        if(ids.empty() || ids.size()>4)return {};
        std::array<int,4> permutation{0,1,2,3};
        int best=-1;
        std::optional<TeamBuild> result;
        do{
            TeamBuild next=base;
            int score=0,points=0;
            for(int j=0;j<int(ids.size());++j){
                auto v=b.findUnit(ids[j]);
                if(!v || !v->synced || v->size<1 || v->size>2)return {};
                int i=permutation[j];auto& slot=next.slots[i];
                if(slot.species==v->species)score+=1000;
                if(art.abilities.contains(slot.move)){
                    auto wanted=roleMask(art.abilities.at(slot.move),slot.move);
                    if(wanted&scan(*v,art).mask)score+=70;
                }
                for(auto& key:slot.trees)if(v->hasSkill(key))score+=30;
                slot.species=v->species;slot.size=v->size;points+=v->size;
            }
            if(!next.valid(b,art))continue;
            bool fits=true;
            for(int j=0;j<int(ids.size());++j)if(!next.starts(permutation[j]))fits=false;
            if(!fits || (points==4 && next.front()!=int(ids.size())))continue;
            if(score>best){best=score;result=std::move(next);}
        }while(std::next_permutation(permutation.begin(),permutation.end()));
        return result;
    }
};
}
