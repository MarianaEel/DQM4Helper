#pragma once
#include "field.hpp"
#include <cmath>
#include <set>

namespace hud {
struct Box {
    int x, y, w, h;
    bool overlaps(const Box& b) const {
        return x < b.x+b.w+6 && b.x < x+w+6 && y < b.y+b.h+6 && b.y < y+h+6;
    }
};
struct Label {
    field::Card card;
    Box rect;
    int ax, ay;
};

// Coordinates use logical pixels in the viewport, independent of desktop DPI.
inline int textWidth(const std::string& s){
    int width=0;
    for(unsigned char ch:s)if(ch<128)width+=10;else if(ch>=192)width+=17;
    return width;
}
inline Box tagBox(const field::Card& c){
    if(c.format==1)return {0,0,26,26};
    if(c.format==2){
        int len=c.container?28:46+textWidth(c.actor.label)+(c.rank.empty()?0:26);
        len+=int(c.caption.size())*15;
        return {0,0,std::clamp(len,54,230),32};
    }
    bool detail=c.highlighted() || !c.shortage || c.selected || c.target || c.unknown || c.detailed;
    return {0,0,c.container?205:detail?220:158,c.container?36:detail?62:36};
}
inline std::vector<Label> arrange(std::vector<field::Card> cards, int width, int height,
                                  std::optional<Box> reserved={},int maxText=36,bool merge=false,bool protectCenter=false) {
    std::stable_sort(cards.begin(),cards.end(),[](const auto& a, const auto& b){
        if(a.order!=b.order)return a.order>b.order;
        if(a.format && b.format){
            if(a.meters!=b.meters)return a.meters<b.meters;
            auto bias=[](const auto& c){return int(std::abs(c.actor.x-.5f)*10);};
            return bias(a)<bias(b);
        }
        if((a.container && a.medal)!=(b.container && b.medal))return a.container && a.medal;
        return (2*a.selected+a.highlighted()) > (2*b.selected+b.highlighted());
    });
    std::vector<Label> placed;
    std::set<field::Species> shown;
    int texts=0;
    Box center{width*43/100,height*42/100,width*14/100,height*28/100};
    for (auto& c : cards) {
        if(placed.size()>=36)break;
        if(protectCenter && int(placed.size())>=maxText+3)break;
        if(c.format && !c.container && merge && shown.contains(c.actor.species))continue;
        const int x = int(std::round(c.actor.x*width)), y = int(std::round(c.actor.y*height));
        if(c.format && texts>=maxText)c.format=1;
        auto place=[&](){
          auto box=tagBox(c);
          int w=int(std::ceil(box.w*c.zoom)),h=int(std::ceil(box.h*c.zoom));
          if(width<w+16 || height<h+16)return false;
          int gap=c.format==1?9:20;
          for (int dy : {-h-gap, gap, -2*h-28, 28+h}) {
            Box b{std::clamp(x-w/2,8,width-w-8),y+dy,w,h};
            if (b.y<8 || b.y+h>height-8) continue;
            if (reserved && reserved->overlaps(b)) {
                if(c.format)continue;
                b.x=reserved->x-w-8;
                if(b.x<8 || std::abs(b.x+w-x)>275)continue;
            }
            if(protectCenter && center.overlaps(b) && c.format!=1)continue;
            if (std::any_of(placed.begin(),placed.end(),[&](const Label& l){return b.overlaps(l.rect);})) continue;
            placed.push_back({c,b,x,y});
            if(!c.container)shown.insert(c.actor.species);
            if(c.format!=1)++texts;
            return true;
          }
          return false;
        };
        if(!place() && c.format>1){
            c.format=1;
            place();
        }
    }
    return placed;
}
}
