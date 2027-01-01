#pragma once
#include "stage_builds.hpp"
#include "trail.hpp"

namespace hud {
// A long-term squad describes four separate builds. An ordinary wish list,
// keyed by species, cannot represent two copies with different talents.
struct TeamBuild {
    struct Slot {
        Species species=0;
        int size=1,tier=0;
        std::array<std::wstring,3> trees;
        std::wstring move;
        int sp=0;
        std::array<int,2> extra{};
        int threshold(int k)const{return k?extra[k-1]:sp;}
        bool operator==(const Slot&)const=default;
        std::vector<std::wstring> skills()const{return {trees.begin(),trees.end()};}
        bool valid(const Book& book,const Profiles& art)const{
            if(!book.entries.contains(species) || unsigned(tier)>3 || (size!=1 && size!=2) ||
               std::set<std::wstring>(trees.begin(),trees.end()).size()!=3)return false;
            for(const auto& key:trees)
                if(!art.talentInfo.contains(key) || art.talentInfo.at(key).steps.empty())return false;
            for(int k=1;k<3;++k){
                const auto& options=art.talentInfo.at(trees[k]).steps;
                if(std::none_of(options.begin(),options.end(),[&](auto& s){return s.sp==threshold(k);}))return false;
            }
            const auto& steps=art.talentInfo.at(trees[0]).steps;
            return std::any_of(steps.begin(),steps.end(),[&](auto& s){return s.sp==sp && s.effect==move;});
        }
    };
    int arch=0,tier=0;
    std::array<Slot,4> slots{};
    bool operator==(const TeamBuild&)const=default;
    // Pack the four builds into two four-cell lines. Prefer earlier positions
    // when several full front lines fit, including two L monsters together.
    int frontMask()const{
        for(int mask=15;mask>0;--mask){
            int used=0;
            for(int i=0;i<4;++i)if(mask&(8>>i))used+=slots[i].size;
            if(used==4)return mask;
        }
        return 0;
    }
    bool starts(int i)const{return bool(frontMask()&(8>>i));}
    int front()const{
        int mask=frontMask(),count=0;
        for(;mask;mask>>=1)count+=mask&1;
        return count;
    }
    std::wstring formation()const{
        int count=front();
        return count==4?L"S × 4":count==3?L"L + S + S  /  替补 1":L"L + L  /  替补 2";
    }
    bool valid(const Book& book,const Profiles& art)const{
        if(unsigned(arch)>=StageGuide::archetypes().size() || unsigned(tier)>3)return false;
        for(auto& s:slots)if(!s.valid(book,art))return false;
        return frontMask()!=0;
    }
    static Slot preset(int kind,int step,int i,const Profiles& art){
        const auto& chain=StageGuide::archetypes()[kind].slots[i];
        auto load=StageGuide::loadout(chain,step,art);
        Slot s{chain.speciesAt(step),chain.largeCore?2:1,step,load.skills,load.move,load.sp};
        for(int k=1;k<3;++k)if(auto it=art.skillCtx.talents.find(s.trees[k]);it!=art.skillCtx.talents.end())
            s.extra[k-1]=it->second.maxSp;
        return s;
    }
    static TeamBuild preset(int kind,int step,const Profiles& art){
        TeamBuild result;result.arch=kind;result.tier=step;
        for(int i=0;i<4;++i)result.slots[i]=preset(kind,step,i,art);
        return result;
    }
    static std::filesystem::path path(const Book& book,const std::filesystem::path& dir){
        if(!book.hasProfile() || book.waitingForSave || dir.empty())return {};
        auto key=book.autoSaveHash?Book::hexHash(book.autoSaveHash):L"slot"+std::to_wstring(book.activeSlot);
        return dir/(L"team-build-"+key+L".txt");
    }
    static bool write(const std::filesystem::path& file,const std::optional<TeamBuild>& data){
        if(file.empty())return false;
        auto tmp=file;tmp+=L".tmp";
        std::ofstream out(tmp);
        if(!out)return false;
        out<<"DQM4-TEAM-1 "<<bool(data)<<'\n';
        if(data){
            out<<data->arch<<' '<<data->tier<<'\n';
            for(auto& s:data->slots){
                out<<s.species<<' '<<s.size<<' '<<s.tier<<' '<<s.sp<<' '<<s.extra[0]<<' '<<s.extra[1]<<' '<<std::quoted(field::Pins::toUtf8(s.move));
                for(auto& k:s.trees)out<<' '<<std::quoted(field::Pins::toUtf8(k));
                out<<'\n';
            }
        }
        out.close();
        return out && MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING);
    }
    static bool read(const std::filesystem::path& file,const Book& book,const Profiles& art,std::optional<TeamBuild>& result){
        std::error_code ec;
        if(file.empty() || !std::filesystem::exists(file,ec)){if(ec)return false;result.reset();return true;}
        if(std::filesystem::file_size(file,ec)>16384 || ec)return false;
        std::ifstream in(file);
        std::string header,key;bool active;
        if(!(in>>header>>active) || header!="DQM4-TEAM-1")return false;
        std::optional<TeamBuild> next;
        if(active){
            auto& value=next.emplace();
            if(!(in>>value.arch>>value.tier))return false;
            for(auto& s:value.slots){
                if(!(in>>s.species>>s.size>>s.tier>>s.sp>>s.extra[0]>>s.extra[1]>>std::quoted(key)))return false;
                s.move=field::Pins::fromUtf8(key);
                for(auto& tree:s.trees){
                    if(!(in>>std::quoted(key)))return false;
                    tree=field::Pins::fromUtf8(key);
                }
            }
            if(!value.valid(book,art))return false;
        }
        if(!(in>>std::ws).eof())return false;
        result=std::move(next);return true;
    }
};

// Reuse the breeding desk's reserve/consent/wish rules. A stock count
// without confirmed individuals never creates a free talent carrier.
struct TeamStock {
    using Taken=std::map<uint32_t,Species>;
    Trail::Supply pool;
    Taken taken;
    static Snapshot snapshot(const Book& b){
        Snapshot snap{};
        std::set<uint32_t> seen;
        if(b.hasProfile() && !b.waitingForSave)for(auto& u:b.units)
            if(u.synced && u.uid && seen.insert(u.uid).second){
                auto& row=snap.inventory[u.species];
                row.owned=row.owned.value_or(0)+1;
            }
        return snap;
    }
    static Trail::Supply inventory(const Book& b){
        field::Pins pins;
        pins.counts=b.previousCounts;pins.monsterSkills=b.previousBindings;
        return Trail::Supply(b,snapshot(b),pins,std::nullopt);
    }
    TeamStock(const Book& b,const Taken& held):pool(inventory(b)),taken(held){
        pool.protect(b,Trail::TeamConstraint{0,taken});
    }
    void take(const Individual& u){
        if(!taken.emplace(u.uid,u.species).second)return;
        if(pool.usable(u))--pool.available[u.species];
        pool.blocked.insert(u.uid);
    }
    int free(const Individual& u)const{
        auto it=pool.available.find(u.species);
        return u.synced && pool.usable(u) && it!=pool.available.end()?std::max(0,it->second):0;
    }
};

struct TeamProgress {
    struct Member {
        uint32_t uid=0;
        int learned=0,points=0,due=0,spare=-1;
        std::array<int,3> paid{-1,-1,-1};
        std::array<bool,3> has{};
        int trained=0,remaining=0;
        bool core=false,otherSize=false,duplicate=false;
        bool ready()const{return core && learned==3;}
    };
    struct Investment {
        int due=0,now=0,later=0;
        bool confirmed=false;
    };
    // Show one spending order, not three independent uses of the same SP.
    static std::array<Investment,3> pointsPlan(const TeamBuild::Slot& s,const Member& m,int first=0){
        std::array<Investment,3> plan{};
        int budget=std::max(0,m.spare);
        for(int j=-1;j<3;++j){
            if(j==first)continue;
            const int k=j<0?first:j;
            if(m.paid[k]<0)continue;
            auto& step=plan[k];
            step.confirmed=true;
            step.due=std::max(0,s.threshold(k)-m.paid[k]);
            step.now=std::min(budget,step.due);budget-=step.now;
            step.later=step.due-step.now;
        }
        return plan;
    }
    std::array<Member,4> members{};
    int bodies=0,cores=0,skills=0,ready=0,trained=0,first=0;
    static Member inspect(const Individual& u,const TeamBuild::Slot& goal){
        Member m;
        m.uid=u.uid;m.spare=u.unspentSp;
        for(int k=0;k<3;++k){
            auto& tree=goal.trees[k];
            m.has[k]=u.hasSkill(tree);m.learned+=m.has[k];
            m.paid[k]=u.skillSp(tree);
            m.points+=std::clamp(m.paid[k],0,goal.threshold(k));
            m.trained+=m.paid[k]>=goal.threshold(k);
            if(m.paid[k]>=0)m.remaining+=std::max(0,goal.threshold(k)-m.paid[k]);
        }
        m.core=m.paid[0]>=goal.sp;
        if(m.paid[0]>=0)m.due=std::max(0,goal.sp-m.paid[0]);
        return m;
    }
    // Match the entire team at once. Same species, different builds and L/S
    // forms must not compete greedily or combine skills from two individuals.
    static TeamProgress evaluate(const TeamBuild& plan,const Book& book){
        TeamProgress result;
        if(!book.hasProfile() || book.waitingForSave)return result;
        struct Match {
            int ready=0,cores=0,trees=0,bodies=0,points=0,main=0,levels=0,trained=0;
            std::array<uint32_t,4> ids{};
            auto score()const{return std::tuple{ready,cores,trees,bodies,trained,points,main,levels};}
        };
        std::array<Match,16> states{};
        std::set<uint32_t> seen;
        for(const auto& u:book.units){
            if(!u.synced || !u.uid || !seen.insert(u.uid).second)continue;
            for(int mask=15;mask>=0;--mask){
                if(mask && !states[mask].bodies)continue;
                for(int i=0;i<4;++i){
                    const auto& goal=plan.slots[i];
                    if((mask&(1<<i)) || goal.species!=u.species)continue;
                    if(goal.size!=u.size){result.members[i].otherSize=true;continue;}
                    result.members[i].duplicate=true;
                    auto m=inspect(u,goal);
                    auto next=states[mask];
                    next.ids[i]=u.uid;++next.bodies;next.ready+=m.ready();next.cores+=m.core;
                    next.trees+=m.learned;next.points+=m.points;next.levels+=u.level;next.trained+=m.trained==3;
                    next.main+=u.party==(plan.starts(i)?1:2);
                    auto& best=states[mask|(1<<i)];
                    if(next.score()>best.score())best=next;
                }
            }
        }
        auto best=std::max_element(states.begin(),states.end(),[](auto& a,auto& b){return a.score()<b.score();});
        result.bodies=best->bodies;result.cores=best->cores;result.skills=best->trees;result.ready=best->ready;result.trained=best->trained;
        for(int i=0;i<4;++i)if(best->ids[i])
            result.members[i]=inspect(*book.findUnit(best->ids[i]),plan.slots[i]);
        const TeamStock stock(book,result.teammates(plan,-1));
        auto priority=[&](int i){
            const auto& m=result.members[i];
            const auto& s=plan.slots[i];
            bool source=std::any_of(book.units.begin(),book.units.end(),[&](auto& u){
                return u.hasSkill(s.trees[0]) && stock.free(u)>0;
            });
            return std::tuple{m.trained==3,!plan.starts(i),m.ready(),!(m.due && m.spare>=m.due),
                !m.uid,m.paid[0]<0,m.core,!source,-m.learned,m.due,i};
        };
        for(int i=1;i<4;++i)if(priority(i)<priority(result.first))result.first=i;
        return result;
    }
    std::map<uint32_t,Species> teammates(const TeamBuild& plan,int skip)const{
        std::map<uint32_t,Species> taken;
        for(int i=0;i<4;++i)if(i!=skip && members[i].uid)taken[members[i].uid]=plan.slots[i].species;
        return taken;
    }
    static std::wstring milestone(const Member& m){
        if(m.trained==3)return L"培养达标";
        if(m.ready())return L"配招成型";
        if(m.core)return L"核心已学";
        if(m.due)return m.spare>=m.due?L"现在可点":L"培养核心";
        if(m.uid)return L"底板到手";
        if(m.duplicate)return L"还需一只";
        return m.otherSize?L"体型待核对":L"待做底板";
    }
    static std::wstring next(const TeamBuild::Slot& s,const Member& m){
        if(!m.uid)return m.duplicate?L"同种已分给其他队员，另做一只":m.otherSize?
            std::wstring(L"先核对 ")+Individual::sizeLabel(s.size)+L" 型，现有个体未匹配":L"合成底板时留好「"+s.trees[0]+L"」";
        if(m.due){
            auto hint=m.spare<0?std::wstring(L"余点待核对"):m.spare>=m.due?std::wstring(L"现在可点"):
                L"再攒 "+std::to_wstring(m.due-m.spare)+L" SP";
            return hint+L" · "+s.trees[0]+L" 再投 "+std::to_wstring(m.due)+L" SP";
        }
        for(int k=0;k<3;++k)if(m.paid[k]<0)
            return (m.has[k]?L"核对点数 · ":L"再传入 · ")+s.trees[k];
        if(m.remaining)return L"三树已齐 · 再投 "+std::to_wstring(m.remaining)+L" SP 达标";
        return L"配招与投入均达标";
    }
};

}
