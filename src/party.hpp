#pragma once
#include "advisor.hpp"
#include <numeric>

namespace hud {
struct PartyPlan {
    std::vector<RanchBuild> members;
    int front=0,steps=0,scene=0,coverage=0,before=0;
    int slots[2]{};
    std::vector<int> roles;
    std::vector<std::wstring> alternatives;
    std::set<uint32_t> original;
    std::map<Species,int> catches;
    std::map<Species,std::wstring> spots;
    bool estimated=false;
    std::map<Species,int> missing(const Book& book)const{
        auto need=catches;
        for(auto& u:book.units)if(u.synced && u.uid && !original.contains(u.uid) && need.contains(u.species)){
            if(!--need[u.species])need.erase(u.species);
        }
        return need;
    }
    bool full()const{return slots[0]==4 && slots[1]==4;}
    bool canAdopt()const{return slots[0]==4 && !estimated;}
};

struct PartyPlanner {
    static constexpr const wchar_t* scenes[]={L"推图",L"首领",L"抓怪"};
    static constexpr const wchar_t* labels[]={L"治疗",L"群攻",L"单攻",L"复活",L"辅助",L"抓怪增幅"};
    static constexpr int weights[3][6]={{55,52,32,21,13,3},{62,10,59,35,43,0},{28,12,48,10,36,64}};
    int scene=0,budget=0,row=-1;
    bool viewing=false,changed=false,checklist=false,withCatch=false;
    PartyPlan preview;
    std::optional<PartyPlan> adopted,previous;
    uint64_t save=0,generation=0;
    int slot=0,lastScene=-1,lastBudget=-1;
    bool lastWithCatch=false;
    const PartyPlan& plan()const{return viewing && adopted?*adopted:preview;}
    static std::wstring names(int mask){
        std::wstring s;
        for(int i=0;i<6;++i)if(mask&(1<<i)){
            if(!s.empty())s+=L"、";
            s+=labels[i];
        }
        return s.empty()?L"无":s;
    }
    static int treeMask(const Profiles& art,const std::wstring& tree,int sp){
        auto t=art.talentInfo.find(tree);
        if(t==art.talentInfo.end())return 0;
        int mask=0;
        for(const auto& step:t->second.steps){
            if(step.sp>sp)continue;
            auto it=art.abilities.find(step.effect);
            if(it==art.abilities.end())continue;
            const auto& a=it->second;
            if(a.cost==L"全部 MP" || a.tags.contains(L"被动") || a.tags.contains(L"下回合"))continue;
            if(a.tags.contains(L"回血") && (a.target==L"我方单体" || a.target==L"我方全体"))mask|=1;
            if(a.tags.contains(L"攻击") && a.target==L"敌方全体")mask|=2;
            if(a.tags.contains(L"攻击") && a.target==L"敌方单体")mask|=4;
            if(a.tags.contains(L"复活") && step.effect!=L"里扎奥拉尔")mask|=8;
            if(a.tags.contains(L"强化") || a.tags.contains(L"弱化") || a.tags.contains(L"控制") || a.tags.contains(L"降防"))mask|=16;
            if(step.effect==L"巴依奇尔托" || step.effect==L"巴依希奥恩" || step.effect==L"因忒" ||
               step.effect==L"鲁卡南" || step.effect==L"鲁卡尼" || step.effect==L"热血沸腾")mask|=32;
        }
        return mask;
    }
    static int known(const Profiles& art,const Individual& u){
        int result=0;
        for(const auto& s:u.skills)result|=treeMask(art,s.name,s.sp);
        return result;
    }
    static bool conflict(const RanchBuild& a,const RanchBuild& b){
        for(auto& u:a.stock)for(auto& v:b.stock)if(u.uid && u.uid==v.uid)return true;
        return false;
    }
    static int size(const RanchBuild& b){return b.depth() || !b.stock.front().uid?1:b.stock.front().size;}
    static std::wstring identity(const Book& book,const RanchBuild& b){
        return book.name(b.target)+(b.depth()?(b.catches()?L" · 抓+配":L" · 配")+std::to_wstring(b.depth()):
            b.catches()?L" · 去抓":L" #"+std::to_wstring(b.stock.front().uid));
    }
    // A new child is not proof of lineage. Mark possible matches for manual confirmation.
    std::wstring nextAction(const Book& book,int i)const{
        const auto& team=plan();
        const auto& b=team.members[i];
        if(b.catches()){
            auto missing=team.missing(book);
            for(const auto& [id,count]:b.hunt())if(missing.contains(id))
                return L"全队抓 "+book.name(id)+L" ×"+std::to_wstring(missing.at(id));
            return L"已补抓 · 重算核对";
        }
        if(b.depth()){
            int gone=0;
            std::wstring train;
            for(const auto& p:b.stock){
                auto* u=book.findUnit(p.uid);
                if(!u || u->species!=p.species){++gone;continue;}
                if(u->protectedParent())return L"亲代受保护，请重算";
                if(u->level<10)train+=L"#"+std::to_wstring(u->uid)+L" ";
            }
            if(gone){
                auto target=gone==int(b.stock.size())?b.target:b.mid;
                for(auto& u:book.units)if(u.synced && u.species==target && !team.original.contains(u.uid))
                    return L"核对 "+book.name(target)+L" #"+std::to_wstring(u.uid);
                return L"亲代有变，请重算";
            }
            if(viewing && changed)return L"先复核亲代与保留";
            if(!train.empty())return train+L"练至 Lv.10";
            return L"先合 "+book.name(b.mid?b.mid:b.target);
        }
        auto* u=book.findUnit(b.stock.front().uid);
        if(!u || u->species!=b.target || u->size!=size(b))return L"个体已变，请重算";
        for(auto& move:b.moves){
            int sp=u->skillSp(move.tree);
            if(sp<0)return L"技能待核对";
            if(sp<move.goal)return (u->unspentSp>=move.goal-sp?L"点 ":L"待补 ")+move.tree+L" +"+std::to_wstring(move.goal-sp);
        }
        if(u->party!=(i<team.front?1:2))return i<team.front?L"可调至主力":L"可调至替补";
        return L"已就位";
    }
    void adopt(){
        if(!preview.canAdopt())return;
        previous=adopted;adopted=preview;viewing=true;changed=false;row=-1;
    }
    void undo(){
        adopted=previous;previous.reset();viewing=bool(adopted);row=-1;
    }
    void sync(const BuildAdvisor& source,const Book& book,const Profiles& art){
        if(!source.initialized){*this={};return;}
        if(save!=source.save || slot!=source.slot){
            *this={};save=source.save;slot=source.slot;
        }
        if(!source.access.breeding)budget=0;
        if(!source.access.limit)withCatch=false;
        if(generation==source.generation && lastScene==scene && lastBudget==budget && lastWithCatch==withCatch)return;
        generation=source.generation;lastScene=scene;lastBudget=budget;lastWithCatch=withCatch;
        if(!viewing)row=-1;
        changed=false;
        if(adopted)for(auto& b:adopted->members)for(auto& u:b.stock){
            if(b.depth() && !source.access.breeding)changed=true;
            if(!u.uid){
                if(!source.access.places.contains(u.species) || source.access.places.at(u.species)!=b.spots.at(u.species))changed=true;
                continue;
            }
            auto* now=book.findUnit(u.uid);
            if(!now || *now!=u || (b.depth() && !available(source,u.uid)))changed=true;
        }
        preview=search(source,book,art);
    }
private:
    static bool available(const BuildAdvisor& source,uint32_t uid){
        for(const auto& b:source.partyPool)if(b.depth())for(auto& u:b.stock)if(u.uid==uid)return true;
        return false;
    }
    struct Choice {const RanchBuild* b;int mask,power;};
    struct State {
        int pick[8]{},count=0,used[2]{},mask[2]{},front=0,mainScore=0,score=0,cost=0,catches=0;
    };
    // Keep a bounded set of partial parties. Both rows draw from one UID pool.
    PartyPlan search(const BuildAdvisor& source,const Book& book,const Profiles& art)const{
        PartyPlan result;result.scene=scene;
        for(auto& u:source.snapshot)result.original.insert(u.uid);
        for(auto& u:source.snapshot)if(u.synced && u.party==1)result.before|=known(art,u);
        std::vector<Choice> options;
        for(const auto& b:source.partyPool){
            if((!withCatch && b.catches()) || b.depth()>budget || (!b.catches() && b.gap()) || (size(b)!=1 && size(b)!=2))continue;
            int mask=b.depth()?0:known(art,b.stock.front());
            for(auto& m:b.moves)mask|=treeMask(art,m.tree,m.goal);
            if(!mask)continue;
            int power=b.strength+weights[scene][b.role()]/3-5*b.catches()-b.materialCost;
            if(b.depth())power-=6*b.depth()+b.levels;
            else power+=std::min(10,std::max(0,b.stock.front().level))/2+(b.sp?0:4);
            if(scene==2){
                if(mask&32)power+=16;
                if(auto it=art.profiles.find(b.target);it!=art.profiles.end()){
                    const auto& st=it->second;
                    power+=std::max(st.cap[2],st.cap[5])/45;
                    for(int j=0;j<(size(b)==2?6:3);++j){
                        if(!b.depth() && !b.catches() && !Profiles::unlocked(j,b.stock.front().level))continue;
                        const auto& t=st.traits[j];
                        if(t==L"全力冲刺" || t==L"突发巴依奇尔托" || t==L"突发因忒" || t==L"蓄力"){power+=12;break;}
                    }
                }
            }
            options.push_back({&b,mask,power});
        }
        std::stable_sort(options.begin(),options.end(),[](const Choice& x,const Choice& y){return x.power>y.power;});
        // Preserve rarer roles when many similar attackers would fill the shortlist.
        int quota[9][6]{};
        std::vector<Choice> pool;
        for(auto c:options){
            bool keep=false;
            for(int k=0;k<6;++k)if(c.mask&(1<<k))keep|=quota[c.b->depth()+3*c.b->catches()][k]++<10;
            if(keep)pool.push_back(c);
        }
        std::vector<State> states(1);
        auto better=[&](const State& a,const State& b){
            if(a.used[0]!=b.used[0])return a.used[0]>b.used[0];
            if(a.mainScore!=b.mainScore)return a.mainScore>b.mainScore;
            if(a.catches!=b.catches)return a.catches<b.catches;
            if(a.cost!=b.cost)return a.cost<b.cost;
            if(a.used[1]!=b.used[1])return a.used[1]>b.used[1];
            if(a.score!=b.score)return a.score>b.score;
            return std::lexicographical_compare(a.pick,a.pick+a.count,b.pick,b.pick+b.count);
        };
        State best{};
        for(int n=0;n<8 && !states.empty();++n){
            std::array<std::vector<State>,9> next;
            for(const auto& s:states){
                int line=s.used[0]==4?1:0;
                if(s.used[line]==4)continue;
                int start=!s.used[line]?0:s.pick[n-1]+1;
                for(int i=start;i<int(pool.size());++i){
                    auto& c=pool[i];const auto& b=*c.b;
                    // Any hunt or breeding budget goes to the active lineup.
                    if(line && (b.catches() || b.depth()))continue;
                    if(s.used[line]+size(b)>4 || s.cost+b.depth()>budget)continue;
                    if(s.catches+b.catches()>source.access.limit)continue;
                    bool blocked=false;
                    for(int j=0;j<n;++j)if(conflict(b,*pool[s.pick[j]].b)){blocked=true;break;}
                    if(blocked)continue;
                    State v=s;v.pick[n]=i;v.count=n+1;v.cost+=b.depth();v.used[line]+=size(b);
                    if(!line)++v.front;
                    int value=c.power;
                    int repeats=0;
                    for(int j=line?s.front:0;j<n;++j){
                        const auto& other=*pool[s.pick[j]].b;
                        if(other.role()==b.role())++repeats;
                        if(other.target==b.target)value-=12;
                    }
                    value-=repeats*((scene==2 && b.role()==1) || (scene==1 && b.role()==2)?7:19);
                    for(int k=0;k<6;++k)if(c.mask&(1<<k)){
                        value+=weights[scene][k]/((s.mask[line]&(1<<k))?12:1);
                    }
                    if(!b.depth() && b.stock.front().party==line+1)value+=4;
                    v.mask[line]|=c.mask;
                    if(!line)v.mainScore+=value-12*b.catches();
                    v.score+=value;
                    v.catches+=b.catches();
                    if(better(v,best))best=v;
                    if(v.used[1]<4)next[v.cost+3*v.catches].push_back(v);
                }
            }
            states.clear();
            for(auto& bucket:next){
                if(bucket.size()>96){
                    std::partial_sort(bucket.begin(),bucket.begin()+96,bucket.end(),better);
                    bucket.resize(96);
                }
                states.insert(states.end(),bucket.begin(),bucket.end());
            }
        }
        result.steps=best.cost;result.front=best.front;result.coverage=best.mask[0];
        for(int line=0;line<2;++line)result.slots[line]=best.used[line];
        for(int i=0;i<best.count;++i){
            auto c=pool[best.pick[i]];
            result.members.push_back(*c.b);result.roles.push_back(c.mask);
            for(auto [id,count]:c.b->hunt())result.catches[id]+=count;
            result.spots.insert(c.b->spots.begin(),c.b->spots.end());
            result.estimated|=c.b->estimated;
            std::wstring alternative;
            for(auto& other:options){
                if(other.b->depth() || other.b->catches() || size(*other.b)!=size(*c.b) || !(other.mask&(1<<c.b->role())))continue;
                bool free=true;
                for(int j=0;j<best.count;++j)if(conflict(*pool[best.pick[j]].b,*other.b)){free=false;break;}
                if(free){alternative=identity(book,*other.b);break;}
            }
            result.alternatives.push_back(alternative);
        }
        return result;
    }
};
}
