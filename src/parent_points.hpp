#pragma once
#include <algorithm>
#include <array>

namespace hud {
// A pair has two independent wallets. Reserve exclusive requirements first,
// then split shared thresholds to minimize the larger remaining training bill.
struct ParentPoints {
    using Amounts=std::array<int,2>;
    struct Split {
        Amounts used{},earn{};
        int add(int side)const{return used[side]+earn[side];}
        int remaining()const{return earn[0]+earn[1];}
    };
    Amounts free{},trained{};
    explicit ParentPoints(int left,int right):free{std::max(0,left),std::max(0,right)}{}
    int total()const{return trained[0]+trained[1];}
    int peak()const{return std::max(trained[0],trained[1]);}
    // mask 1 = left only, 2 = right only, 3 = both have this exact talent.
    Split spend(int gap,unsigned mask){
        Split result;
        if(gap<=0 || !mask)return result;
        const int a=mask&1?free[0]:0,b=mask&2?free[1]:0;
        const int use=std::min(gap,a+b);
        result.used[0]=std::clamp((use+1)/2,std::max(0,use-b),std::min(use,a));
        result.used[1]=use-result.used[0];
        gap-=use;
        result.earn[0]=mask==1?gap:mask==2?0:std::clamp((gap+trained[1]-trained[0]+1)/2,0,gap);
        result.earn[1]=gap-result.earn[0];
        for(int side=0;side<2;++side){
            free[side]-=result.used[side];trained[side]+=result.earn[side];
        }
        return result;
    }
};
}
