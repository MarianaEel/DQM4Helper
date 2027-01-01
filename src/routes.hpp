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
    int childPlusMin=0;
};
struct Entry {
    std::string label,family,rank;
    std::vector<Recipe> recipes;
    std::wstring number,notice;
    std::vector<std::wstring> locations;
    std::vector<Species> children;
    bool metalBody=false;
};
struct Plan {
    std::map<Species,int> used,missing;
    // Main-party individuals already counted in 'used'. Only the named
    // successor may inherit them, never a generic family or another wish.
    std::map<uint32_t,Species> upgrades;
    std::vector<std::wstring> steps;
    struct Step {Species result; bool stocked; size_t recipe; Species goal=0,left=0,right=0;
        // A branch is either a prior synthesis step or one concrete inventory copy.
        std::array<int,4> branch{-1,-1,-1,-1};
        std::array<uint32_t,4> uid{};
        std::array<bool,4> held{};
    };
    std::vector<Step> actions;
    std::map<std::string,int> families;
    std::map<std::string,std::multiset<std::string>> familyRanks;
    int unmet=0;
    bool limited=false;
    int cost=0;
};
// Regional restrictions apply only to wild rolls, never to a known individual.
// data/SOURCES.md lists the encounter records for the metal slime.
struct WildSkill {
    static constexpr Species metalSlime=10063;
    static std::wstring_view regions(Species id,std::wstring_view key){
        if(id!=metalSlime)return {};
        if(key==L"弱化防护")return L"枯木地区";
        if(key==L"休息防护")return L"原木地区、大木地区、大树地区";
        if(key==L"电击防护")return L"树冰地区";
        return {};
    }
    static bool possible(Species id,std::wstring_view key,std::wstring_view place){
        const auto areas=regions(id,key);
        if(areas.empty())return true;
        constexpr std::wstring_view gate=L"通关原木地区后";
        if(place.starts_with(gate))place.remove_prefix(gate.size());
        const auto region=place.substr(0,place.find(L" · "));
        const auto pos=areas.find(region);
        return pos!=std::wstring_view::npos && (!pos || areas[pos-1]==L'、') &&
               (pos+region.size()==areas.size() || areas[pos+region.size()]==L'、');
    }
};
struct SkillNode {
    std::wstring name, requirement;
    int requiredSp=0;
    int maxSp=0;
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
    // Pin confirmed carriers first. A repeated ingredient must use a different individual.
    std::map<std::pair<Species,Species>,std::vector<uint32_t>> parentIds;
    void assignParentIds(const TargetRoster& roster){
        parentIds.clear();
        auto taken=roster.retained;
        for(const auto& [key,route]:skillRoutes)for(const auto& [leaf,row]:route.sources)
            for(const auto& pick:row.picks)if(pick.uid && !plan.upgrades.contains(pick.uid) && taken.insert(pick.uid).second && pick.parent)
                parentIds[{pick.goal,pick.species}].push_back(pick.uid);
        if(!hasProfile() || waitingForSave)return;
        for(const auto& [goal,stock]:parentAllocations)for(auto [species,n]:stock){
            auto& ids=parentIds[{goal,species}];
            for(const auto& u:units){
                if(int(ids.size())>=n)break;
                if(u.uid && u.species==species && !TargetRoster::protectedUnit(u) && taken.insert(u.uid).second)
                    ids.push_back(u.uid);
            }
        }
    }
    std::map<std::wstring,SkillRoute> skillRoutes;
    std::map<Species,std::map<std::wstring,SkillRoute>> goalRoutes;
    // Count actual parent slots, not increases in 'used'. The latter can
    // include an extra copy set aside to satisfy a manual species reserve.
    void countParents(const Plan& p,size_t first,ParentStock& stock)const{
        for(size_t j=first;j<p.actions.size();++j){
            const auto& step=p.actions[j];
            const auto& rec=entries.at(step.result).recipes.at(step.recipe);
            for(size_t i=0;i<4;++i)if(step.held[i] && !step.uid[i]){
                Species id=i<rec.parents.size()?rec.parents[i]:i?step.right:step.left;
                ++stock[step.goal][id];
            }
        }
    }
    void bindBranches(){
        std::map<std::pair<Species,Species>,size_t> used;
        for(auto& action:plan.actions){
            const auto& rec=entries.at(action.result).recipes.at(action.recipe);
            for(size_t i=0;i<4;++i)if(action.held[i] && !action.uid[i]){
                Species id=i<rec.parents.size()?rec.parents[i]:i? action.right:action.left;
                auto key=std::make_pair(action.goal,id);
                auto it=parentIds.find(key);
                if(it!=parentIds.end() && used[key]<it->second.size())action.uid[i]=it->second[used[key]++];
            }
        }
    }
    struct Transfer {uint32_t uid;std::wstring skill,target;int sp;};
    std::vector<Transfer> transfers(const Plan::Step& step,size_t slot)const{
        std::vector<Transfer> out;
        if(!goalRoutes.contains(step.goal))return out;
        auto collect=[&](auto&& self,const Plan::Step& current,size_t i)->void{
            if(current.branch[i]>=0){
                const auto& child=plan.actions.at(current.branch[i]);
                for(size_t j=0;j<4;++j)self(self,child,j);
            }else if(auto uid=current.uid[i]){
                for(const auto& [target,route]:goalRoutes.at(step.goal))
                    for(const auto& [leaf,row]:route.sources)for(const auto& pick:row.picks)
                        if(pick.uid==uid && pick.parent && pick.goal==step.goal)
                            out.push_back({uid,leaf,target,pick.sp});
            }
        };
        collect(collect,step,slot);
        return out;
    }
    // Proposals are not inventory. Never count an unverified carrier as learned.
    struct BranchNeed {
        std::wstring skill,target,carry,training,formula;
        Species donor=0;
        uint32_t uid=0;
        bool random=false;
        int generations=0,firstSp=0;
    };
    using BranchNeeds=std::array<std::vector<BranchNeed>,4>;
    std::map<size_t,BranchNeeds> branchNeeds;
    void planInheritance(const SkillContext& sk){
        branchNeeds.clear();
        for(size_t root=0;root<plan.actions.size();++root){
            const auto& action=plan.actions[root];
            if(action.goal!=action.result || !goalRoutes.contains(action.goal))continue;
            const auto& routes=goalRoutes.at(action.goal);
            for(const auto& [target,route]:routes)for(const auto& [leaf,row]:route.sources){
                if(!sk.talents.contains(leaf))continue;
                const auto& node=sk.talents.at(leaf);
                if(node.kind==SkillNode::reward)continue;
                const SkillPick* external=nullptr;
                for(const auto& pick:row.picks)if(!pick.parent){external=&pick;break;}
                if(!row.missing && !row.pending() && !external)continue;
                if(!row.missing && !external && row.pending())for(const auto& pick:row.picks)
                    if(!pick.uid){external=&pick;break;}
                BranchNeed need;
                need.skill=need.carry=leaf;need.target=target;
                need.random=node.kind==SkillNode::random;
                std::vector<Species> donors=node.owners;
                if(external){donors={external->species};need.uid=external->uid;if(need.uid)need.random=false;}
                if(donors.empty())continue;
                std::vector<std::wstring> chain={leaf};
                for(const auto& next:route.steps){
                    const auto& dest=sk.talents.at(next);
                    const auto& inputs=chosenInputs(dest);
                    if(std::find(inputs.begin(),inputs.end(),chain.back())==inputs.end())continue;
                    if(chain.size()==1)need.firstSp=dest.requiredSp;
                    if(dest.requiredSp>0)need.training+=std::to_wstring(dest.requiredSp)+L" SP → ";
                    else if(inputs.size()>1)need.training+=L"组合 → ";
                    need.training+=next+L"  ";
                    chain.push_back(next);
                }
                using Edge=std::pair<size_t,size_t>;
                std::vector<Edge> path,best;
                int scoreBest=INT_MIN,extraBest=0;
                std::wstring formulaBest;
                auto search=[&](auto&& self,size_t idx)->void{
                    const auto& step=plan.actions[idx];
                    const auto& rec=entries.at(step.result).recipes.at(step.recipe);
                    size_t slots=std::max<size_t>(2,rec.parents.size());
                    for(size_t i=0;i<slots;++i){
                        auto& jobs=branchNeeds[idx][i];
                        auto held=transfers(step,i);
                        if(jobs.size()+held.size()>=3 || step.uid[i])continue;
                        path.emplace_back(idx,i);
                        if(step.branch[i]>=0)self(self,size_t(step.branch[i]));
                        else{
                            Species id=i<rec.parents.size()?rec.parents[i]:i?step.right:step.left;
                            const auto& familyName=i?rec.b:rec.a;
                            for(auto donor:donors){
                                if(!entries.contains(donor))continue;
                                const auto& d=entries.at(donor);
                                auto consider=[&](int extra,const std::wstring& formula){
                                    int length=int(path.size())+extra;
                                    int score=std::min(int(chain.size())-1,length)*20000-length*600+
                                        (!d.locations.empty()?300:0)-rankScore(d.rank)*5-
                                        materialPenalty(donor,external && external->uid)*8;
                                    for(auto [a,b]:path)score-=int(branchNeeds[a][b].size()+transfers(plan.actions[a],b).size())*1500;
                                    if(score<=scoreBest)return;
                                    scoreBest=score;best=path;need.donor=donor;extraBest=extra;formulaBest=formula;
                                };
                                if(!jobs.empty() && jobs.front().donor!=donor)continue;
                                Species mateId=i?step.left:step.right;
                                if(id==donor || (!id && familyName==d.family &&
                                   (!rec.parents.empty() || !mateId || entries.at(mateId).rank==rec.rank || d.rank==rec.rank)))consider(0,L"");
                                if(!id || step.held[i] || !entries.contains(id) || !jobs.empty())continue;
                                const auto& recipes=entries.at(id).recipes;
                                for(size_t ri=0;ri<recipes.size();++ri){
                                    if(chosen.contains(id) && chosen.at(id)!=ri)continue;
                                    const auto& r=recipes[ri];
                                    if(r.parents.size()==4)continue;
                                    if(std::find(r.parents.begin(),r.parents.end(),donor)==r.parents.end() &&
                                        r.a!=d.family && r.b!=d.family)continue;
                                    std::wstring pair=describe(r);
                                    if(r.parents.empty()){
                                        auto mate=r.a==d.family?r.b:r.a;
                                        pair=name(donor)+L" × "+(d.rank==r.rank?L"":wide(r.rank)+L" 级")+family(mate);
                                    }else if(r.parents.size()==1 && r.parents.front()!=donor)
                                        pair=name(r.parents.front())+L" × "+name(donor);
                                    if(!r.condition.empty())pair+=L" "+r.condition;
                                    consider(1,pair+L" → "+name(id));
                                }
                            }
                        }
                        path.pop_back();
                    }
                };
                search(search,root);
                if(best.empty())continue;
                need.formula=formulaBest;
                need.generations=std::max(0,int(chain.size())-1-int(best.size())-extraBest);
                int depth=extraBest;
                for(auto it=best.rbegin();it!=best.rend();++it,++depth){
                    need.carry=chain[std::min(size_t(depth),chain.size()>1?chain.size()-2:size_t(0))];
                    branchNeeds[it->first][it->second].push_back(need);
                }
            }
        }
    }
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
    // These are relative planning costs, not capture rates. A confirmed spare is
    // cheaper than another hunt, but still a poor choice for a generic family slot.
    bool precious(Species id)const{
        auto it=entries.find(id);
        return it!=entries.end() && it->second.metalBody;
    }
    int materialPenalty(Species id,bool owned)const{
        return precious(id)?(owned?32:128):0;
    }
    bool load(const std::filesystem::path& path){
        std::ifstream species(path/L"species.tsv"),recipes(path/L"recipes.tsv");
        if(!species || !recipes)return false;
        entries.clear();byName.clear();
        Species id;Entry e;
        while(species>>id>>e.label>>e.family>>e.rank){
            entries[id+offset]=e;byName[e.label]=id+offset;
        }
        // Use the actual trait, never a name substring (e.g. Metal Hunter).
        std::ifstream traits(path/L"stats.tsv");
        for(std::string line;std::getline(traits,line);){
            std::istringstream row(line);
            if(!(row>>id) || !entries.contains(id+offset))continue;
            std::string cell;
            while(row>>cell)if(cell=="金属身躯"){entries.at(id+offset).metalBody=true;break;}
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
                if(entry.notice.starts_with(L"需通关"))rec.condition=entry.notice;
                else if(limit && rec.parents.size()==2 && rec.parents[0]==rec.parents[1]){
                    rec.childPlusMin=limit;
                    rec.condition=L"配种后 ≥ +"+std::to_wstring(limit);
                }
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
    bool matches(const Recipe& r,Species a,Species b)const{
        if(!entries.contains(a) || !entries.contains(b))return false;
        auto ordered=[&](Species x,Species y){
            const auto& l=entries.at(x);const auto& v=entries.at(y);
            if(r.parents.empty())return l.family==r.a && v.family==r.b && (l.rank==r.rank || v.rank==r.rank);
            if(r.parents.front()!=x)return false;
            return r.parents.size()==1?v.family==r.b:r.parents.size()==2 && r.parents[1]==y;
        };
        return ordered(a,b) || ordered(b,a);
    }
    // Try both placements of the exact rank. A missing side remains a requirement.
    template<class Score>
    std::pair<Species,Species> familyPair(const Recipe& r,Score score)const{
        std::pair<Species,Species> best{};
        int bestCount=-1,bestValue=INT_MIN;
        for(int ranked=0;ranked<2;++ranked){
            Species pair[2]{};int count=0,value=0;
            for(int side:{ranked,1-ranked}){
                int high=INT_MIN;
                for(const auto& [id,e]:entries){
                    if(e.family!=(side?r.b:r.a) || (side==ranked && e.rank!=r.rank))continue;
                    int v=score(id,pair[1-side]);
                    if(v>high){high=v;pair[side]=id;}
                }
                if(pair[side]){++count;value+=high;}
            }
            if(count>bestCount || (count==bestCount && value>bestValue)){
                best={pair[0],pair[1]};bestCount=count;bestValue=value;
            }
        }
        return best;
    }
    std::wstring describe(const Recipe& r)const{
        if(r.parents.empty())return family(r.a)+L" × "+family(r.b)+L" · 至少一方为 "+wide(r.rank)+L" 级";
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
        if(rec.parents.empty()){
            bool unknown=false;
            auto [left,right]=familyPair(rec,[&](Species id,Species other){
                auto owned=snap->lookup(id).owned;
                if(!owned)unknown=true;
                return owned.value_or(0)>planningKeep(id)+int(other==id)?1:INT_MIN;
            });
            if(left && right)return L"阶级符合，请确认双亲满 Lv.10";
            if((left || right) && entries.at(left?left:right).rank==rec.rank)return L"还缺 1 只";
            return (unknown?L"库存待核 · ":L"材料不足 · ")+std::wstring(L"一方须为 ")+wide(rec.rank)+L" 级";
        }
        std::map<Species,int> remaining;
        int missing=0;bool unknown=false;
        for(auto id:rec.parents){
            if(!remaining.contains(id)){
                auto owned=snap->lookup(id).owned;
                if(!owned)unknown=true;
                remaining[id]=std::max(0,owned.value_or(0)-planningKeep(id));
            }
            if(--remaining[id]<0)++missing;
        }
        for(const auto& f:{rec.a,rec.b})if(!f.empty()){
            bool found=false,partial=false;
            for(auto& [id,entry]:entries)if(entry.family==f){
                auto owned=snap->lookup(id).owned;
                if(!owned){partial=true;continue;}
                if(!remaining.contains(id))remaining[id]=std::max(0,*owned-planningKeep(id));
                if(remaining[id]>0){--remaining[id];found=true;break;}
            }
            if(!found){unknown|=partial;++missing;}
        }
        if(unknown)return L"未同步库存";
        if(missing)return L"还缺 "+std::to_wstring(missing)+L" 只";
        return rec.parents.size()==4?L"材料已齐，请确认四祖组合":L"材料已齐，请确认满 Lv.10";
    }
    // Reuse a main member for a named, immediate upgrade. A family wildcard
    // is never enough: this individual must bring a requested tree or advance
    // in its own family. An explicit lock / independent wish always wins.
    int upgradeValue(const Individual& u,Species target,const std::vector<std::wstring>& skills,
                     const Snapshot& snap,const std::map<Species,int>& wishes)const{
        if(!hasProfile() || waitingForSave || !u.synced || !u.uid || u.party!=1 || u.locked() ||
           u.species==target || !entries.contains(u.species) || !entries.contains(target) ||
           (wishes.contains(u.species) && wishes.at(u.species)>0))return 0;
        if(snap.lookup(u.species).owned.value_or(0)<=planningKeep(u.species,-int(u.needsConsent())))return 0;
        const auto& from=entries.at(u.species);const auto& to=entries.at(target);
        int score=int(from.family==to.family && rankScore(from.rank)<rankScore(to.rank));
        for(auto& key:skills)if(u.hasSkill(key))score+=1000+std::max(0,u.skillSp(key));
        return score;
    }
    void solve(Species id,const Snapshot& s,Plan& p,std::set<Species>& path,int depth){
        if(s.lookup(id).owned.value_or(0)>p.used[id]){
            ++p.used[id];if(depth)p.cost+=materialPenalty(id,true);return;
        }
        auto need=[&]{
            ++p.unmet;++p.missing[id];p.cost+=preference==1?3:preference==2?100:12;
            if(depth)p.cost+=materialPenalty(id,false);
        };
        if(depth>=8 || budget<=0 || !entries.contains(id) || path.contains(id)){need();return;}
        if(preference==3 && !chosen.contains(id) && !entries.at(id).locations.empty()){need();return;}
        --budget;path.insert(id);
        std::optional<Plan> best;
        int bestCarry=0;
        static const std::vector<std::wstring> none;
        const auto& wanted=previousBindings.contains(id)?previousBindings.at(id):none;
        auto& recipes=entries.at(id).recipes;
        for(size_t ri=0;ri<recipes.size();++ri){
            if(chosen.contains(id) && chosen.at(id)!=ri)continue;
            auto& rec=recipes[ri];
            if(rec.parents.empty() && depth && !chosen.contains(id))continue;
            if(std::any_of(rec.parents.begin(),rec.parents.end(),[&](Species x){return path.contains(x);}))continue;
            Plan trial=p;
            Plan::Step action{id,false,ri,activeGoal};
            int carry=0;
            for(size_t slot=0;slot<rec.parents.size();++slot){
                Species x=rec.parents[slot];
                if(!depth && id==activeGoal && rec.parents.size()<=2 && rec.condition.empty()){
                    const Individual* upgrade=nullptr;int high=0;
                    for(auto& u:units)if(u.species==x && !trial.upgrades.contains(u.uid)){
                        int score=upgradeValue(u,id,wanted,s,previousCounts);
                        if(score>high){high=score;upgrade=&u;}
                    }
                    if(upgrade && upgrade->needsConsent() && reserves.contains(x) && reserves.at(x)>0){
                        // A member counted toward a manual minimum needs a
                        // replacement from free stock when it advances.
                        int prior=0;
                        for(auto [uid,owner]:trial.upgrades)
                            if(auto v=findUnit(uid);v && v->species==x)++prior;
                        if(fillsReserve(x,prior)){
                            if(s.lookup(x).owned.value_or(0)>trial.used[x])++trial.used[x];
                            else upgrade=nullptr;
                        }
                    }
                    if(upgrade && upgrade->needsConsent()){
                        trial.upgrades[upgrade->uid]=id;
                        action.uid[slot]=upgrade->uid;action.held[slot]=true;carry+=high;
                        continue;
                    }
                    if(upgrade && s.lookup(x).owned.value_or(0)>trial.used[x])carry+=high;
                }
                auto before=trial.actions.size();
                int stock=trial.used.contains(x)?trial.used.at(x):0;
                solve(x,s,trial,path,depth+1);
                if(trial.actions.size()>before)action.branch[slot]=int(trial.actions.size())-1;
                else action.held[slot]=trial.used.contains(x) && trial.used.at(x)>stock;
            }
            std::wstring description=describe(rec);
            Species left=0,right=0;
            if(!rec.b.empty()){
                auto score=[&](Species x,Species other){
                    int available=s.lookup(x).owned.value_or(0)-(trial.used.contains(x)?trial.used.at(x):0)-int(x==other);
                    if(available<=0 || path.contains(x))return INT_MIN;
                    bool ownSkill=activeGoal && goalSynergy.contains(activeGoal) && goalSynergy.at(activeGoal).contains(x);
                    bool otherSkill=!ownSkill && synergyNotes.contains(x);
                    return std::min(available,100)+(ownSkill?10000:otherSkill?-5000:0)-materialPenalty(x,true)*8;
                };
                if(rec.parents.empty()){
                    std::tie(left,right)=familyPair(rec,score);
                    if(left)++trial.used[left];
                    if(!left || !right){
                        Species held=left?left:right;
                        if(held && entries.at(held).rank!=rec.rank)trial.familyRanks[left?rec.b:rec.a].insert(rec.rank);
                    }
                }else{
                    left=rec.parents.front();int high=INT_MIN;
                    for(const auto& [x,row]:s.inventory)if(entries.contains(x) && entries.at(x).family==rec.b){
                        int v=score(x,0);
                        if(v>high){high=v;right=x;}
                    }
                }
                if(left && rec.parents.empty())trial.cost+=materialPenalty(left,true);
                if(right){++trial.used[right];trial.cost+=materialPenalty(right,true);}
                auto request=[&](const std::string& f){
                    ++trial.families[f];++trial.unmet;
                    trial.cost+=(preference==1?3:preference==2?100:12)+3;
                };
                if(!left)request(rec.a);
                if(!right)request(rec.b);
                description=(left?name(left):family(rec.a))+L" × "+(right?name(right):family(rec.b));
                if(rec.parents.empty()){description+=L"（至少一方为 "+wide(rec.rank)+L" 级）";trial.cost+=6;}
            }
            trial.cost+=rec.parents.size()==4?3:1;
            action.stocked=trial.unmet==p.unmet && trial.steps.size()==p.steps.size();
            action.left=left;action.right=right;
            if(!rec.b.empty()){
                if(rec.parents.empty())action.held[0]=left!=0;
                action.held[1]=right!=0;
            }
            trial.actions.push_back(action);
            if(!rec.condition.empty())description+=L"   "+rec.condition;
            trial.steps.push_back(description+L" → "+name(id));
            if(!best || carry>bestCarry || (carry==bestCarry && trial.cost<best->cost)){
                best=std::move(trial);bestCarry=carry;
            }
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
        return std::max(0,score-materialPenalty(oid,usable(oid,s)>0)*4);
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
    bool fillsReserve(Species id,int prior)const{
        return reserves.contains(id) && reserves.at(id)>0 && planningKeep(id,-prior)==planningKeep(id,-prior-1);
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
                       const std::map<Species,int>* ownerDemand=nullptr,int newCopies=0)const{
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
            if(newCopies>0 && node.kind==SkillNode::basic &&
               std::find(node.owners.begin(),node.owners.end(),goal)!=node.owners.end()){
                int provided=std::min(count,newCopies);
                row.innate+=provided;
                count-=provided;
            }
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
    // Pair only two bound siblings, never two arbitrary leaves of a monster tree.
    // Standalone skill wishes may use a second unclaimed donor after all primary
    // allocations. It must be available under the same roster and reserve limits.
    void fundEvolutions(SkillPool& pool,const SkillContext& sk){
        std::map<uint32_t,int> spare,earned;
        for(auto& [name,route]:skillRoutes)for(auto& step:route.steps){
            const auto& rule=sk.talents.at(step);
            if(rule.inputs.size()!=1 || rule.requiredSp<=0 || route.sources.at(step).expanded!=1)continue;
            const auto& key=rule.inputs.front();
            auto& source=route.sources.at(key);
            if(source.picks.size()!=1 || source.missing || source.expanded)continue;
            const auto pick=source.picks.front();
            const auto* a=findUnit(pick.uid);
            if(!a || a->protectedParent() || pick.sp<0 || pick.sp>=rule.requiredSp)continue;
            const Individual* b=nullptr;
            if(pick.parent){
                for(const auto& action:plan.actions)if(action.goal==pick.goal &&
                    entries.at(action.result).recipes.at(action.recipe).parents.size()<=2){
                    if(action.uid[0]==a->uid)b=findUnit(action.uid[1]);
                    else if(action.uid[1]==a->uid)b=findUnit(action.uid[0]);
                    if(b)break;
                }
            }else if(!pick.goal && pick.sp+std::max(0,a->unspentSp)<rule.requiredSp){
                for(auto u:pool.carriers[key]){
                    if(pool.taken.contains(u->uid) || pool.free[u->species]<=0 || precious(u->species) || u->skillSp(key)<0)continue;
                    auto rank=[&](auto unit){
                        return std::pair(unit->skillSp(key)+std::max(0,unit->unspentSp),unit->skillSp(key));
                    };
                    if(!b || rank(u)>rank(b))b=u;
                }
            }
            if(!b || b->uid==a->uid || b->protectedParent() || b->skillSp(key)<0 || b->hasSkill(step))continue;
            if(!pick.goal){pool.taken.insert(b->uid);--pool.free[b->species];}
            SkillPick mate{b->species,pick.goal,b->uid,b->skillSp(key),1,pick.parent,pick.parent};
            source.picks.push_back(mate);
            auto& both=route.joint[step];
            both.input=key;both.uid={a->uid,b->uid};both.goal=rule.requiredSp;both.total=pick.sp+mate.sp;
            both.known=a->unspentSp>=0 && b->unspentSp>=0;
            ParentPoints bill(spare.try_emplace(a->uid,a->unspentSp).first->second,
                              spare.try_emplace(b->uid,b->unspentSp).first->second);
            bill.trained={earned[a->uid],earned[b->uid]};
            auto split=bill.spend(both.gap(),3);
            for(int side=0;side<2;++side){
                both.target[side]=(side?mate.sp:pick.sp)+split.add(side);
                spare[both.uid[side]]=bill.free[side];earned[both.uid[side]]=bill.trained[side];
            }
            if(pick.goal){
                auto& local=goalRoutes.at(pick.goal).at(name);
                local.sources.at(key).picks.push_back(mate);local.joint[step]=both;
            }
        }
    }
    void appendSkills(const Snapshot& s,const field::Pins& pins,const SkillContext& sk,
                      const field::Needs& order,const std::vector<std::wstring>& wanted,const TargetRoster& roster){
        SkillPool pool(*this,s,roster,plan.used,parentAllocations,plan.upgrades);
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
            for(const auto& key:pins.monsterSkills.at(id)){
                auto& part=goalRoutes[id][key];
                allocateSkill(sk,pool,id,part,key,n,0,&gset,&remainingDemand,&ownerDemand,n-s.lookup(id).owned.value_or(0));
                auto& all=skillRoutes[key];
                all.requested+=part.requested;
                for(const auto& step:part.steps)if(std::find(all.steps.begin(),all.steps.end(),step)==all.steps.end())all.steps.push_back(step);
                for(const auto& [leaf,src]:part.sources){
                    auto& dst=all.sources[leaf];
                    dst.missing+=src.missing;dst.expanded+=src.expanded;dst.onTarget+=src.onTarget;dst.innate+=src.innate;
                    dst.picks.insert(dst.picks.end(),src.picks.begin(),src.picks.end());
                }
            }
        }
        for(const auto& key:wanted)if(!skillRoutes.contains(key))
            allocateSkill(sk,pool,0,skillRoutes[key],key,1,0,nullptr,&remainingDemand,&ownerDemand);
        assignParentIds(roster);bindBranches();
        fundEvolutions(pool,sk);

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
                if(row.innate)add(L"目标自带   "+leaf+qty(row.innate),L"获得新目标时保留此技能，无需另抓来源怪");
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
                    if(chance && !WildSkill::regions(best,leaf).empty()){
                        loc=WildSkill::regions(best,leaf);
                        for(const auto& spot:e.locations)if(WildSkill::possible(best,leaf,spot)){loc=spot;break;}
                    }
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
                if(auto it=route.joint.find(step);it!=route.joint.end()){
                    const auto& both=it->second;
                    desc=both.input+L"  "+both.progress();
                    if(route.nextTraining.empty())route.nextTraining=L"#"+std::to_wstring(both.uid[0])+L" + #"+
                        std::to_wstring(both.uid[1])+L"  "+both.progress();
                }else if(node.requiredSp>0 && node.inputs.size()==1 && route.sources.at(step).expanded==1){
                    const auto& input=route.sources.at(node.inputs.front());
                    if(input.picks.size()==1 && !input.expanded && !input.missing && input.picks.front().sp>=0){
                        const auto& pick=input.picks.front();
                        int gap=node.requiredSp-pick.sp;
                        auto progress=gap>0?L"还差 "+std::to_wstring(gap)+L" SP，可由同技能双亲合计":std::wstring(L"已满足 SP 条件");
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
        parentAllocations.clear();skillRoutes.clear();goalRoutes.clear();fieldSkillNeeds.clear();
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
                    return sc-materialPenalty(x,s.lookup(x).owned.value_or(0)>planningKeep(x))*4;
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
                    auto first=sim.actions.size();
                    activeGoal=id;
                    for(int i=0;i<count;++i){
                        if(lim--<=0)break;
                        budget=350;std::set<Species> path;
                        solve(id,s,sim,path,0);
                    }
                    activeGoal=0;
                    if(shortGoals && sim.unmet>unmetBefore)shortGoals->insert(id);
                    countParents(sim,first,simParents);
                }
                int skillMissing=0;
                if(sk && !wantedSkills.empty()){
                    SkillPool pool(*this,s,roster,sim.used,simParents,sim.upgrades);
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
                            allocateSkill(*sk,pool,id,sroutes[key],key,n,0,&gset,&rem,&odem,n-s.lookup(id).owned.value_or(0));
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
            auto firstAction=plan.actions.size();
            auto oldFamilies=plan.families;
            const auto start=lines.size();
            activeGoal=id;
            for(int i=0;i<count;++i){
                if(remaining--<=0){plan.limited=true;pushLine(L"本次只展开前 80 只",mgroup);break;}
                budget=350;std::set<Species> path;
                solve(id,s,plan,path,0);
            }
            activeGoal=0;
            countParents(plan,firstAction,parentAllocations);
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
                    if(planningKeep(x))tip=L"队伍保护或保留 "+std::to_wstring(planningKeep(x))+L" 只"+(tip.empty()?L"":L"  ·  "+tip);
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
                if(plan.familyRanks.contains(f))fline+=L" · 需 "+wide(*plan.familyRanks.at(f).begin())+L" 级";
                else if(familySkillPick.contains(f)){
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
        }else{assignParentIds(roster);bindBranches();}
        branchNeeds.clear();
        if(sk && !goalRoutes.empty()){
            planInheritance(*sk);
            for(const auto& [index,branches]:branchNeeds){
                const auto& step=plan.actions[index];
                if(step.goal!=step.result)continue;
                for(size_t slot=0;slot<branches.size();++slot)for(const auto& job:branches[slot]){
                    auto side=entries.at(step.result).recipes.at(step.recipe).parents.size()==4?
                        std::to_wstring(slot+1)+L"号":std::wstring(slot?L"右支":L"左支");
                    auto group=L"M:"+std::to_wstring(step.goal);
                    auto hint=job.formula.empty()?L"选留 "+job.carry:job.formula;
                    links[lines.size()]=job.donor;
                    tips[lines.size()]=hint;
                    pushLine(side+L" · "+name(job.donor)+L" · "+job.skill+(job.random?L"（随机）":L""),group);
                    if(!job.training.empty())pushLine(side+L" · "+job.skill+L"  "+job.training,group);
                }
            }
        }
        for(auto [x,num]:plan.missing){
            int desired=plan.used[x]+num;
            if(pins.counts.contains(x))desired-=pins.counts.at(x);
            if(desired>0)needs.emplace_back(x,desired);
        }
    }
};
}
