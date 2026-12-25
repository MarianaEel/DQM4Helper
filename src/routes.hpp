#pragma once
#include "pins.hpp"
#include "../include/dqm4/catalog.hpp"
#include <functional>
#include <set>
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
    struct Step {Species result; bool stocked;};
    std::vector<Step> actions;
    std::map<std::string,int> families;
    int unmet=0;
    int cost=0;
};
struct SkillNode {
    std::wstring name, requirement;
    int kind=0; // 0=none, 1=evolve, 2=combine, 3=anyOf
    std::vector<std::wstring> inputs;
    std::vector<Species> owners;
};
struct SkillContext {
    std::map<Species,std::wstring> innate;
    std::map<std::wstring,SkillNode> talents;
};
struct Book {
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
    std::vector<std::wstring> lineGroup;
    std::wstring nextAction,fieldHint;
    int preference=0,budget=0;
    Species priority=0;
    bool dirty=true;
    ULONGLONG checkAt=0;
    std::map<Species,int> previous;
    std::vector<std::wstring> previousSkills;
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
        if(!snap)return L"待核库存";
        std::map<Species,int> remaining;
        int missing=0;bool unknown=false;
        for(auto id:rec.parents){
            if(!remaining.contains(id)){
                auto owned=snap->lookup(id).owned;
                if(!owned)unknown=true;
                remaining[id]=owned.value_or(0);
            }
            if(--remaining[id]<0)++missing;
        }
        for(const auto& f:{rec.a,rec.b})if(!f.empty()){
            bool found=false,partial=false;
            for(auto& [id,entry]:entries)if(entry.family==f){
                auto owned=snap->lookup(id).owned;
                if(!owned){partial=true;continue;}
                if(!remaining.contains(id))remaining[id]=*owned;
                if(remaining[id]>0){--remaining[id];found=true;break;}
            }
            if(!found){unknown|=partial;++missing;}
        }
        if(unknown)return L"待核库存";
        if(missing)return L"还缺 "+std::to_wstring(missing)+L" 只";
        return rec.parents.size()==4?L"数量齐 · 核对血统":L"数量齐 · 核对等级";
    }
    void solve(Species id,const Snapshot& s,Plan& p,std::set<Species>& path,int depth,
               const SkillContext* sk=nullptr,const std::set<std::wstring>* neededSkills=nullptr){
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
            for(auto x:rec.parents)solve(x,s,trial,path,depth+1,sk,neededSkills);
            std::wstring description=describe(rec);
            if(!rec.b.empty()){
                auto choose=[&](const std::string& f)->Species{
                    Species pick=0;int bestScore=-1;
                    for(auto& [x,row]:s.inventory){
                        if(!row.owned || *row.owned<=0 || !entries.contains(x) || path.contains(x) || entries.at(x).family!=f)continue;
                        int available=*row.owned-trial.used[x];
                        if(available<=0)continue;
                        bool hasSkill=sk && neededSkills && sk->innate.contains(x) && neededSkills->contains(sk->innate.at(x));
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
            trial.actions.push_back({id,trial.unmet==p.unmet && trial.steps.size()==p.steps.size()});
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
        if(s.lookup(oid).owned.value_or(0)>0)score+=1000;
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

        // Collect all needed skills (targets + recursive prerequisites) for synergy & radar highlight
        std::set<std::wstring> neededSkills;
        if(sk && !wantedSkills.empty()){
            std::function<void(const std::wstring&,int)> collect=[&](const std::wstring& name,int depth){
                if(depth>6 || name.empty() || neededSkills.contains(name))return;
                neededSkills.insert(name);
                auto it=sk->talents.find(name);
                if(it==sk->talents.end())return;
                for(const auto& inp:it->second.inputs)collect(inp,depth+1);
            };
            for(const auto& w:wantedSkills)collect(w,0);
            for(const auto& [sid,sname]:sk->innate){
                if(neededSkills.contains(sname)){
                    synergyNotes[sid]=sname;
                    if(s.lookup(sid).owned.value_or(0)<=0)skillSources[sid]=sname;
                }
            }
            for(const auto& [sid,sname]:synergyNotes){
                if(!entries.contains(sid))continue;
                const auto& fam=entries.at(sid).family;
                auto cur=familySkillPick.find(fam);
                auto scoreOf=[&](Species x){
                    int sc=0;
                    if(s.lookup(x).owned.value_or(0)>0)sc+=1000;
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
        int remaining=80;
        for(auto [id,n]:order){
            std::wstring mgroup=L"M:"+std::to_wstring(id);
            int count=n-std::min(n,s.lookup(id).owned.value_or(0));
            auto label=entries.contains(id)?name(id):pins.labels.contains(id)?wide(pins.labels.at(id)):name(id);
            if(!count){pushLine(L"已达标   "+label,mgroup);continue;}
            if(entries.contains(id))links[lines.size()]=id;
            std::wstring goalLine=(id==priority?L"优先   ":L"目标   ")+label+L" × "+std::to_wstring(count)+(s.lookup(id).owned?L"":L"   库存待核");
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
                solve(id,s,plan,path,0,sk,&neededSkills);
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
                        tip=(tip.empty()?L"":tip+L"  ·  ")+L"顺路带："+synergyNotes.at(x);
                    if(!tip.empty())tips[lines.size()]=tip;
                }
                auto prefix=!s.lookup(x).owned?L"待核库存   ":
                    preference==3 && entries.contains(x) && !entries.at(x).locations.empty()?L"去驯服   ":L"需取得   ";
                pushLine(prefix+(x==id?label:name(x))+L" × "+std::to_wstring(num-old[x]),mgroup);
                if(entries.contains(x))for(auto& rec:entries.at(x).recipes)if(rec.parents.empty()){
                    pushLine(L"可查系别   "+describe(rec),mgroup);break;
                }
            }
            for(auto& [f,qty]:plan.families)if(qty>oldFamilies[f]){
                std::wstring fline=L"需补系别   "+family(f)+L" × "+std::to_wstring(qty-oldFamilies[f])+L"   核对阶级与库存";
                if(familySkillPick.contains(f)){
                    auto [recId,recSkill]=familySkillPick.at(f);
                    links[lines.size()]=recId;
                    tips[lines.size()]=L"推荐顺路用 "+name(recId)+L"（自带 "+recSkill+L"）";
                }
                pushLine(fline,mgroup);
            }
            std::wstring candidate;
            for(size_t i=first;i<plan.steps.size();++i){
                auto a=plan.actions[i];
                if(a.stocked && candidate.empty())candidate=L"数量齐 · "+name(a.result);
                if(synergyNotes.contains(a.result))
                    tips[lines.size()]=L"顺路带出技能："+synergyNotes.at(a.result);
                pushLine((a.stocked?L"数量齐  ":L"计划  ")+std::to_wstring(i-first+1)+L".  "+plan.steps[i],mgroup);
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
                tips[lines.size()]=usage.empty()?L"独立技能愿望  ·  点击切换技能树":usage+L"  ·  点击切换技能树";
                pushLine(L"技能目标   "+sname,sgroup);
                std::set<std::wstring> visited;
                std::vector<std::wstring> leafSkills;
                std::vector<std::wstring> skillSteps;
                std::function<void(const std::wstring&,int)> expand=[&](const std::wstring& cur,int depth){
                    if(depth>5 || visited.contains(cur))return;
                    visited.insert(cur);
                    auto tit=sk->talents.find(cur);
                    if(tit==sk->talents.end())return;
                    const auto& node=tit->second;
                    if(node.inputs.empty()){
                        leafSkills.push_back(cur);
                        return;
                    }
                    if(node.kind==3){
                        std::vector<std::wstring> picks;
                        for(const auto& inp:node.inputs){
                            picks.push_back(inp);
                            if(picks.size()>=2)break;
                        }
                        for(const auto& inp:picks)expand(inp,depth+1);
                        std::wstring desc;
                        for(size_t k=0;k<node.inputs.size() && k<3;++k)desc+=(k?L" / ":L"")+node.inputs[k];
                        if(node.inputs.size()>3)desc+=L" 等";
                        skillSteps.push_back(desc+L"（任选满SP） → "+cur);
                    }else{
                        for(const auto& inp:node.inputs)expand(inp,depth+1);
                        std::wstring desc;
                        for(size_t k=0;k<node.inputs.size();++k)desc+=(k?L" × ":L"")+node.inputs[k];
                        if(!node.requirement.empty())desc+=L"（"+node.requirement+L"）";
                        skillSteps.push_back(desc+L" → "+cur);
                    }
                };
                expand(sname,0);
                for(const auto& leaf:leafSkills){
                    auto lit=sk->talents.find(leaf);
                    if(lit==sk->talents.end())continue;
                    Species best=bestSkillOwner(lit->second.owners,s);
                    if(best){
                        links[lines.size()]=best;
                        bool owned=s.lookup(best).owned.value_or(0)>0;
                        std::wstring loc;
                        if(entries.contains(best) && !entries.at(best).locations.empty())
                            loc=entries.at(best).locations.front();
                        else if(entries.contains(best) && !entries.at(best).notice.empty())
                            loc=entries.at(best).notice;
                        tips[lines.size()]=L"自带 "+leaf+(loc.empty()?L"":L"  ·  "+loc);
                        pushLine((owned?L"已有技能怪   ":L"技能素材   ")+name(best)+L"（"+leaf+L"）",sgroup);
                    }else{
                        pushLine(L"技能前置   "+leaf,sgroup);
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
