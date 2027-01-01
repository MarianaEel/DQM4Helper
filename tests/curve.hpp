#pragma once
#include "../provider/curve_refresh.hpp"
#include <cassert>
#include <cmath>

static void testCurveTravel(){
    using namespace companion::flatworld;
    using R=CurveRefresh;
    R refresh;
    float rendered=1.f;
    auto tick=[&](uint64_t time,uint32_t pct=6,uint64_t session=1,uint64_t map=1,double x=0){
        auto op=refresh.frame(time,pct,session,map,x,0,0);
        if(op==R::apply)rendered=scaleCurve(true,1,1.f,pct);
        return op;
    };
    assert(tick(10,100)==R::idle && tick(20)==R::apply && rendered==.06f);
    assert(tick(319)==R::idle && tick(320)==R::apply);
    assert(tick(1320)==R::verify && tick(1520)==R::apply && tick(1521)==R::idle);
    // A world change can drop only the render state. CPU settings still say 6%.
    rendered=1.f;
    assert(tick(1530,6,1,2)==R::apply && rendered==.06f);
    rendered=1.f; // late streamed materials
    assert(tick(1830,6,1,2)==R::apply && rendered==.06f);
    assert(tick(3030,6,1,2)==R::apply && rendered==.06f);
    assert(tick(3050,6,1,2,100)==R::idle && tick(3060,6,1,2,6000)==R::apply);
    assert(tick(3070,6,2,2,6000)==R::apply); // return from battle
    assert(tick(6000,6,2,2,6000)==R::apply); // loading gap
    assert(tick(6001,0)==R::apply && rendered==0);
    assert(tick(6002,100)==R::apply && rendered==1.f);
    assert(tick(10000,100,3,5)==R::idle);
    assert(scaleCurve(true,2,.25f,6)==.25f && scaleCurve(false,2,.25f,6)==.015f);
    assert(scaleCurve(true,3,100.f,6)==6.f && scaleCurve(true,0,1.f,0)==1.f);
    // Stable play should never cause continuous forced render updates.
    int forced=0;
    for(uint64_t t=10001;t<20001;t+=10)forced+=tick(t)==R::apply;
    assert(forced==3);
}
