#pragma once
#include "bestiary.hpp"
#include "hunting.hpp"
#include <string_view>
#include <tuple>

namespace hud {
// Each row is an independent alternative. Never spend the same SP across rows.
struct RoleAdvice {
    const wchar_t* role;
    const Individual* unit=nullptr;
    std::wstring skill, move;
    int threshold=0, invest=0;
    bool covered=false;
    int missing()const{return invest?std::max(0,invest-unit->unspentSp):0;}
    auto priority()const{
        return std::tuple{!covered,invest>0,missing(),unit->party!=1,invest,
                          -unit->level,unit->uid,threshold,move};
    }
};

inline auto ranchAdvice(const RanchProfile& ranch,const Profiles& art){
    std::array<RoleAdvice,4> rows{};
    rows[0].role=L"队友治疗";rows[1].role=L"群体清场";
    rows[2].role=L"复活";rows[3].role=L"单体攻击";
    if(ranch.waitingForSave || !ranch.hasProfile())return rows;
    for(const auto& u:ranch.units){
        if(!u.synced || !u.uid)continue;
        for(const auto& skill:u.skills){
            auto tree=art.talentInfo.find(skill.name);
            if(skill.sp<0 || tree==art.talentInfo.end())continue;
            for(const auto& step:tree->second.steps){
                auto move=art.abilities.find(step.effect);
                if(move==art.abilities.end())continue;
                const auto& a=move->second;
                if(a.tags.contains(L"被动") || a.tags.contains(L"下回合") || a.cost==L"全部 MP")continue;
                size_t role;
                if(a.tags.contains(L"回血") && (a.target==L"我方单体" || a.target==L"我方全体"))role=0;
                else if(a.tags.contains(L"攻击") && a.target==L"敌方全体")role=1;
                else if(a.tags.contains(L"复活"))role=2;
                else if(a.tags.contains(L"攻击") && a.target==L"敌方单体")role=3;
                else continue;
                int invest=std::max(0,step.sp-skill.sp);
                if(invest && u.unspentSp<0)continue;
                auto& best=rows[role];
                RoleAdvice pick{best.role,&u,skill.name,step.effect,step.sp,invest,u.party==1 && !invest};
                if(!best.unit || pick.priority()<best.priority())best=std::move(pick);
            }
        }
    }
    return rows;
}
}

namespace hud {
// Match a stat investment to the action we actually intend to use. An element,
// a target count and the presence of other spells in a tree do not imply scaling.
struct MoveFit {
    enum class Stat { neutral, wisdom, attack, mp, agility };
    static Stat scaling(const Profiles::Ability& a){
        if(a.kind==L"吐息" || a.description.find(L"等级越高")!=std::wstring::npos ||
           a.description.find(L"固定伤害")!=std::wstring::npos)return Stat::neutral;
        if(a.description.find(L"MP 越多")!=std::wstring::npos)return Stat::mp;
        if(a.description.find(L"敏捷越高")!=std::wstring::npos)return Stat::agility;
        if(a.kind==L"咒文" && (a.tags.contains(L"攻击") ||
              a.description.find(L"智力越高")!=std::wstring::npos))return Stat::wisdom;
        if((a.kind==L"斩击" || a.kind==L"打击") && a.tags.contains(L"攻击"))return Stat::attack;
        return Stat::neutral;
    }
    static Stat investment(std::wstring_view tree,std::wstring_view node={}){
        if(tree.starts_with(L"智力提升") || node.starts_with(L"智力+"))return Stat::wisdom;
        if(tree.starts_with(L"攻击力提升") || node.starts_with(L"攻击力+"))return Stat::attack;
        return Stat::neutral;
    }
    static bool accepts(Stat primary,std::wstring_view tree,std::wstring_view node={}){
        const auto stat=investment(tree,node);
        return stat==Stat::neutral || stat==primary;
    }
    // Heuristic weights for the lineup comparison, not damage multipliers.
    // The training checklist uses this same test for the Lv.20 unlock.
    static int traitBenefit(const Profiles::Ability& a,const std::wstring& trait){
        if(trait==L"2次行动")return 26;
        if(trait==L"2~3次行动")return 30;
        if(trait==L"1~2次行动" || trait==L"1~3次行动")return 10;
        if(trait==L"恢复秘诀" && a.tags.contains(L"回血"))return 30;
        if(trait.starts_with(L"会心率提升") && scaling(a)==Stat::attack)return 12;
        for(auto end:{L"之秘诀",L"之破防大",L"秘诀",L"破防大"})if(trait.ends_with(end)){
            auto element=trait.substr(0,trait.size()-wcslen(end));
            if(element==L"黑暗")element=L"暗";
            if(!element.empty() && a.description.find(element+L"属性")!=std::wstring::npos)
                return trait.ends_with(L"秘诀")?32:23;
            break;
        }
        return 0;
    }
    // A manually edited or previously pinned build has no declared primary move.
    // Explain only its known group attacks, without assuming a player's intended role.
    static std::wstring groupHint(const Profiles& art,const std::vector<std::wstring>& trees){
        bool wisdom=false,attack=false;
        for(const auto& tree:trees){
            wisdom|=investment(tree)==Stat::wisdom;
            attack|=investment(tree)==Stat::attack;
        }
        if(!wisdom && !attack)return {};
        std::wstring singleWisdom,singleAttack,example;
        for(const auto& tree:trees){
            auto t=art.talentInfo.find(tree);
            if(t==art.talentInfo.end())continue;
            for(const auto& step:t->second.steps){
                auto it=art.abilities.find(step.effect);
                if(it==art.abilities.end())continue;
                const auto& a=it->second;
                if(!a.tags.contains(L"攻击") || a.tags.contains(L"被动") ||
                   a.tags.contains(L"下回合") || a.cost==L"全部 MP")continue;
                const auto scale=scaling(a);
                if(a.target==L"敌方全体"){
                    if(example.empty())example=step.effect;
                    if(scale==Stat::wisdom)wisdom=false;
                    if(scale==Stat::attack)attack=false;
                }else if(a.target==L"敌方单体"){
                    if(scale==Stat::wisdom && singleWisdom.empty())singleWisdom=step.effect;
                    if(scale==Stat::attack && singleAttack.empty())singleAttack=step.effect;
                }
            }
        }
        if(example.empty() || (!wisdom && !attack))return {};
        const std::wstring stat=wisdom && attack?L"智力和攻击力":wisdom?L"智力":L"攻击力";
        const auto& single=wisdom?singleWisdom:singleAttack;
        if(!(wisdom && attack) && !single.empty())
            return stat+L"能增强单体「"+single+L"」，不能提高这套配招的群攻伤害。";
        return stat+L"不能提高「"+example+L"」等群攻的伤害。";
    }
};

struct BuildMove {
    std::wstring tree,move,trait;
    int goal=0,need=0,role=0,value=0;
};
struct RanchBuild {
    Species target=0,mid=0;
    std::vector<Individual> stock;
    std::vector<BuildMove> moves;
    int strength=0,score=0,sp=0,levels=0;
    std::wstring carry;
    std::map<Species,std::wstring> spots;
    bool estimated=false;
    int materialCost=0;
    int catches()const{return int(std::count_if(stock.begin(),stock.end(),[](auto& u){return !u.uid;}));}
    std::map<Species,int> hunt()const{
        std::map<Species,int> n;
        for(auto& u:stock)if(!u.uid)++n[u.species];
        return n;
    }
    int depth()const{return int(stock.size())-1;}
    int role()const{return moves.front().role;}
    int gap()const{return depth()?0:std::max(0,sp-stock.front().unspentSp);}
    const wchar_t* stage()const{
        if(!depth() && catches())return L"捕获后培养";
        if(depth())return mid?L"两次配种":L"一次配种";
        return !sp?L"已经成型":gap()?L"继续练级":L"现在加点";
    }
    static constexpr const wchar_t* roles[]={L"推图续航",L"群攻清场",L"单体输出",L"复活救场",L"辅助控场",L"能力强化"};
};

// Score actual teachable nodes. Caps are a small tie-breaker, never current stats.
inline BuildMove rateMove(const Profiles::Stats& st,const Profiles::Ability& a,
                         const Profiles::Milestone& step,const LearnedSkill& skill,bool large,int level=Profiles::matureLevel){
    auto has=[&](const wchar_t* t){return a.tags.contains(t);};
    if(has(L"被动") || has(L"下回合") || a.cost==L"全部 MP")return {};
    int role=-1,quality=0;
    if(has(L"回血") && (a.target==L"我方单体" || a.target==L"我方全体")){
        role=0;quality=a.target==L"我方全体"?35:16;
    }else if(has(L"攻击") && (a.target==L"敌方全体" || a.target==L"敌方单体")){
        role=a.target==L"敌方全体"?1:2;
        quality=role==1?20:10;
        if(has(L"降防") || has(L"控制") || has(L"弱化"))quality+=6;
    }else if(has(L"复活")){role=3;quality=15;}
    else if(has(L"强化") || has(L"弱化") || has(L"控制")){role=4;quality=7;}
    else return {};
    const auto& desc=a.description;
    auto mentions=[&](const std::wstring& word){return desc.find(word)!=std::wstring::npos;};
    quality+=mentions(L"威力极大")?16:mentions(L"威力特大")?14:mentions(L"威力大")?12:mentions(L"威力中")?7:0;
    const auto scaling=MoveFit::scaling(a);
    const bool magic=scaling==MoveFit::Stat::wisdom,physical=scaling==MoveFit::Stat::attack;
    // Initiative is the neutral tiebreaker. It is not a multiplier for breath damage.
    quality+=st.cap[magic?5:physical?2:scaling==MoveFit::Stat::mp?1:4]/90;
    if(a.fixedMp()<=5)quality+=4;
    std::wstring synergy;
    for(int j=0;j<(large?6:3);++j){
        const auto& t=st.traits[j];
        if(t.empty() || !Profiles::unlocked(j,level))continue;
        if((role==0 && t==L"恢复秘诀") ||
           (physical && (t.starts_with(L"会心率提升") || t==L"突发巴依奇尔托")) ||
           (magic && t==L"突发因忒")){
            synergy=t;break;
        }
        if(role!=1 && role!=2)continue;
        for(auto end:{L"之秘诀",L"秘诀",L"之破防大",L"破防大"}){
            if(!t.ends_with(end))continue;
            auto element=t.substr(0,t.size()-wcslen(end));
            if(element==L"黑暗")element=L"暗";
            if(!element.empty() && mentions(element+L"属性")){synergy=t;break;}
        }
        if(!synergy.empty())break;
    }
    if(!synergy.empty())quality+=17;
    return {skill.name,step.effect,synergy,step.sp,std::max(0,step.sp-skill.sp),role,quality};
}

struct BuildAdvisor {
    // Keep individual choices for the party search, independent of the three display cards.
    std::vector<RanchBuild> partyPool;
    std::map<std::pair<Species,int>,int> bredBest;
    uint64_t generation=0;
    HuntAccess access;
    std::array<std::vector<RanchBuild>,5> lists; // mixed, direct, one step, two steps, hunt
    std::array<int,3> mainPower{};
    std::array<int,3> mainGap{};
    std::vector<Individual> snapshot;
    std::map<Species,int> reserves;
    uint64_t save=0;
    int slot=0,filter=0,index=0;
    bool initialized=false,changed=false;
    std::optional<RanchBuild> locked;
    const RanchBuild* current()const{
        if(locked)return &*locked;
        const auto& list=lists[filter];
        return index<int(list.size())?&list[index]:nullptr;
    }
    void lock(){
        if(locked){locked.reset();changed=false;}
        else if(auto pick=current())locked=*pick;
    }
    void update(const Book& book,const Profiles& art,bool offline,const HuntAccess& hunt={}){
        if(!book.hasProfile() || book.waitingForSave || (!offline && !book.liveRanch)){
            *this={};return;
        }
        if(save!=book.autoSaveHash || slot!=book.activeSlot)*this={};
        if(initialized && snapshot==book.units && reserves==book.reserves && access==hunt)return;
        access=hunt;
        save=book.autoSaveHash;slot=book.activeSlot;initialized=true;
        snapshot=book.units;reserves=book.reserves;
        ++generation;partyPool.clear();bredBest.clear();
        nodeCache.clear();
        for(auto& list:lists)list.clear();
        mainPower={};mainGap.fill(INT_MAX);index=0;
        std::map<Species,std::vector<const Individual*>> pools;
        std::map<Species,int> counts;
        std::set<uint32_t> seen;
        std::vector<RanchBuild> direct;
        for(const auto& u:snapshot){
            if(!u.uid || !u.synced || !book.entries.contains(u.species) || !seen.insert(u.uid).second)continue;
            ++counts[u.species];
            if(!u.protectedParent() && u.party && u.level>0)pools[u.species].push_back(&u);
            auto b=evaluate(art,u.species,0,{&u});
            if(u.size==1 || u.size==2){
                if(!b.moves.empty() && !b.gap())partyPool.push_back(b);
                else{
                    auto now=evaluate(art,u.species,0,{&u},true);
                    if(!now.moves.empty())partyPool.push_back(std::move(now));
                }
            }
            if(b.moves.empty())continue;
            direct.push_back(std::move(b));
        }
        for(auto& b:direct)offer(book,std::move(b));
        // A quota covers both explicit UID reserves and species reservations.
        std::map<std::string,std::vector<const Individual*>> families;
        for(auto& [id,pool]:pools){
            std::sort(pool.begin(),pool.end(),[](auto x,auto y){
                return std::tuple{x->party,-x->level,x->uid}<std::tuple{y->party,-y->level,y->uid};
            });
            int quota=std::max(0,counts[id]-book.reserve(id));
            if(int(pool.size())>quota)pool.resize(quota);
            if(pool.size()>4)pool.resize(4);
            for(auto u:pool)families[book.entries.at(id).family].push_back(u);
        }
        // UID zero is reserved for a prospective catch. It never enters the real ranch.
        std::vector<Individual> wild;
        wild.reserve(2*access.places.size());
        for(const auto& [id,place]:access.places){
            if(!access.limit || !book.entries.contains(id) || !art.innateSkill.contains(id))continue;
            int extra=std::max(0,book.reserve(id)-counts[id]);
            for(int i=0;i<std::min(2,access.limit);++i){
                auto& u=wild.emplace_back();u.species=id;
                u.skills={{art.innateSkill.at(id),0}};
                if(!i && !counts[id]){
                    auto b=evaluate(art,id,0,{&u});
                    if(!b.moves.empty())offer(book,std::move(b));
                }
                if(extra || !access.breeding || int(pools[id].size())>=2)continue;
                pools[id].push_back(&u);
                families[book.entries.at(id).family].push_back(&u);
            }
        }
        auto justified=[&](std::initializer_list<const Individual*> stock){
            int n=0;
            for(auto u:stock)if(!u->uid){
                if(++n>access.limit)return false;
                for(auto existing:pools.at(u->species))
                    if(existing->uid && std::find(stock.begin(),stock.end(),existing)==stock.end())return false;
            }
            return true;
        };
        if(access.breeding){
            for(auto& [family,pool]:families){
                std::sort(pool.begin(),pool.end(),[&](auto x,auto y){
                    auto rank=[&](auto u){return std::tuple{book.materialPenalty(u->species,u->uid!=0),-u->level,u->party,u->uid};};
                    return rank(x)<rank(y);
                });
                if(pool.size()>8)pool.resize(8);
            }
            struct Pair {const Individual *a,*b;};
            std::map<Species,std::vector<Pair>> first;
            // Only explicit pairs and fixed + family. Pure family outcomes depend on plus/rank.
            for(const auto& [id,e]:book.entries)for(const auto& r:e.recipes){
                if(!supported(r))continue;
                for(auto a:pools[r.parents[0]])for(auto b:r.parents.size()==2?pools[r.parents[1]]:families[r.b]){
                    if(a==b || (!a->uid && !b->uid && access.limit<2))continue;
                    auto& ways=first[id];
                    if(ways.size()<8)ways.push_back({a,b});
                    if(justified({a,b}))offer(book,evaluate(art,id,0,{a,b}));
                }
            }
            for(const auto& [id,e]:book.entries)for(const auto& r:e.recipes){
                if(!supported(r))continue;
                auto extend=[&](Species mid,const std::vector<const Individual*>& others){
                    auto it=first.find(mid);
                    if(mid==id || it==first.end())return;
                    for(auto [a,b]:it->second)for(auto c:others){
                        if(c!=a && c!=b && justified({a,b,c}))offer(book,evaluate(art,id,mid,{a,b,c}));
                    }
                };
                if(r.parents.size()==2){
                    extend(r.parents[0],pools[r.parents[1]]);
                    if(r.parents[0]!=r.parents[1])extend(r.parents[1],pools[r.parents[0]]);
                }else{
                    extend(r.parents[0],families[r.b]);
                    if(!pools[r.parents[0]].empty())for(const auto& [mid,ways]:first)
                        if(book.entries.at(mid).family==r.b)extend(mid,pools[r.parents[0]]);
                }
            }
        }
        // Keep the quickest build, then prefer a different unmet role where possible.
        auto add=[&](int d){
            const RanchBuild* best=nullptr;int value=INT_MIN;
            for(const auto& b:lists[d]){
                bool duplicate=false,overlap=false,shared=false;
                for(const auto& pick:lists[0]){
                    duplicate|=pick.target==b.target;
                    overlap|=pick.role()==b.role();
                    for(auto& u:b.stock)for(auto& other:pick.stock)shared|=other.uid==u.uid;
                }
                if(duplicate)continue;
                int adjusted=b.score-(overlap?22:0)-(shared?12:0);
                if(adjusted>value){value=adjusted;best=&b;}
            }
            if(best)lists[0].push_back(*best);
        };
        for(int d=1;d<=3;++d)add(d);
        if(lists[0].size()<3)add(4);
        for(int i=0;i<2;++i)for(int d=1;d<=3 && lists[0].size()<3;++d)add(d);
        if(locked){
            changed=true;
            for(const auto& b:lists[locked->catches()?4:locked->depth()+1])
                if(b.target==locked->target && b.mid==locked->mid && b.stock==locked->stock && b.spots==locked->spots)changed=false;
        }
    }
private:
    // Recipes are iterated by child. All prospective parents offering a tree
    // share its zero-SP options for that child. Keep only the current child.
    Species cacheTarget=0;
    std::map<std::wstring,std::vector<BuildMove>> nodeCache;
    static bool supported(const Recipe& r){
        return r.condition.empty() && (r.parents.size()==2 || (r.parents.size()==1 && !r.b.empty()));
    }
    void offer(const Book& book,RanchBuild b){
        if(b.moves.empty())return;
        int catches=b.catches();
        if(catches>access.limit)return;
        for(auto& u:b.stock){
            if(!u.uid)b.spots[u.species]=access.places.at(u.species);
            if(b.depth() || !u.uid)b.materialCost+=book.materialPenalty(u.species,u.uid!=0);
        }
        b.estimated=catches && access.estimated;
        b.score=b.strength+(mainPower[b.role()]?0:14)-(catches?5*catches:std::min(30,b.gap()))-b.levels-b.materialCost;
        if((b.depth() || catches) && std::all_of(b.stock.begin(),b.stock.end(),[](const auto& u){return !u.uid || u.size==1;})){
            auto key=std::pair{b.target,b.depth()+3*catches};
            auto [it,added]=bredBest.try_emplace(key,int(partyPool.size()));
            if(added)partyPool.push_back(b);
            else if(partyPool[it->second].score<b.score)partyPool[it->second]=b;
        }
        auto cmp=[](const auto& a,const auto& c){
            if(a.score!=c.score)return a.score>c.score;
            if(a.sp!=c.sp)return a.sp<c.sp;
            if(a.target!=c.target)return a.target<c.target;
            return a.stock.front().uid<c.stock.front().uid;
        };
        auto insert=[&](auto& list){
        auto it=std::find_if(list.begin(),list.end(),[&](const auto& item){return item.target==b.target;});
        if(it!=list.end()){
            if(!cmp(b,*it))return;
            list.erase(it);
        }
        list.insert(std::lower_bound(list.begin(),list.end(),b,cmp),b);
        if(list.size()>3)list.pop_back();
        };
        if(catches)insert(lists[4]);
        if(b.depth() || !catches)insert(lists[b.depth()+1]);
    }
    RanchBuild evaluate(const Profiles& art,Species id,Species mid,std::initializer_list<const Individual*> stock,bool immediate=false){
        RanchBuild b;b.target=id;b.mid=mid;
        auto stats=art.profiles.find(id);
        if(stats==art.profiles.end())return {};
        const bool bred=stock.size()>1;
        std::map<std::wstring,int> trees;
        for(auto u:stock){
            for(const auto& s:u->skills)if(s.sp>=0)trees[s.name]=bred?0:s.sp;
            if(bred)b.levels+=!u->uid?4:std::max(0,10-u->level)+(u->party==2?5:0);
        }
        if(bred)for(auto species:{id,mid})if(art.innateSkill.contains(species))trees[art.innateSkill.at(species)]=0;
        if(cacheTarget!=id || !bred){nodeCache.clear();cacheTarget=id;}
        std::vector<const BuildMove*> options;
        options.reserve(48);
        const auto& unit=**stock.begin();
        for(const auto& [name,sp]:trees){
            auto tree=art.talentInfo.find(name);
            if(tree==art.talentInfo.end())continue;
            auto [entry,fresh]=nodeCache.try_emplace(name);
            auto& nodes=entry->second;
            if(fresh)for(const auto& node:tree->second.steps){
                if(immediate && node.sp>sp+std::max(0,unit.unspentSp))continue;
                auto a=art.abilities.find(node.effect);
                if(a==art.abilities.end()){
                    if(node.effect.starts_with(L"最大HP+") || node.effect.starts_with(L"最大MP+") ||
                       node.effect.starts_with(L"攻击力+") || node.effect.starts_with(L"智力+") ||
                       node.effect.starts_with(L"敏捷+") || node.effect.starts_with(L"防御力+"))
                        nodes.push_back({name,node.effect,{},node.sp,std::max(0,node.sp-sp),5,3});
                    continue;
                }
                // Planned offspring and catches use the mature profile. Only credit
                // an existing monster for traits it has already unlocked.
                auto m=rateMove(stats->second,a->second,node,{name,sp},!bred && unit.size==2,
                                bred || !unit.uid?Profiles::matureLevel:unit.level);
                if(!bred && unit.party==1 && m.value && m.role<3){
                    if(!m.need)mainPower[m.role]=std::max(mainPower[m.role],m.value);
                    if(unit.unspentSp>=0)mainGap[m.role]=std::min(mainGap[m.role],std::max(0,m.need-unit.unspentSp));
                }
                if(m.value && (bred || !unit.uid || !m.need || unit.unspentSp>=0))nodes.push_back(std::move(m));
            }
            for(const auto& move:nodes)options.push_back(&move);
        }
        if(!bred)cacheTarget=0;
        const auto native=art.innateSkill.find(id);
        auto groupBreath=[&](const BuildMove& m){
            return m.role==1 && art.abilities.at(m.move).kind==L"吐息";
        };
        const bool favorBreath=stats->second.cap[5]<stats->second.cap[2] && native!=art.innateSkill.end() &&
            std::any_of(options.begin(),options.end(),[&](auto m){return m->tree==native->second && groupBreath(*m);});
        auto utility=[&](const BuildMove& m){
            const int shortage=bred || !unit.uid?m.need:std::max(0,m.need-unit.unspentSp);
            const bool breath=favorBreath && groupBreath(m);
            return m.value+(breath?12:0)-std::min(32,shortage/2)-m.goal/12-(m.role==5?m.goal/5:0)
                -(!bred && unit.uid && m.need && shortage>0?14:0);
        };
        std::stable_sort(options.begin(),options.end(),[&](auto x,auto y){return utility(*x)>utility(*y);});
        auto core=std::find_if(options.begin(),options.end(),[&](auto m){return m->role<(immediate?5:3);});
        if(core==options.end())return {};
        b.moves.push_back(**core);b.sp=(*core)->need;b.strength=(*core)->value;
        const auto primary=MoveFit::scaling(art.abilities.at((*core)->move));
        for(auto option:options){
            const auto& m=*option;
            if(b.moves.size()==3)break;
            if(!MoveFit::accepts(primary,m.tree,m.move))continue;
            if(m.need>30 || (!bred && unit.uid && unit.unspentSp<0 && m.need))continue;
            if(std::any_of(b.moves.begin(),b.moves.end(),[&](auto& x){return x.tree==m.tree || x.role==m.role;}))continue;
            if(!bred && b.sp<=unit.unspentSp && b.sp+m.need>unit.unspentSp)continue;
            b.moves.push_back(m);b.sp+=m.need;b.strength+=m.value/3;
        }
        if(bred)b.strength-=b.sp/3;
        if(mid)for(const auto& m:b.moves){
            if((art.innateSkill.contains(id) && art.innateSkill.at(id)==m.tree) || stock.begin()[2]->hasSkill(m.tree))continue;
            if(!b.carry.empty())b.carry+=L"、";
            b.carry+=m.tree;
        }
        for(auto u:stock)b.stock.push_back(*u);
        return b;
    }
};
}
