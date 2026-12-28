#pragma once
#include "allocation.hpp"
#include "../include/dqm4/catalog.hpp"
#include <algorithm>
#include <functional>
#include <array>
#include <limits>
#include <set>
#include <tuple>
namespace hud {
using namespace dqm4::v1;
struct Recipe {
    std::vector<Species> parents;
    std::string rank,a,b;
    std::wstring condition;
};
struct Entry {
    std::string label,family,rank;
    std::vector<Recipe> recipes;
    std::wstring number,notice;
    std::vector<std::wstring> locations;
    std::vector<Species> children;
};
struct Plan {
    std::map<Species,int> used,missing;
    std::vector<std::wstring> steps;
    struct Step {Species result; bool stocked; size_t recipe;};
    std::vector<Step> actions;
    std::map<std::string,int> families;
    int unmet=0;
    bool limited=false;
    int cost=0;
};
struct SkillNode {
    std::wstring name, requirement;
    int requiredSp=0;
    enum Kind { basic, evolve, combine, pair, requiredPair, random, reward } kind=basic;
    bool optionalPair()const{return kind==pair || kind==requiredPair;}
    std::wstring sourceLabel()const{
        if(kind==random)return L"随机技能";
        if(kind==reward)return L"奖励技能";
        if(!inputs.empty())return L"合成/进化";
        return owners.empty()?L"来源待核":L"固有技能";
    }
    std::vector<std::wstring> inputs;
    std::vector<Species> owners;
};
struct SkillContext {
    std::map<std::wstring,SkillNode> talents;
};
struct Book : RanchProfile {
    static constexpr Species offset=10000;
    std::map<Species,Entry> entries;
    std::map<std::string,Species> byName;
    std::map<Species,Species> aliases;
    Plan plan;
    std::vector<TrainingRow> training;
    uint64_t revision=0;
    ParentStock parentAllocations;
    std::map<std::wstring,SkillRoute> skillRoutes;
    std::map<Species,int> previousCounts;
    std::map<Species,std::vector<std::wstring>> previousBindings;
    Species previousPriority=0;
    const SkillContext* previousContext=nullptr;
    field::Needs needs;
    std::vector<std::wstring> lines;
    std::map<size_t,Species> links;
    std::map<size_t,std::wstring> tips;
    std::map<Species,size_t> chosen;
    std::map<Species,std::wstring> synergyNotes;
    std::map<Species,std::set<Species>> goalSynergy;
    Species activeGoal=0;
    std::map<std::string,std::pair<Species,std::wstring>> familySkillPick;
    std::map<Species,std::wstring> skillSources;
    std::map<std::wstring,int> fieldSkillNeeds;
    std::map<size_t,std::wstring> skillGoalLines;
    std::map<std::wstring,std::vector<std::wstring>> skillChoices;
    const std::vector<std::wstring>& chosenInputs(const SkillNode& node)const{
        auto it=skillChoices.find(node.name);
        return it==skillChoices.end()?node.inputs:it->second;
    }
    std::vector<std::wstring> lineGroup;
    std::wstring nextAction,fieldHint;
    int preference=0,budget=0;
    Species priority=0;
    bool dirty=true;
    ULONGLONG checkAt=0;
    std::map<Species,int> previous;
    std::vector<std::wstring> previousSkills;
    int reserve(Species id)const{
        return reserveCount(id);
    }
    size_t reservedSpeciesCount()const{
        std::set<Species> ids;
        for(auto [id,n]:reserves)if(n>0)ids.insert(id);
        if(hasProfile())for(const auto& u:units)if(u.reserved)ids.insert(u.species);
        return ids.size();
    }
    int usable(Species id,const Snapshot& s)const{
        return std::max(0,s.lookup(id).owned.value_or(0)-reserve(id));
    }
    bool loadReserves(const std::filesystem::path& dir){
        bool ok=loadProfileData(dir,activeSlot,autoSaveHash,[&](Species id){return entries.contains(id);},entries.size());
        dirty=true;
        return ok;
    }
    bool loadProfile(const std::filesystem::path& dir,const std::filesystem::path& selectionDir={}){
        auto sel=loadActiveSelection(selectionDir.empty()?dir:selectionDir);
        activeSlot=sel.slot;
        autoSaveHash=sel.autoHash;
        autoLabel=sel.label;
        auto split=autoLabel.find(L" · ");
        autoProtagonist=split==std::wstring::npos?autoLabel:autoLabel.substr(0,split);
        autoSlotName=split==std::wstring::npos?L"":autoLabel.substr(split+3);
        return loadReserves(dir);
    }
    bool switchProfile(const std::filesystem::path& dir,int slot){
        if(slot<0 || slot>maxSlots)return false;
        activeSlot=slot;autoSaveHash=0;autoLabel.clear();autoProtagonist.clear();autoSlotName.clear();
        bool ok=loadReserves(dir);
        saveActiveSlot(dir,slot);
        return ok;
    }
    bool syncLive(const std::filesystem::path& dir,const ranch::Frame& frame,bool& loadErr){
        bool changed=syncLiveFrame(dir,frame,aliases,[&](Species id){return entries.contains(id);},entries.size(),loadErr);
        if(changed)dirty=true;
        return changed;
    }
    bool saveReserves(const std::filesystem::path& dir)const{
        return saveCurrent(dir);
    }
    static std::wstring family(const std::string& f){
        static const std::map<std::string,std::wstring> names={{"beast",L"魔兽"},{"dragon",L"龙"},{"nature",L"自然"},
          {"material",L"物质"},{"demon",L"恶魔"},{"undead",L"丧尸"},{"slime",L"史莱姆"},{"unknown",L"？？？"}};
        return names.contains(f)?names.at(f)+L"系":L"未知";
    }
    std::wstring name(Species id)const{
        return entries.contains(id)?wide(entries.at(id).label):L"#"+std::to_wstring(id);
    }
    bool load(const std::filesystem::path& path){
        std::ifstream species(path/L"species.tsv"),recipes(path/L"recipes.tsv");
        if(!species || !recipes)return false;
        entries.clear();byName.clear();
        Species id;Entry e;
        while(species>>id>>e.label>>e.family>>e.rank){
            entries[id+offset]=e;byName[e.label]=id+offset;
        }
        for(std::string line;std::getline(recipes,line);){
            std::istringstream in(line);Recipe r;
            if(!(in>>id>>r.rank) || !entries.contains(id+offset))return false;
            if(r.rank=="-"){
                Species parent;
                while(in>>parent){
                    if(!entries.contains(parent+offset))return false;
                    r.parents.push_back(parent+offset);
                }
                if(r.parents.size()==1){
                    in.clear();if(!(in>>r.b))return false;
                }else if(r.parents.size()!=2 && r.parents.size()!=4)return false;
            }else if(!(in>>r.a>>r.b))return false;
            entries.at(id+offset).recipes.push_back(r);
            for(auto parent:r.parents){
                auto& children=entries.at(parent).children;
                if(children.empty() || children.back()!=id+offset)children.push_back(id+offset);
            }
        }
        std::ifstream places(path/L"locations.tsv");
        for(std::string line;std::getline(places,line);){
            std::istringstream row(line);
            std::string number,note,location;int limit;
            if(!(row>>id>>number>>limit) || !entries.contains(id+offset))return false;
            row.get();
            std::getline(row,note,'\t');
            auto& entry=entries.at(id+offset);
            entry.number=wide(number);
            if(note!="-")entry.notice=wide(note);
            while(std::getline(row,location,'\t'))entry.locations.push_back(wide(location));
            for(auto& rec:entry.recipes){
                if(limit && rec.parents.size()==2 && rec.parents[0]==rec.parents[1])
                    rec.condition=L"配种后 ≥ +"+std::to_wstring(limit);
                if(entry.notice.starts_with(L"需通关"))rec.condition=entry.notice;
            }
        }
        return !entries.empty() && !recipes.bad();
    }
    void bind(Species raw,const std::string& label){
        if(!byName.contains(label))return;
        auto key=byName.at(label);
        if(!aliases.contains(raw) || aliases.at(raw)!=key){aliases[raw]=key;dirty=true;}
    }
    void update(Reading& read){
        if(!read.data)return;
        auto now=GetTickCount64();
        if(now>=checkAt){
            CatalogNames names;
            if(names.read())for(Species i=1;i<619;++i)if(names.label[i][0])bind(i,names.label[i]);
            checkAt=now+1000;
        }
        if(!read.data->inField)return;
        for(auto& actor:read.data->visible)bind(actor.species,actor.label);
        auto copy=std::make_shared<Snapshot>(*read.data);
        for(auto& actor:copy->visible)if(aliases.contains(actor.species))actor.species=aliases.at(actor.species);
        for(auto& [raw,row]:read.data->inventory)if(aliases.contains(raw)){
            auto id=aliases.at(raw);
            if(!copy->inventory.emplace(id,row).second)copy->inventory[id]={};
        }
        read.data=copy;
    }
    std::wstring describe(const Recipe& r)const{
        if(r.parents.empty())return family(r.a)+L" × "+family(r.b)+L"   "+wide(r.rank)+L" 级条件";
        if(r.parents.size()==1)return name(r.parents.front())+L" × "+family(r.b);
        std::wstring out=r.parents.size()==4?L"四祖  ":L"";
        for(size_t i=0;i<r.parents.size();++i)out+=(i?L" × ":L"")+name(r.parents[i]);
        return out;
    }
    std::wstring partner(Species parent,Species child)const{
        for(auto& r:entries.at(child).recipes){
            if(std::find(r.parents.begin(),r.parents.end(),parent)==r.parents.end())continue;
            if(r.parents.size()==4)return L"四祖配方 · 查完整组合";
            if(r.parents.size()==1)return L"＋ "+family(r.b);
            if(r.parents.size()==2)return L"＋ "+name(r.parents[r.parents[0]==parent?1:0]);
        }
        return L"";
    }
    std::wstring availability(const Recipe& rec,const Snapshot* snap)const{
        if(!snap)return L"未同步库存";
        std::map<Species,int> remaining;
        int missing=0;bool unknown=false;
        for(auto id:rec.parents){
            if(!remaining.contains(id)){
                auto owned=snap->lookup(id).owned;
                if(!owned)unknown=true;
                remaining[id]=usable(id,*snap);
            }
            if(--remaining[id]<0)++missing;
        }
        for(const auto& f:{rec.a,rec.b})if(!f.empty()){
            bool found=false,partial=false;
            for(auto& [id,entry]:entries)if(entry.family==f){
                auto owned=snap->lookup(id).owned;
                if(!owned){partial=true;continue;}
                if(!remaining.contains(id))remaining[id]=usable(id,*snap);
                if(remaining[id]>0){--remaining[id];found=true;break;}
            }
            if(!found){unknown|=partial;++missing;}
        }
        if(unknown)return L"未同步库存";
        if(missing)return L"还缺 "+std::to_wstring(missing)+L" 只";
        return rec.parents.size()==4?L"材料已齐，请确认四祖组合":L"材料已齐，请确认满 Lv.10";
    }
    void solve(Species id,const Snapshot& s,Plan& p,std::set<Species>& path,int depth){
        if(s.lookup(id).owned.value_or(0)>p.used[id]){++p.used[id];return;}
        auto need=[&]{++p.unmet;++p.missing[id];p.cost+=preference==1?3:preference==2?100:12;};
        if(depth>=8 || budget<=0 || !entries.contains(id) || path.contains(id)){need();return;}
        if(preference==3 && !chosen.contains(id) && !entries.at(id).locations.empty()){need();return;}
        --budget;path.insert(id);
        std::optional<Plan> best;
        auto& recipes=entries.at(id).recipes;
        for(size_t ri=0;ri<recipes.size();++ri){
            if(chosen.contains(id) && chosen.at(id)!=ri)continue;
            auto& rec=recipes[ri];
            if(rec.parents.empty() && depth && !chosen.contains(id))continue;
            if(std::any_of(rec.parents.begin(),rec.parents.end(),[&](Species x){return path.contains(x);}))continue;
            Plan trial=p;
            for(auto x:rec.parents)solve(x,s,trial,path,depth+1);
            std::wstring description=describe(rec);
            if(!rec.b.empty()){
                auto choose=[&](const std::string& f)->Species{
                    Species pick=0;int bestScore=std::numeric_limits<int>::min();
                    for(auto& [x,row]:s.inventory){
                        if(!row.owned || *row.owned<=0 || !entries.contains(x) || path.contains(x) || entries.at(x).family!=f)continue;
                        int available=*row.owned-trial.used[x];
                        if(available<=0)continue;
                        bool ownSkill=activeGoal && goalSynergy.contains(activeGoal) && goalSynergy.at(activeGoal).contains(x);
                        bool otherSkill=!ownSkill && synergyNotes.contains(x);
                        int score=available+(ownSkill?10000:otherSkill?-5000:0);
                        if(score>bestScore){pick=x;bestScore=score;}
                    }
                    if(pick)++trial.used[pick];
                    return pick;
                };
                auto left=rec.parents.empty()?choose(rec.a):rec.parents.front();
                auto right=choose(rec.b);
                auto request=[&](const std::string& f){
                    ++trial.families[f];++trial.unmet;
                    trial.cost+=(preference==1?3:preference==2?100:12)+3;
                };
                if(!left)request(rec.a);
                if(!right)request(rec.b);
                description=(left?name(left):family(rec.a))+L" × "+(right?name(right):family(rec.b));
                if(rec.parents.empty()){description+=L"（核对 "+wide(rec.rank)+L" 级条件）";trial.cost+=6;}
            }
            trial.cost+=rec.parents.size()==4?3:1;
            trial.actions.push_back({id,trial.unmet==p.unmet && trial.steps.size()==p.steps.size(),ri});
            if(!rec.condition.empty())description+=L"   "+rec.condition;
            trial.steps.push_back(description+L" → "+name(id));
            if(!best || trial.cost<best->cost)best=std::move(trial);
        }
        path.erase(id);
        if(!best || (depth && !chosen.contains(id) && best->cost-p.cost>(preference==1?2:preference==2?205:27)))need();
        else p=std::move(*best);
    }
    static int rankScore(const std::string& r){
        static const std::map<std::string,int> m={{"G",1},{"F",2},{"E",3},{"D",4},{"C",5},{"B",6},{"A",7},{"S",8},{"X",9}};
        return m.contains(r)?m.at(r):10;
    }
    int ownerScore(Species oid,const Snapshot& s) const {
        if(!entries.contains(oid))return -1;
        const auto& e=entries.at(oid);
        int score=0;
        if(usable(oid,s)>0)score+=1000;
        if(!e.locations.empty())score+=200;
        score+=(12-rankScore(e.rank))*10;
        return score;
    }
    Species bestSkillOwner(const std::vector<Species>& owners,const Snapshot& s) const {
        Species best=0;int bestScore=-1;
        for(auto oid:owners){
            int score=ownerScore(oid,s);
            if(score>bestScore){best=oid;bestScore=score;}
        }
        return best;
    }
    std::vector<Species> sortedSkillOwners(const std::vector<Species>& owners,const Snapshot& s) const {
        std::vector<Species> out=owners;
        std::stable_sort(out.begin(),out.end(),[&](Species a,Species b){
            return ownerScore(a,s)>ownerScore(b,s);
        });
        return out;
    }
    using SkillCounts=std::map<std::wstring,int>;
    void countSources(const SkillContext& sk,const std::wstring& key,SkillCounts& leaves,int depth=0)const{
        if(depth>6 || !sk.talents.contains(key))return;
        const auto& n=sk.talents.at(key);
        if(n.inputs.empty())++leaves[key];
        else for(const auto& sub:chosenInputs(n))countSources(sk,sub,leaves,depth+1);
    }
    int planningKeep(Species id,int additional=0)const{
        int locked=0;
        if(hasProfile())for(const auto& u:units)
            if(u.species==id && TargetRoster::protectedUnit(u))++locked;
        return std::max(locked+additional,reserves.contains(id)?reserves.at(id):0);
    }
    int sourceStock(const SkillNode& node,const Snapshot& s)const{
        std::map<Species,int> known,confirmed;
        if(hasProfile() && !waitingForSave)for(const auto& u:units){
            ++known[u.species];
            if(!TargetRoster::protectedUnit(u) && u.hasSkill(node.name))++confirmed[u.species];
        }
        if(node.kind!=SkillNode::random)for(auto id:node.owners)
            confirmed[id]+=std::max(0,s.lookup(id).owned.value_or(0)-known[id]);
        int total=0;
        for(auto [id,n]:confirmed)if(n)
            total+=std::min(n,std::max(0,s.lookup(id).owned.value_or(0)-planningKeep(id)));
        return total;
    }
    // Score each legal pair by the stock needed for its entire prerequisite tree.
    // Repeated leaves (e.g. two sword recipes) consume separate copies.
    void choosePair(const SkillNode& node,const SkillContext& sk,const Snapshot& s){
        if(!node.optionalPair() || node.inputs.size()<2)return;
        using Score=std::tuple<int,int,int>; // missing copies, no field location, rank
        std::optional<Score> best;
        for(size_t i=0;i+1<node.inputs.size();++i){
            if(i && node.kind==SkillNode::requiredPair)break;
            for(size_t j=i+1;j<node.inputs.size();++j){
                SkillCounts leaves;
                countSources(sk,node.inputs[i],leaves);countSources(sk,node.inputs[j],leaves);
                int missing=0,remote=0,ranks=0;
                for(const auto& [key,copies]:leaves){
                    const auto& n=sk.talents.at(key);
                    int shortfall=copies-sourceStock(n,s),rank=20;
                    bool wild=false;
                    for(auto id:n.owners){
                        if(!entries.contains(id))continue;
                        const auto& e=entries.at(id);
                        if(!wild && !e.locations.empty()){wild=true;rank=20;}
                        if(!wild || !e.locations.empty())rank=std::min(rank,rankScore(e.rank));
                    }
                    if(shortfall>0){
                        missing+=shortfall;
                        if(!wild)remote+=shortfall;
                        ranks+=rank*shortfall;
                    }
                }
                Score score{missing,remote,ranks};
                if(!best || score<*best){
                    best=score;skillChoices[node.name]={node.inputs[i],node.inputs[j]};
                }
            }
        }
    }
    void collectSkillDemand(const SkillContext& sk,const std::wstring& key,int count,
                            std::set<std::wstring>* goalSet,std::map<std::wstring,int>& skillDemand,
                            std::map<Species,int>& ownerDemand,int depth=0)const{
        if(!count || depth>6 || !sk.talents.contains(key))return;
        const auto& node=sk.talents.at(key);
        if(goalSet)goalSet->insert(key);
        skillDemand[key]+=count;
        if(node.inputs.empty()){
            if(node.kind!=SkillNode::random)for(auto oid:node.owners)ownerDemand[oid]+=count;
            return;
        }
        for(const auto& input:chosenInputs(node))
            collectSkillDemand(sk,input,count,goalSet,skillDemand,ownerDemand,depth+1);
    }
    void allocateSkill(const SkillContext& sk,SkillPool& pool,Species goal,SkillRoute& route,
                       const std::wstring& key,int count,int depth=0,
                       const std::set<std::wstring>* goalNeeds=nullptr,
                       std::map<std::wstring,int>* otherNeeds=nullptr,
                       const std::map<Species,int>* ownerDemand=nullptr)const{
        if(!count || depth>6 || !sk.talents.contains(key))return;
        const auto& node=sk.talents.at(key);
        auto& row=route.sources[key];
        int reservedDemand=0;
        if(otherNeeds){
            reservedDemand=std::min(count,(*otherNeeds)[key]);
            (*otherNeeds)[key]-=reservedDemand;
        }
        if(!depth){
            route.requested+=count;
            int kept=0;
            if(auto it=pool.roster.bySpecies.find(goal);it!=pool.roster.bySpecies.end() && it->second.learned.contains(key))
                kept=std::min(count,it->second.learned.at(key));
            row.onTarget+=kept;
            count-=kept;
        }
        static const std::set<std::wstring> emptySet;
        static const std::map<std::wstring,int> emptyNeeds;
        static const std::map<Species,int> emptyOwners;
        count=pool.take(goal,key,count,row,goalNeeds?*goalNeeds:emptySet,otherNeeds?*otherNeeds:emptyNeeds);
        if(!count)return;
        if(node.inputs.empty()){
            if(node.kind!=SkillNode::random)count=pool.takeUnknown(goal,node.owners,count,row,ownerDemand?*ownerDemand:emptyOwners);
            row.missing+=count;
            return;
        }
        // An already learned intermediate replaces its entire prerequisite branch.
        for(const auto& input:chosenInputs(node))
            allocateSkill(sk,pool,goal,route,input,count,depth+1,goalNeeds,otherNeeds,ownerDemand);
        if(!row.expanded)route.steps.push_back(key);
        row.expanded+=count;
    }
    void appendSkills(const Snapshot& s,const field::Pins& pins,const SkillContext& sk,
                      const field::Needs& order,const std::vector<std::wstring>& wanted,const TargetRoster& roster){
        SkillPool pool(*this,s,roster,plan.used,parentAllocations);
        std::map<Species,std::set<std::wstring>> goalSkillSets;
        std::map<std::wstring,int> remainingDemand;
        std::map<Species,int> ownerDemand;
        for(auto [id,n]:order)if(pins.monsterSkills.contains(id))
            for(const auto& key:pins.monsterSkills.at(id))
                collectSkillDemand(sk,key,n,&goalSkillSets[id],remainingDemand,ownerDemand);
        for(const auto& key:wanted)if(!std::any_of(order.begin(),order.end(),[&](auto p){return pins.hasMonsterSkill(p.first,key);}))
            collectSkillDemand(sk,key,1,nullptr,remainingDemand,ownerDemand);
        for(auto [id,n]:order)if(pins.monsterSkills.contains(id)){
            const auto& gset=goalSkillSets[id];
            for(const auto& key:pins.monsterSkills.at(id))
                allocateSkill(sk,pool,id,skillRoutes[key],key,n,0,&gset,&remainingDemand,&ownerDemand);
        }
        for(const auto& key:wanted)if(!skillRoutes.contains(key))
            allocateSkill(sk,pool,0,skillRoutes[key],key,1,0,nullptr,&remainingDemand,&ownerDemand);

        auto qty=[](int n){return n>1?L" ×"+std::to_wstring(n):std::wstring{};};
        for(const auto& key:wanted){
            if(!sk.talents.contains(key))continue;
            auto& route=skillRoutes.at(key);
            auto add=[&](std::wstring line,std::wstring tip={},Species link=0){
                if(link)links[lines.size()]=link;
                if(!tip.empty())tips[lines.size()]=std::move(tip);
                lines.push_back(std::move(line));
                lineGroup.push_back(L"S:"+key);
            };
            skillGoalLines[lines.size()]=key;
            std::wstring usage;
            for(auto [mid,n]:order)if(pins.hasMonsterSkill(mid,key))
                usage+=(usage.empty()?L"配招  ":L" / ")+name(mid)+qty(n);
            add(L"技能目标   "+key+qty(route.requested),usage.empty()?route.summary():usage);
            for(const auto& [leaf,row]:route.sources){
                const auto& node=sk.talents.at(leaf);
                int copies=row.confirmed()+row.pending()+row.missing;
                if(row.onTarget)add(L"目标已掌握   "+leaf+qty(row.onTarget),L"保留在目标身上，无需另找亲代");
                for(const auto& pick:row.picks){
                    auto label=name(pick.species);
                    auto destination=pick.goal?L"  ·  给"+name(pick.goal):std::wstring{};
                    if(pick.uid){
                        auto sp=pick.sp>=0?L"  ·  已投 "+std::to_wstring(pick.sp)+L" SP":L"  ·  SP 未确认";
                        auto prefix=pick.shared?L"共同继承  ":pick.parent?L"亲代继承  ":L"已选个体  ";
                        auto note=(pick.shared?L"与同目标共用个体，保留「":L"保留「")+leaf+L"」"+sp+destination;
                        add(prefix+label+L" #"+std::to_wstring(pick.uid),note,pick.species);
                    }else{
                        add(L"未确认  "+label+qty(pick.count),
                            (pick.parent?L"亲代  ":L"来源怪  ")+leaf+qty(copies)+(pick.goal?destination:L"  ·  请在牧场确认技能"),pick.species);
                    }
                }
                if(!row.missing)continue;
                bool chance=node.kind==SkillNode::random;
                if(!node.owners.empty())fieldSkillNeeds[leaf]+=row.missing;
                if(!node.owners.empty() && fieldSkillNeeds[leaf]==row.missing)for(auto sid:node.owners){
                    auto& label=skillSources[sid];
                    if(!label.empty())label+=L" / ";
                    label+=(chance?L"随机·":L"")+leaf;
                }
                Species best=bestSkillOwner(node.owners,s);
                if(best && entries.contains(best)){
                    const auto& e=entries.at(best);
                    auto loc=e.locations.empty()?e.notice:e.locations.front();
                    auto prefix=chance?L"可能持有  ":s.lookup(best).owned.value_or(0)>0?L"另找来源怪  ":L"去抓来源怪  ";
                    add(prefix+name(best),(chance?L"随机  ":L"固有  ")+leaf+qty(copies)+L"  ·  还缺 "+std::to_wstring(row.missing)
                        +(loc.empty()?L"":L"  ·  "+loc),best);
                }else add(node.sourceLabel()+L" · "+leaf+qty(row.missing),
                          node.requirement.empty()?L"获取途径待核":node.requirement);
                if(nextAction.empty())nextAction=L"还缺 "+leaf+L" ×"+std::to_wstring(row.missing);
            }
            int num=0;
            for(const auto& step:route.steps){
                const auto& node=sk.talents.at(step);
                std::wstring desc;
                for(const auto& input:chosenInputs(node))desc+=(desc.empty()?L"":L" × ")+input;
                if(!node.requirement.empty())desc+=L"（"+node.requirement+L"）";
                // Only compare a single verified carrier with its direct evolution threshold.
                if(node.requiredSp>0 && node.inputs.size()==1 && route.sources.at(step).expanded==1){
                    const auto& input=route.sources.at(node.inputs.front());
                    if(input.picks.size()==1 && !input.expanded && !input.missing && input.picks.front().sp>=0){
                        const auto& pick=input.picks.front();
                        int gap=node.requiredSp-pick.sp;
                        auto progress=gap>0?L"还差 "+std::to_wstring(gap)+L" SP":std::wstring(L"已满足 SP 条件");
                        desc=L"保留「"+node.inputs.front()+L"」  "+std::to_wstring(pick.sp)+L" / "+
                             std::to_wstring(node.requiredSp)+L" SP  ·  "+progress;
                        if(route.nextTraining.empty())route.nextTraining=L"#"+std::to_wstring(pick.uid)+L"  "+node.inputs.front()+L"  ·  "+progress;
                    }
                }
                add(L"技能 "+std::to_wstring(++num)+L".  "+desc+L" → "+step+qty(route.sources.at(step).expanded));
            }
            if(nextAction.empty() && !route.steps.empty())
                nextAction=route.nextTraining.empty()?L"技能 · "+key:route.nextTraining;
        }
    }
    // Rank a single requested skill in isolation. Each alternative starts with the
    // same stock, but repeated prerequisites inside it consume distinct copies.
    struct Acquisition {
        int missing=0,materials=0,noField=0,breed=0,steps=0,pending=0;
        bool random=false,reward=false;
        auto rank()const{return std::tuple{materials,missing,noField,breed+steps,steps,pending};}
        std::wstring note()const{
            if(!missing && !pending && !steps)return L"已确认掌握";
            std::wstring result=missing?(!materials?std::wstring(L"可配来源怪"):L"缺 "+std::to_wstring(missing)+L" 份"):
                pending?std::wstring(L"有来源怪"):std::wstring(L"素材已确认");
            if(missing){
                if(random)result+=L"  ·  含随机技能";
                else if(reward)result+=L"  ·  含奖励技能";
                else if(!materials)result+=L"  ·  材料已齐";
                else if(noField==missing)result+=L"  ·  暂无原野地点";
                else result+=L"  ·  原野线索 "+std::to_wstring(missing-noField)+L" 份";
            }
            if(breed)result+=L"  ·  来源配种 "+std::to_wstring(breed)+L" 步";
            if(pending)result+=L"  ·  未确认技能 "+std::to_wstring(pending)+L" 份";
            if(steps)result+=L"  ·  技能合成 "+std::to_wstring(steps)+L" 步";
            return result;
        }
    };
    std::map<std::wstring,Acquisition> acquisitionCosts(const Snapshot& s,const SkillContext& sk)const{
        Book trial=*this;
        trial.skillChoices.clear();
        trial.preference=0;
        trial.chosen.clear();
        trial.activeGoal=0;
        for(const auto& [key,node]:sk.talents)trial.choosePair(node,sk,s);
        std::map<Species,int> held;
        for(const auto& [id,row]:s.inventory)if(row.owned.value_or(0)>0)held[id]=planningKeep(id);
        TargetRoster roster(*this,s,{});
        const SkillPool stock(*this,s,roster,held,{});
        struct OwnerCost {
            int materials=1,noField=1,breed=0,rank=20;
            auto key()const{return std::tuple{materials,noField,breed,rank};}
        };
        std::map<Species,OwnerCost> ownerCache;
        auto ownerCost=[&](Species oid)->OwnerCost{
            if(auto it=ownerCache.find(oid);it!=ownerCache.end())return it->second;
            OwnerCost best;
            if(entries.contains(oid)){
                const auto& e=entries.at(oid);
                bool wild=!e.locations.empty();
                best={1,wild?0:1,0,rankScore(e.rank)};
                if(!e.recipes.empty()){
                    Plan p;p.used=held;
                    trial.budget=120;
                    std::set<Species> path;
                    trial.solve(oid,s,p,path,0);
                    if(!p.steps.empty()){
                        OwnerCost bred{p.unmet,(p.unmet>0 && !wild)?1:0,int(p.steps.size()),rankScore(e.rank)};
                        if(!wild || bred.key()<best.key())best=bred;
                    }
                }
            }
            return ownerCache[oid]=best;
        };
        std::map<std::wstring,Acquisition> costs;
        for(const auto& [key,node]:sk.talents){
            SkillPool pool=stock;
            SkillRoute route;
            trial.allocateSkill(sk,pool,0,route,key,1);
            auto& cost=costs[key];
            for(const auto& [nameKey,row]:route.sources){
                cost.pending+=row.pending();
                cost.steps+=row.expanded;
                if(!row.missing)continue;
                cost.missing+=row.missing;
                const auto& source=sk.talents.at(nameKey);
                cost.random|=source.kind==SkillNode::random;
                cost.reward|=source.kind==SkillNode::reward;
                if(source.kind==SkillNode::random || source.kind==SkillNode::reward || source.owners.empty()){
                    cost.materials+=row.missing;
                    cost.noField+=row.missing;
                    continue;
                }
                std::optional<OwnerCost> bestOwner;
                for(auto oid:source.owners){
                    OwnerCost c=ownerCost(oid);
                    if(!bestOwner || c.key()<bestOwner->key())bestOwner=c;
                }
                if(bestOwner){
                    cost.materials+=bestOwner->materials*row.missing;
                    cost.noField+=bestOwner->noField*row.missing;
                    cost.breed+=bestOwner->breed*row.missing;
                }
            }
        }
        return costs;
    }
    RouteEstimate estimate(const Snapshot& s)const{
        RouteEstimate result;
        result.breed=int(plan.steps.size());
        result.missing=plan.unmet;
        result.limited=plan.limited;
        for(auto [id,n]:plan.missing){
            if(!s.lookup(id).owned)result.check+=n;
            if(result.example.empty())result.example=L"缺 "+name(id)+L" ×"+std::to_wstring(n);
        }
        if(result.example.empty() && !plan.families.empty()){
            auto [type,n]=*plan.families.begin();
            result.example=L"缺 "+family(type)+L" ×"+std::to_wstring(n);
        }
        for(const auto& [key,route]:skillRoutes)for(const auto& [leaf,row]:route.sources){
            result.skills+=row.missing;
            result.check+=row.pending();
            if(row.missing && result.example.empty())result.example=L"缺 "+leaf+L" ×"+std::to_wstring(row.missing);
        }
        if(result.example.empty() && !plan.actions.empty())result.example=L"先配 "+name(plan.actions.front().result);
        if(result.example.empty())result.example=nextAction.empty()?L"没有材料缺口":nextAction;
        return result;
    }
    // Use a single private copy. Preview calculations must not change the active plan,
    // pinned recipes, field hints, or the saved preference.
    std::array<RouteEstimate,4> compareRoutes(const Snapshot& s,const field::Pins& pins,const SkillContext* sk)const{
        std::array<RouteEstimate,4> result;
        Book trial=*this;
        for(int mode=0;mode<4;++mode){
            trial.preference=mode;
            trial.dirty=true;
            trial.refresh(s,pins,sk);
            result[mode]=trial.estimate(s);
        }
        return result;
    }
    void appendSkillProgress(const field::Pins& pins){
        for(const auto& key:pins.skills){
            if(!skillRoutes.contains(key))continue;
            const auto& route=skillRoutes.at(key);
            // A tracked loadout skill already belongs to its monster's progress row.
            if(std::any_of(pins.counts.begin(),pins.counts.end(),[&](auto p){return pins.hasMonsterSkill(p.first,key);}))continue;
            TrainingRow row;
            row.title=key;row.skill=key;
            if(route.sources.contains(key) && route.sources.at(key).confirmed()){
                row.done=1;
                row.detail=L"已确认掌握  ·  #"+std::to_wstring(route.sources.at(key).picks.front().uid);
            }else{
                row.detail=route.nextTraining.empty()?route.summary():route.nextTraining;
                if(route.sources.empty())row.detail=L"暂无来源记录";
                else if(route.nextTraining.empty() && !route.steps.empty())row.detail=L"下一步  "+route.steps.front()+L"  ·  "+row.detail;
                for(const auto& [leaf,supply]:route.sources)if(supply.missing){
                    row.detail=L"还缺 "+leaf+L" ×"+std::to_wstring(supply.missing);break;
                }
            }
            training.push_back(std::move(row));
        }
    }
    void refresh(const Snapshot& s,const field::Pins& pins,const SkillContext* sk=nullptr){
        auto wantedSkills=pins.allWantedSkills();
        if(!dirty){
            if(previous.size()!=s.inventory.size() || previousSkills!=wantedSkills ||
               previousCounts!=pins.counts || previousBindings!=pins.monsterSkills ||
               previousPriority!=priority || previousContext!=sk)dirty=true;
            else for(auto& [id,row]:s.inventory)
                if(!previous.contains(id) || previous.at(id)!=row.owned.value_or(-1)){dirty=true;break;}
            if(!dirty)return;
        }
        previous.clear();for(auto& [id,row]:s.inventory)previous[id]=row.owned.value_or(-1);
        ++revision;training.clear();
        previousSkills=wantedSkills;
        previousCounts=pins.counts;previousBindings=pins.monsterSkills;
        previousPriority=priority;previousContext=sk;
        parentAllocations.clear();skillRoutes.clear();fieldSkillNeeds.clear();
        dirty=false;plan={};links.clear();tips.clear();synergyNotes.clear();goalSynergy.clear();activeGoal=0;familySkillPick.clear();skillSources.clear();
        skillGoalLines.clear();lineGroup.clear();
        nextAction.clear();fieldHint.clear();needs=pins.needs();lines.clear();
        auto pushLine=[&](std::wstring text,const std::wstring& group){
            lines.push_back(std::move(text));
            lineGroup.push_back(group);
        };

        skillChoices.clear();
        if(sk && !wantedSkills.empty()){
            for(const auto& [key,node]:sk->talents)choosePair(node,*sk,s);
            SkillCounts needed;
            for(const auto& key:wantedSkills)countSources(*sk,key,needed);
            for(const auto& [key,copies]:needed){
                const auto& node=sk->talents.at(key);
                if(node.kind!=SkillNode::random)for(auto sid:node.owners)synergyNotes[sid]=key;
            }
            for(const auto& [mid,keys]:pins.monsterSkills){
                SkillCounts goalNeeded;
                for(const auto& key:keys)countSources(*sk,key,goalNeeded);
                for(const auto& [key,copies]:goalNeeded){
                    const auto& node=sk->talents.at(key);
                    if(node.kind!=SkillNode::random)for(auto sid:node.owners)goalSynergy[mid].insert(sid);
                }
            }
            for(const auto& [sid,sname]:synergyNotes){
                if(!entries.contains(sid))continue;
                const auto& fam=entries.at(sid).family;
                auto cur=familySkillPick.find(fam);
                auto scoreOf=[&](Species x){
                    int sc=0;
                    if(s.lookup(x).owned.value_or(0)>planningKeep(x))sc+=1000;
                    if(entries.contains(x) && !entries.at(x).locations.empty())sc+=200;
                    if(entries.contains(x))sc+=(12-rankScore(entries.at(x).rank))*10;
                    return sc;
                };
                if(cur==familySkillPick.end() || scoreOf(sid)>scoreOf(cur->second.first))
                    familySkillPick[fam]={sid,sname};
            }
        }

        std::vector<std::pair<Species,int>> order(needs);
        std::stable_sort(order.begin(),order.end(),[&](auto a,auto b){
            if(a.first==priority || b.first==priority)return a.first==priority && b.first!=priority;
            return a.second-s.lookup(a.first).owned.value_or(0)<b.second-s.lookup(b.first).owned.value_or(0);
        });
        TargetRoster roster(*this,s,pins);
        for(auto [id,n]:order)plan.used[id]=std::min(n,s.lookup(id).owned.value_or(0));
        // A protected copy can fulfil a collection goal. Block it only once, before
        // solving any goal, so exact parents and family picks share the same limit.
        std::set<Species> protectedSpecies;
        for(auto [id,n]:reserves)if(n>0)protectedSpecies.insert(id);
        if(hasProfile())for(const auto& u:units)if(TargetRoster::protectedUnit(u))protectedSpecies.insert(u.species);
        for(auto id:protectedSpecies){
            int other=roster.bySpecies.contains(id)?roster.bySpecies.at(id).unlocked:0;
            int held=std::min(planningKeep(id,other),s.lookup(id).owned.value_or(0));
            if(held>0)plan.used[id]=std::max(plan.used[id],held);
        }
        // Optimize non-priority goal order when multiple active goals contend for stock.
        std::vector<size_t> flex;
        for(size_t i=0;i<order.size();++i){
            auto [id,n]=order[i];
            if(id!=priority && n>std::min(n,s.lookup(id).owned.value_or(0)))flex.push_back(i);
        }
        if(flex.size()>=2){
            const auto baseUsed=plan.used;
            auto evalOrder=[&](const std::vector<std::pair<Species,int>>& cand,std::set<Species>* shortGoals=nullptr){
                Plan sim;sim.used=baseUsed;
                ParentStock simParents;
                int lim=80;
                for(auto [id,n]:cand){
                    int count=n-std::min(n,s.lookup(id).owned.value_or(0));
                    if(count<=0)continue;
                    int unmetBefore=sim.unmet;
                    auto usedBefore=sim.used;
                    activeGoal=id;
                    for(int i=0;i<count;++i){
                        if(lim--<=0)break;
                        budget=350;std::set<Species> path;
                        solve(id,s,sim,path,0);
                    }
                    activeGoal=0;
                    if(shortGoals && sim.unmet>unmetBefore)shortGoals->insert(id);
                    for(auto [x,num]:sim.used)if(num>usedBefore[x])simParents[id][x]=num-usedBefore[x];
                }
                int skillMissing=0;
                if(sk && !wantedSkills.empty()){
                    SkillPool pool(*this,s,roster,sim.used,simParents);
                    std::map<Species,std::set<std::wstring>> gsets;
                    std::map<std::wstring,int> rem;
                    std::map<Species,int> odem;
                    for(auto [id,n]:cand)if(pins.monsterSkills.contains(id))
                        for(const auto& key:pins.monsterSkills.at(id))
                            collectSkillDemand(*sk,key,n,&gsets[id],rem,odem);
                    for(const auto& key:wantedSkills)if(!std::any_of(cand.begin(),cand.end(),[&](auto p){return pins.hasMonsterSkill(p.first,key);}))
                        collectSkillDemand(*sk,key,1,nullptr,rem,odem);
                    std::map<std::wstring,SkillRoute> sroutes;
                    for(auto [id,n]:cand)if(pins.monsterSkills.contains(id)){
                        const auto& gset=gsets[id];
                        for(const auto& key:pins.monsterSkills.at(id))
                            allocateSkill(*sk,pool,id,sroutes[key],key,n,0,&gset,&rem,&odem);
                    }
                    for(const auto& key:wantedSkills)if(!sroutes.contains(key))
                        allocateSkill(*sk,pool,0,sroutes[key],key,1,0,nullptr,&rem,&odem);
                    for(const auto& [k,rt]:sroutes)for(const auto& [lf,rw]:rt.sources)skillMissing+=rw.missing;
                }
                return std::tuple{sim.unmet+skillMissing,int(sim.steps.size()),sim.cost};
            };
            std::set<Species> shortGoals;
            auto bestScore=evalOrder(order,&shortGoals);
            if(std::get<0>(bestScore)>0){
                auto bestOrder=order;
                if(flex.size()<=4){
                    std::vector<size_t> perm=flex;
                    std::sort(perm.begin(),perm.end());
                    do{
                        auto cand=order;
                        for(size_t k=0;k<flex.size();++k)cand[flex[k]]=order[perm[k]];
                        auto score=evalOrder(cand);
                        if(score<bestScore){bestScore=score;bestOrder=std::move(cand);}
                    }while(std::next_permutation(perm.begin(),perm.end()));
                }else{
                    for(size_t pos:flex){
                        if(!shortGoals.contains(order[pos].first) || pos==flex.front())continue;
                        auto cand=order;
                        auto moved=cand[pos];
                        cand.erase(cand.begin()+pos);
                        cand.insert(cand.begin()+flex.front(),moved);
                        auto score=evalOrder(cand);
                        if(score<bestScore){bestScore=score;bestOrder=std::move(cand);}
                    }
                }
                order=std::move(bestOrder);
            }
        }
        int remaining=80;
        for(auto [id,n]:order){
            std::wstring mgroup=L"M:"+std::to_wstring(id);
            int count=n-std::min(n,s.lookup(id).owned.value_or(0));
            auto label=entries.contains(id)?name(id):pins.labels.contains(id)?wide(pins.labels.at(id)):name(id);
            const auto& status=roster.bySpecies[id];
            bool loadout=pins.monsterSkills.contains(id) && !pins.monsterSkills.at(id).empty();
            auto& row=training.emplace_back();
            row.target=id;row.title=label;row.total=n;row.unknown=!s.lookup(id).owned;
            row.done=loadout?status.complete:n-count;
            if(row.unknown)row.detail=L"数量未知，请核对牧场";
            else if(row.complete())row.detail=loadout?L"每只目标都已掌握指定技能":L"已达到目标数量";
            else if(count)row.detail=L"还需 "+std::to_wstring(count)+L" 只";
            else if(status.nextUid){
                row.skill=status.nextSkill;
                row.detail=L"#"+std::to_wstring(status.nextUid)+L"  ·  待学习或核对「"+status.nextSkill+L"」";
            }else row.detail=L"已有 "+std::to_wstring(n)+L" 只，请核对个体技能";
            if(!count){
                if(loadout)tips[lines.size()]=row.detail;
                pushLine((row.complete()?L"已达标   ":L"数量已够   ")+label,mgroup);
                continue;
            }
            if(entries.contains(id))links[lines.size()]=id;
            std::wstring goalLine=(id==priority?L"优先  ":L"目标  ")+label+L" × "+std::to_wstring(count);
            std::wstring btip;
            if(auto bit=pins.monsterSkills.find(id);bit!=pins.monsterSkills.end() && !bit->second.empty()){
                btip=L"配招：";
                for(size_t k=0;k<bit->second.size();++k)btip+=(k?L" / ":L"")+bit->second[k];
            }
            if(!s.lookup(id).owned)btip=btip.empty()?L"未同步库存，按缺料估算":btip+L"  ·  未同步库存";
            if(!btip.empty())tips[lines.size()]=std::move(btip);
            pushLine(goalLine,mgroup);
            auto first=plan.steps.size();
            auto old=plan.missing;
            auto usedBefore=plan.used;
            auto oldFamilies=plan.families;
            const auto start=lines.size();
            activeGoal=id;
            for(int i=0;i<count;++i){
                if(remaining--<=0){plan.limited=true;pushLine(L"本次只展开前 80 只",mgroup);break;}
                budget=350;std::set<Species> path;
                solve(id,s,plan,path,0);
            }
            activeGoal=0;
            for(auto [x,num]:plan.used)if(num>usedBefore[x])
                parentAllocations[id][x]=num-usedBefore[x];
            for(auto [x,num]:plan.missing)if(num>old[x]){
                if(entries.contains(x)){
                    links[lines.size()]=x;
                    auto& info=entries.at(x);
                    std::wstring tip;
                    if(!info.locations.empty()){
                        auto location=info.locations.front();
                        tip=location;
                        auto split=location.find(L" · ");
                        if(split!=std::wstring::npos && !location.starts_with(L"通关"))location.erase(0,split+3);
                        if(fieldHint.empty() && s.lookup(x).owned)fieldHint=name(x)+L" · "+location;
                    }
                    else if(!info.notice.empty())tip=info.notice;
                    if(synergyNotes.contains(x))
                        tip=(tip.empty()?L"":tip+L"  ·  ")+L"可继承「"+synergyNotes.at(x)+L"」";
                    if(planningKeep(x))tip=L"主力或保留 "+std::to_wstring(planningKeep(x))+L" 只"+(tip.empty()?L"":L"  ·  "+tip);
                    if(!tip.empty())tips[lines.size()]=tip;
                }
                auto prefix=!s.lookup(x).owned?L"请查看牧场   ":
                    preference==3 && entries.contains(x) && !entries.at(x).locations.empty()?L"去驯服   ":L"还缺   ";
                pushLine(prefix+(x==id?label:name(x))+L" × "+std::to_wstring(num-old[x]),mgroup);
                if(entries.contains(x))for(auto& rec:entries.at(x).recipes)if(rec.parents.empty()){
                    pushLine(L"也可用   "+describe(rec),mgroup);break;
                }
            }
            for(auto& [f,qty]:plan.families)if(qty>oldFamilies[f]){
                std::wstring fline=L"还需要 "+std::to_wstring(qty-oldFamilies[f])+L" 只"+family(f)+L"怪物";
                if(familySkillPick.contains(f)){
                    auto [recId,recSkill]=familySkillPick.at(f);
                    links[lines.size()]=recId;
                    tips[lines.size()]=L"可另找"+name(recId)+L"作亲代，核对「"+recSkill+L"」";
                }
                pushLine(fline,mgroup);
            }
            std::wstring candidate;
            for(size_t i=first;i<plan.steps.size();++i){
                auto a=plan.actions[i];
                if(a.stocked && candidate.empty())candidate=L"可直接配种 · "+name(a.result);
                if(synergyNotes.contains(a.result))
                    tips[lines.size()]=L"固有技能  "+synergyNotes.at(a.result);
                pushLine((a.stocked?L"可直接配种  ":L"配种  ")+std::to_wstring(i-first+1)+L".  "+plan.steps[i],mgroup);
            }
            if(lines.size()>start){
                const auto& next=candidate.empty()?lines[start]:candidate;
                if(!row.unknown)row.detail=next;
                if(nextAction.empty())nextAction=next;
            }
        }
        if(sk && !wantedSkills.empty()){
            appendSkills(s,pins,*sk,order,wantedSkills,roster);
            appendSkillProgress(pins);
        }
        for(auto [x,num]:plan.missing){
            int desired=plan.used[x]+num;
            if(pins.counts.contains(x))desired-=pins.counts.at(x);
            if(desired>0)needs.emplace_back(x,desired);
        }
    }
};
}
