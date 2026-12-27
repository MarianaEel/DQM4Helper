#pragma once
#include "bestiary.hpp"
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
