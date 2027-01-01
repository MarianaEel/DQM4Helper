#pragma once
#include "team_materials.hpp"

namespace hud {
// The saved target is independent of the open preview, wishes and pinned tree.
struct TeamJourney {
    std::filesystem::path file;
    std::optional<TeamBuild> saved,previous;
    bool bad=false,canUndo=false;
    std::wstring notice;
    std::optional<TeamProgress> previousStock;
    uint64_t revision=0,until=0;
    std::wstring event;
    std::map<Species,std::wstring> bodies,ingredients;
    TeamMaterials materials;
    void observe(const Book& b,const Profiles& art,uint64_t now){
        if(!saved || !b.hasProfile() || b.waitingForSave || (previousStock && revision==b.revision))return;
        const auto& goal=*saved;
        revision=b.revision;
        auto current=TeamProgress::evaluate(goal,b);
        TeamMaterials next;
        next.calculate(goal,current,b,art);
        int priority=0;
        auto announce=[&](int rating,const std::wstring& text){
            if(!previousStock || rating<=priority)return;
            priority=rating;event=text;until=now+7000;
        };
        bodies.clear();ingredients.clear();
        const TeamStock stock(b,current.teammates(goal,-1));
        std::set<std::wstring> owned;
        for(auto& v:b.units)if(stock.free(v)>0)
            for(auto& tree:v.skills)owned.insert(tree.name);
        for(int i=0;i<4;++i){
            auto& s=goal.slots[i];
            auto& m=current.members[i];
            const auto name=b.name(s.species);
            if(!m.uid)bodies[s.species]=std::wstring(L"目标底板 · 核对 ")+Individual::sizeLabel(s.size)+L" 型";
            if(previousStock){
                auto& old=previousStock->members[i];
                if(m.uid && !old.uid && current.bodies>previousStock->bodies)
                    announce(4,name+L" · 底板到手 "+std::to_wstring(current.bodies)+L"/4");
                if(m.trained==3 && old.trained<3 && current.trained>previousStock->trained)
                    announce(9,current.trained==4?L"目标队 · 全队培养达标":name+L" · 培养达标 "+std::to_wstring(current.trained)+L"/4");
                if(m.ready() && !old.ready() && current.ready>previousStock->ready)
                    announce(8,name+L" · 三树齐全，核心已学");
                if(m.core && !old.core && current.cores>previousStock->cores)
                    announce(7,name+L" · 已学 "+s.move);
                if(m.due && m.spare>=m.due && (!old.due || old.spare<old.due))
                    announce(3,name+L" · 现在可点 "+s.move);
                std::map<uint32_t,std::wstring> gained;
                for(int k=0;k<3;++k){
                    if(m.has[k] && !old.has[k] && current.skills>previousStock->skills)
                        announce(5,name+L" · 已带 "+s.trees[k]);
                    if(m.paid[k]>=s.threshold(k) && old.paid[k]<s.threshold(k))
                        announce(6,name+L" · "+s.trees[k]+L" 达标");
                    const auto& task=next.rows[i][k];const auto& before=materials.rows[i][k];
                    using Task=TeamMaterials::Task;
                    if(task.state==Task::donor && before.state!=Task::donor && !old.has[k]){
                        auto& line=gained[task.source.first];
                        if(!line.empty())line+=L"、";
                        line+=s.trees[k];
                    }else if(task.state==Task::precursor && !task.source.onBody && !old.has[k] &&
                             before.state!=Task::donor && task.chain.size()>1){
                        const auto& input=task.source;const auto& target=task.chain[task.chain.size()-2];
                        if(input.enough() && (input.key!=before.source.key || !before.source.enough()))
                            announce(1,input.key+L" 点数已够 · 下一步 "+target);
                        else if(before.state!=Task::precursor || task.chain.size()<before.chain.size())
                            announce(1,L"已有 "+input.key+L" · 下一步 "+target);
                    }
                }
                for(auto& [uid,trees]:gained)if(auto v=b.findUnit(uid))
                    announce(2,b.name(v->species)+L" → "+name+L" · 可传 "+trees);
            }
        }
        // Only highlight a single missing tree when the field list is expanded.
        // Avoid turning every possible random carrier into a permanent target.
        const int row=next.first>=0?next.first/3:current.first;
        const auto& slot=goal.slots[row];
        const auto& member=current.members[row];
        const auto& ctx=art.skillCtx.talents;
        auto findSource=[&](auto&& self,const std::wstring& key,int depth)->bool{
            if(depth>8 || owned.contains(key) || !ctx.contains(key))return false;
            const auto& node=ctx.at(key);
            for(auto id:node.owners)ingredients[id]=(node.kind==SkillNode::random?L"可能携带 · ":L"固有 · ")+key;
            if(!ingredients.empty())return true;
            for(auto& input:node.inputs)if(self(self,input,depth+1))return true;
            return false;
        };
        for(int k=0;k<3;++k)if(!member.has[k] && !owned.contains(slot.trees[k])){
            const auto& task=next.rows[row][k];
            if(task.native() || task.state==TeamMaterials::Task::donor)continue;
            if(task.source.onBody)owned.insert(task.source.key);
            if(findSource(findSource,slot.trees[k],0))break;
        }
        previousStock=std::move(current);materials=std::move(next);
    }
    bool load(const Book& b,const Profiles& art,const std::filesystem::path& dir){
        auto path=TeamBuild::path(b,dir);
        const bool switched=path!=file;
        if(switched){*this={};file=path;}
        std::optional<TeamBuild> latest;
        if(!TeamBuild::read(file,b,art,latest)){
            // A partial or unreadable replacement must not erase the last
            // verified target or allow a stale draft to overwrite it.
            const bool changed=!bad;bad=true;return changed;
        }
        if(!switched && latest==saved && !bad)return false;
        *this={};file=path;saved=std::move(latest);
        return true;
    }
    bool commit(const Book& b,const Profiles& art,const std::filesystem::path& dir,
                std::optional<TeamBuild> plan,bool undo=false){
        if(bad){notice=L"请先核对目标队文件";return false;}
        if(file.empty() || file!=TeamBuild::path(b,dir) || (undo && !canUndo) || (plan && !plan->valid(b,art))){
            notice=L"档案或目标已变化，请重新核对";return false;
        }
        // Both executables share the read/compare/replace operation.
        dqm4::v1::wire::Handle lock(CreateMutexW(nullptr,FALSE,L"Local\\DQM4.Companion.TeamWrite"));
        if(!lock.h){notice=L"暂时无法保存，请重试";return false;}
        dqm4::v1::wire::Guard hold(lock.h,0);
        if(hold.result!=WAIT_OBJECT_0 && hold.result!=WAIT_ABANDONED){
            notice=L"另一窗口正在保存，请重试";return false;
        }
        std::optional<TeamBuild> latest;
        if(!TeamBuild::read(file,b,art,latest)){bad=true;notice=L"无法核对旧目标，本次未保存";return false;}
        if(latest!=saved){
            saved=std::move(latest);previous.reset();canUndo=false;
            previousStock.reset();event.clear();until=0;bodies.clear();ingredients.clear();materials={};observe(b,art,0);
            notice=L"另一窗口已更新目标，请核对后再保存";return false;
        }
        if(!TeamBuild::write(file,plan)){notice=L"保存失败，原目标未变";return false;}
        previous=saved;saved=plan;canUndo=!undo;bad=false;
        previousStock.reset();event.clear();until=0;bodies.clear();ingredients.clear();materials={};
        observe(b,art,0);
        notice=undo?L"已撤销":saved?L"目标队已保存":L"已取消目标队";
        return true;
    }
};
}
