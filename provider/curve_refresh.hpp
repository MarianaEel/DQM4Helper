#pragma once
#include <cstdint>

namespace companion::flatworld {
inline float scaleCurve(bool hasTotalMult,int role,float original,uint32_t pct){
    if(pct>=100)return original;
    const float scale=float(pct)/100.f;
    if(role==1 || role==3)return original*scale;
    if(role==2)return pct==0?0.f:(hasTotalMult?original:original*scale);
    return original;
}

// A new scene can rebuild the render resource without changing its CPU
// scalars. Re-submit briefly after travel, then return to read-only checks.
struct CurveRefresh {
    enum Work { idle, verify, apply };
    uint32_t applied=100;
    uint64_t field=0,world=0,lastFrame=0,transition=0,lastCheck=0;
    double x=0,y=0,z=0;
    int delayed=0;
    Work frame(uint64_t now,uint32_t pct,uint64_t session,uint64_t scope,
               double cx,double cy,double cz){
        const double dx=cx-x,dy=cy-y,dz=cz-z;
        // Same-map fast travel need not change the world object. A camera
        // cut of 50 m also merits a refresh, even without a loading screen.
        const bool entered=field!=session || world!=scope || now-lastFrame>1500 ||
                           dx*dx+dy*dy+dz*dz>=5000.*5000.;
        x=cx;y=cy;z=cz;lastFrame=now;field=session;world=scope;
        const bool changed=applied!=pct;
        applied=pct;
        if(pct==100){
            delayed=0;
            return changed?apply:idle; // restore the originals once
        }
        if(entered || changed){
            transition=lastCheck=now;delayed=2;
            return apply;
        }
        if(delayed && now-transition>=(delayed==2?300u:1500u)){
            delayed=now-transition>=1500?0:1;
            lastCheck=now;
            return apply;
        }
        if(now-lastCheck<1000)return idle;
        lastCheck=now;
        return verify;
    }
};
}
