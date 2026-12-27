#pragma once
#include "ranch.hpp"
#include "../include/dqm4/catalog.hpp"
#include <functional>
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
    int cost=0;
};
struct SkillNode {
    std::wstring name, requirement;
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
    field::Needs needs;
    std::vector<std::wstring> lines;
    std::map<size_t,Species> links;
    std::map<size_t,std::wstring> tips;
    std::map<Species,size_t> chosen;
    std::map<Species,std::wstring> synergyNotes;
    std::map<std::string,std::pair<Species,std::wstring>> familySkillPick;
    std::map<Species,std::wstring> skillSources;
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
    bool loadProfile(const std::filesystem::path& dir){
        auto sel=loadActiveSelection(dir);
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
        if(!read.data || !read.data->inField)return;
        auto now=GetTickCount64();
        if(now>=checkAt){
            CatalogNames names;
            if(names.read())for(Species i=1;i<619;++i)if(names.label[i][0])bind(i,names.label[i]);
            checkAt=now+1000;
        }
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
        if(!snap)return L"牧场记录不全";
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
        if(unknown)return L"牧场记录不全";
        if(missing)return L"还缺 "+std::to_wstring(missing)+L" 只";
        return rec.parents.size()==4?L"亲代已齐，请确认血统":L"亲代已齐，请确认等级";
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
                    Species pick=0;int bestScore=-1;
                    for(auto& [x,row]:s.inventory){
                        if(!row.owned || *row.owned<=0 || !entries.contains(x) || path.contains(x) || entries.at(x).family!=f)continue;
                        int available=*row.owned-trial.used[x];
                        if(available<=0)continue;
                        bool hasSkill=synergyNotes.contains(x);
                        int score=available+(hasSkill?10000:0);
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
    int sourceStock(const SkillNode& node,const Snapshot& s)const{
        int total=0;
        if(node.kind!=SkillNode::random)
            for(auto id:node.owners)total+=usable(id,s);
        if(hasProfile()){
            for(const auto& u:units){
                if(u.reserved || !u.hasSkill(node.name))continue;
                auto owned=s.lookup(u.species).owned;
                if(owned && *owned<=0)continue;
                bool countedByOwner=node.kind!=SkillNode::random &&
                    std::find(node.owners.begin(),node.owners.end(),u.species)!=node.owners.end() &&
                    usable(u.species,s)>0;
                if(!countedByOwner)++total;
            }
        }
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
    void refresh(const Snapshot& s,const field::Pins& pins,const SkillContext* sk=nullptr){
        auto wantedSkills=pins.allWantedSkills();
        if(!dirty){
            if(previous.size()!=s.inventory.size() || previousSkills!=wantedSkills)dirty=true;
            else for(auto& [id,row]:s.inventory)
                if(!previous.contains(id) || previous.at(id)!=row.owned.value_or(-1)){dirty=true;break;}
            if(!dirty)return;
        }
        previous.clear();for(auto& [id,row]:s.inventory)previous[id]=row.owned.value_or(-1);
        previousSkills=wantedSkills;
        dirty=false;plan={};links.clear();tips.clear();synergyNotes.clear();familySkillPick.clear();skillSources.clear();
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
            for(const auto& key:wantedSkills){
                SkillCounts perGoal;
                countSources(*sk,key,perGoal);
                for(const auto& [leaf,copies]:perGoal)needed[leaf]=std::max(needed[leaf],copies);
            }
            for(const auto& [key,copies]:needed){
                const auto& node=sk->talents.at(key);
                bool stocked=confirmSkill(key,&s).usableCount>=copies || sourceStock(node,s)>=copies;
                for(auto sid:node.owners){
                    if(node.kind!=SkillNode::random)synergyNotes[sid]=key;
                    if(!stocked){
                        auto& label=skillSources[sid];
                        if(!label.empty())label+=L" / ";
                        label+=(node.kind==SkillNode::random?L"随机·":L"")+key;
                    }
                }
            }
            for(const auto& [sid,sname]:synergyNotes){
                if(!entries.contains(sid))continue;
                const auto& fam=entries.at(sid).family;
                auto cur=familySkillPick.find(fam);
                auto scoreOf=[&](Species x){
                    int sc=0;
                    if(usable(x,s)>0)sc+=1000;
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
        for(auto [id,n]:order)plan.used[id]=std::min(n,s.lookup(id).owned.value_or(0));
        // A protected copy can fulfil a collection goal. Block it only once, before
        // solving any goal, so exact parents and family picks share the same limit.
        std::set<Species> protectedSpecies;
        for(auto [id,n]:reserves)if(n>0)protectedSpecies.insert(id);
        if(hasProfile())for(const auto& u:units)if(u.reserved)protectedSpecies.insert(u.species);
        for(auto id:protectedSpecies){
            int held=std::min(reserve(id),s.lookup(id).owned.value_or(0));
            if(held>0)plan.used[id]=std::max(plan.used[id],held);
        }
        int remaining=80;
        for(auto [id,n]:order){
            std::wstring mgroup=L"M:"+std::to_wstring(id);
            int count=n-std::min(n,s.lookup(id).owned.value_or(0));
            auto label=entries.contains(id)?name(id):pins.labels.contains(id)?wide(pins.labels.at(id)):name(id);
            if(!count){pushLine(L"已达标   "+label,mgroup);continue;}
            if(entries.contains(id))links[lines.size()]=id;
            std::wstring goalLine=(id==priority?L"优先   ":L"目标   ")+label+L" × "+std::to_wstring(count)+(s.lookup(id).owned?L"":L"   牧场记录不全");
            if(auto bit=pins.monsterSkills.find(id);bit!=pins.monsterSkills.end() && !bit->second.empty()){
                std::wstring btip=L"配招：";
                for(size_t k=0;k<bit->second.size();++k)btip+=(k?L" / ":L"")+bit->second[k];
                tips[lines.size()]=btip;
            }
            pushLine(goalLine,mgroup);
            auto first=plan.steps.size();
            auto old=plan.missing;
            auto oldFamilies=plan.families;
            const auto start=lines.size();
            for(int i=0;i<count;++i){
                if(remaining--<=0){pushLine(L"本次只展开前 80 只",mgroup);break;}
                budget=350;std::set<Species> path;
                solve(id,s,plan,path,0);
            }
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
                    if(reserve(x))tip=L"保留 "+std::to_wstring(reserve(x))+L" 只"+(tip.empty()?L"":L"  ·  "+tip);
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
                if(a.stocked && candidate.empty())candidate=L"亲代已齐 · "+name(a.result);
                if(synergyNotes.contains(a.result))
                    tips[lines.size()]=L"固有技能  "+synergyNotes.at(a.result);
                pushLine((a.stocked?L"亲代已齐  ":L"配种  ")+std::to_wstring(i-first+1)+L".  "+plan.steps[i],mgroup);
            }
            if(nextAction.empty() && lines.size()>start)
                nextAction=candidate.empty()?lines[start]:candidate;
        }
        // Append skill synthesis routes for all wanted skills
        if(sk && !wantedSkills.empty()){
            for(const auto& sname:wantedSkills){
                auto it=sk->talents.find(sname);
                if(it==sk->talents.end())continue;
                std::wstring sgroup=L"S:"+sname;
                skillGoalLines[lines.size()]=sname;
                std::wstring usage;
                for(const auto& [mid,mlist]:pins.monsterSkills)if(pins.counts.contains(mid)){
                    if(std::find(mlist.begin(),mlist.end(),sname)!=mlist.end())
                        usage+=(usage.empty()?L"配招：":L" / ")+name(mid);
                }
                tips[lines.size()]=usage.empty()?L"点击查看合成步骤":usage+L"  ·  点击切换技能树";
                pushLine(L"技能目标   "+sname,sgroup);
                std::set<std::wstring> visited;
                SkillCounts leafSkills;
                countSources(*sk,sname,leafSkills);
                std::vector<std::wstring> skillSteps;
                std::function<void(const std::wstring&,int)> expand=[&](const std::wstring& cur,int depth){
                    if(depth>5 || visited.contains(cur))return;
                    visited.insert(cur);
                    auto tit=sk->talents.find(cur);
                    if(tit==sk->talents.end())return;
                    const auto& node=tit->second;
                    if(node.inputs.empty())return;
                    const auto& inputs=chosenInputs(node);
                    std::wstring desc;
                    for(const auto& inp:inputs){
                        expand(inp,depth+1);
                        desc+=(desc.empty()?L"":L" × ")+inp;
                    }
                    if(!node.requirement.empty())desc+=L"（"+node.requirement+L"）";
                    skillSteps.push_back(desc+L" → "+cur);
                };
                expand(sname,0);
                for(const auto& [leaf,copies]:leafSkills){
                    auto lit=sk->talents.find(leaf);
                    if(lit==sk->talents.end())continue;
                    const auto& node=lit->second;
                    auto conf=confirmSkill(leaf,&s);
                    if(conf.usableCount>=copies && entries.contains(conf.bestSpecies)){
                        links[lines.size()]=conf.bestSpecies;
                        auto spNote=conf.bestSp>=0?L"  ·  SP "+std::to_wstring(conf.bestSp):L"";
                        auto qty=copies>1?L" ×"+std::to_wstring(copies):L"";
                        tips[lines.size()]=L"已确认掌握  "+leaf+qty+spNote+L"  ·  "+activeLabel();
                        pushLine(L"已确认掌握   "+name(conf.bestSpecies)+L" #"+std::to_wstring(conf.bestUid),sgroup);
                        continue;
                    }
                    Species best=bestSkillOwner(node.owners,s);
                    if(best){
                        links[lines.size()]=best;
                        bool owned=sourceStock(node,s)>=copies;
                        std::wstring loc;
                        if(entries.contains(best) && !entries.at(best).locations.empty())
                            loc=entries.at(best).locations.front();
                        else if(entries.contains(best) && !entries.at(best).notice.empty())
                            loc=entries.at(best).notice;
                        bool chance=node.kind==SkillNode::random;
                        auto qty=copies>1?L" ×"+std::to_wstring(copies):L"";
                        tips[lines.size()]=(chance?L"随机技能  ":L"固有技能  ")+leaf+qty+(loc.empty()?L"":L"  ·  "+loc);
                        pushLine((chance?L"可能持有   ":owned?L"有来源怪   ":reserve(best) && !usable(best,s)?L"另找亲代   ":L"推荐亲代   ")+name(best),sgroup);
                    }else{
                        auto hint=node.requirement.empty()?L"获取途径待核":node.requirement;
                        tips[lines.size()]=hint;
                        pushLine(node.sourceLabel()+L" · "+leaf,sgroup);
                    }
                }
                for(size_t k=0;k<skillSteps.size();++k)
                    pushLine(L"技能 "+std::to_wstring(k+1)+L".  "+skillSteps[k],sgroup);
                if(nextAction.empty() && !skillSteps.empty())nextAction=L"技能 · "+sname;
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
