#pragma once
#include "field_display.hpp"

namespace hud {
struct AdjustmentScale {
    int y,limit,major;
    static constexpr int left=36,right=426;
    Box bounds()const{return {left-11,y-17,right-left+22,34};}
    int valueAt(int x)const{
        return ((std::clamp(x,left,right)-left)*limit+(right-left)/2)/(right-left);
    }
    int position(int value)const{return left+((right-left)*value+limit/2)/limit;}
    void draw(Graphics& g,int value,bool hot,bool focus)const{
        const int knob=position(value);
        const bool percent=limit==100;
        pill(g,{left,y-3,right-left,6},edgeBlue,edgeBlue);
        if(knob>left){
            Pen fill{Color(gold),6.f};
            fill.SetLineCap(LineCapRound,LineCapRound,DashCapFlat);
            g.DrawLine(&fill,left,y,knob,y);
        }
        StringFormat center;
        center.SetAlignment(StringAlignmentCenter);
        Font font(L"Microsoft YaHei",12.f,FontStyleRegular,UnitPixel);
        SolidBrush label{Color(soft)},tick{Color(0xff6c819c)};
        for(int i=0;i<=limit;i+=percent?5:1){
            const int x=position(i);
            g.FillRectangle(&tick,x,y+10,1,i%major?3:6);
            if(i%major)continue;
            auto number=std::to_wstring(i)+(percent?L"%":L"");
            g.DrawString(number.c_str(),-1,&font,PointF(REAL(x),REAL(y+18)),&center,&label);
        }
        SolidBrush thumb{Color(hot?white:gold)};
        Pen rim{Color(journalInk),2.f};
        g.FillEllipse(&thumb,knob-9,y-9,18,18);
        g.DrawEllipse(&rim,knob-9,y-9,18,18);
        if(focus || hot){
            Pen halo{Color(focus?gold:0xaa98c9fa),1.5f};
            g.DrawEllipse(&halo,knob-12,y-12,24,24);
        }
    }
};
inline constexpr AdjustmentScale curveScale{246,100,25},ringScale{427,companion::ring::original,5};

// Schematic only. Curve changes the horizon, never the camera or sky.
inline void drawHorizon(Graphics& g,int percent){
    auto saved=g.Save();
    g.SetClip(Rect(460,83,373,223));
    LinearGradientBrush sky(Point(460,84),Point(460,295),Color(0xff233555),Color(0xff658fb0));
    GraphicsPath cap;
    cap.AddArc(460,83,16,16,180,90);cap.AddArc(817,83,16,16,270,90);
    cap.AddLine(833,91,833,306);cap.AddLine(833,306,460,306);cap.CloseFigure();
    g.FillPath(&sky,&cap);
    for(auto p:{Point(614,142),Point(545,177),Point(769,180),Point(806,119),Point(677,107),Point(716,168)})
        spark(g,p.X,p.Y,3+(p.X%3),0xffdce8ff);
    SolidBrush moon{Color(0xffffe4b5)},glow{Color(0x20ffeec1)};
    g.FillEllipse(&glow,719,103,68,68);
    g.FillEllipse(&moon,732,116,42,42);
    SolidBrush ridge{Color(0xff416486)};
    Point distant[]={{460,218},{518,186},{535,196},{573,163},{628,215},{672,173},
                     {702,196},{724,181},{766,209},{812,158},{834,177},{834,282},{460,282}};
    g.FillPolygon(&ridge,distant,int(std::size(distant)));
    const REAL drop=percent*.56f;
    SolidBrush pine{Color(0xff193844)};
    for(int x:{464,482,498,521,542,570,718,743,759,792,818,834}){
        const double u=(x-646)/187.;
        const int y=213+int(std::lround(drop*u*u)),h=23+x%29;
        g.FillRectangle(&pine,x-2,y-h/2,4,h/2+3);
        for(int i=0;i<3;++i){
            const int branchY=y-h+i*h/5,w=h*(4+i)/20;
            Point branch[]={{x,branchY},{x-w,branchY+h/2},{x+w,branchY+h/2}};
            g.FillPolygon(&pine,branch,3);
        }
    }
    GraphicsPath ground;
    ground.AddBezier(459.f,213+drop,584.f,213-drop/3,709.f,213-drop/3,834.f,213+drop);
    ground.AddLine(834,307,459,307);
    ground.CloseFigure();
    LinearGradientBrush grass(Point(460,212),Point(460,306),Color(0xff36837b),Color(panelBlue));
    g.FillPath(&grass,&ground);
    Pen horizon{Color(mint),1.6f};
    g.DrawBezier(&horizon,459.f,213+drop,584.f,213-drop/3,709.f,213-drop/3,834.f,213+drop);
    text(g,L"地面曲率示意",480,103,210,18,white,true);
    g.Restore(saved);
}

inline void drawAdjustmentPreview(Graphics& g,int curve,int minutes,const wchar_t* status,DWORD tone){
    pill(g,{459,82,375,476},panelBlue,edgeBlue);
    drawHorizon(g,curve);
    text(g,L"曲率越低，远处的地面越平坦。",480,305,334,14,soft);
    rule(g,480,352,332,edgeBlue);
    text(g,L"戒指效果与冷却",480,377,180,17,white,true);
    taskLine(g,659,380,153,L"",status,14,white,tone,false,false);
    // The two phases use separate clocks in game. This illustrates their
    // configured lengths, not a countdown or a wall-clock prediction.
    const int bar=332,active=bar*3/(3+minutes);
    pill(g,{480,421,bar,12},skyBlue,skyBlue);
    pill(g,{480,421,active,12},mint,mint);
    if(minutes){
        SolidBrush part{Color(mint)},divider{Color(panelBlue)};
        g.FillRectangle(&part,480+active-6,421,6,12);
        g.FillRectangle(&divider,480+active-1,420,3,14);
    }
    taskLine(g,480,447,332,L"效果  3 分钟",minutes?L"冷却  "+std::to_wstring(minutes)+L" 分钟":L"无冷却",14,mint,minutes?skyBlue:mint,true);
    text(g,minutes?L"效果结束后开始计算冷却时间。":L"本次效果结束后即可再次使用。",480,501,335,14,soft);
}
}
