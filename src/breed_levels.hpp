#pragma once
#include <algorithm>
#include <string>

namespace hud {
// Minimum level sums for a same-species recipe. Use both published tables:
// they disagree about Lv.100–109, 120–129, 140–149 and 160–169.
// The thresholds for all recipes except the +20 one are identical.
struct BreedLevels {
    enum Phase { preparing, incomplete, training, preview, met };
    Phase phase=preparing;
    int gate=0,base=0,total=0,first=0,safe=0,missing=0;
    int left=10,right=10;
    bool knownPlus=false;
    static int bonus(int sum,bool optimistic=false){
        if(sum<20)return 0;
        if(sum<100 || (!optimistic && sum<180))return sum/10-1;
        return sum/20*2;
    }
    static int minimum(int needed,bool optimistic=false){
        for(int sum=20;sum<=200;sum+=10)if(bonus(sum,optimistic)>=needed)return sum;
        return 201;
    }
    static BreedLevels plan(int need,bool haveBoth,int lvA,int plusA,int lvB,int plusB){
        BreedLevels p;
        p.gate=need;p.base=std::max({0,plusA,plusB});
        p.knownPlus=plusA>=0 && plusB>=0;
        p.first=minimum(need-p.base,true);p.safe=minimum(need-p.base);
        if(!haveBoth)return p;
        if(lvA<1 || lvB<1 || p.safe>200){p.phase=incomplete;return p;}
        p.total=lvA+lvB;
        // A lower bound can prove success even when one parent's plus is unknown.
        if(lvA>=10 && lvB>=10 && p.total>=p.safe){p.phase=met;return p;}
        if(!p.knownPlus){p.phase=incomplete;return p;}
        if(lvA>=10 && lvB>=10 && p.total>=p.first){p.phase=preview;return p;}
        p.phase=training;
        // Level the lower parent first. Never reduce a current level, and never
        // ask for more XP beyond an uncertain threshold until the player checks it.
        p.left=std::max({10,lvA,std::min(p.first/2,p.first-std::max(10,lvB))});
        p.right=std::max({10,lvB,p.first-p.left});
        p.missing=p.left+p.right-p.total;
        return p;
    }
    static std::wstring num(int n){return std::to_wstring(n);}
    std::wstring goal()const{
        return L"双亲合计 "+num(first)+L" 级"+(first<safe?L" 时先看预览":L"");
    }
    std::wstring label()const{
        switch(phase){
        case preparing:return base?L"配种需 +"+num(gate):L"若均 +0 · 合计 "+num(first)+L" 级";
        case incomplete:return total?L"核对双亲加值":L"核对双亲等级";
        case training:return L"双亲还需练 "+num(missing)+L" 级";
        case preview:return L"请看配种预览";
        case met:return L"加值已达标";
        }
        return {};
    }
    std::wstring detail()const{
        if(phase==preparing)return (base?L"按现有较高加值 +"+num(base)+L" 估算，":std::wstring(L"若两只都是 +0，"))+
            goal()+L"。抓齐后按实际等级和加值更新。";
        if(phase==incomplete)return (total?std::wstring(L"亲代加值未登记。"):std::wstring(L"双亲等级未登记。"))+
            (knownPlus?goal():L"按已知加值估算，"+goal())+L"，各自至少 Lv.10。";
        if(phase==preview)return L"当前合计 "+num(total)+L" 级。先看游戏候选，未出现时再练到合计 "+num(safe)+L" 级。";
        if(phase==met)return L"双亲合计 "+num(total)+L" 级，已满足子代 +"+num(gate)+L" 的配种条件。";
        return L"双亲合计 "+num(total)+L" / "+num(first)+L" 级，"+(first<safe?L"到达后先看配种预览。":L"各自至少 Lv.10。");
    }
};
}
