#pragma once
#include "field.hpp"
#include <cmath>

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
inline std::vector<Label> arrange(std::vector<field::Card> cards, int width, int height,
                                  std::optional<Box> reserved={}) {
    std::stable_sort(cards.begin(),cards.end(),[](const auto& a, const auto& b){
        if((a.container && a.medal)!=(b.container && b.medal))return a.container && a.medal;
        return (2*a.selected+a.highlighted()) > (2*b.selected+b.highlighted());
    });
    std::vector<Label> placed;
    for (const auto& c : cards) {
        const int x = int(std::round(c.actor.x*width)), y = int(std::round(c.actor.y*height));
        const bool detail = c.highlighted() || !c.shortage || c.selected || c.target || c.unknown || c.detailed;
        int w = c.container?205:detail ? 220 : 158, h = c.container?36:detail ? 62 : 36;
        if (width < w+16 || height < h+16) continue;
        for (int dy : {-h-20, 20, -2*h-28, 28+h}) {
            Box b{std::clamp(x-w/2,8,width-w-8),y+dy,w,h};
            if (b.y<8 || b.y+h>height-8) continue;
            if (reserved && reserved->overlaps(b)) {
                b.x=reserved->x-w-8;
                if(b.x<8 || std::abs(b.x+w-x)>275)continue;
            }
            if (std::any_of(placed.begin(),placed.end(),[&](const Label& l){return b.overlaps(l.rect);})) continue;
            placed.push_back({c,b,x,y});
            break;
        }
    }
    return placed;
}
}
