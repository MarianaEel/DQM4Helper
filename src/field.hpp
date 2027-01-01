#pragma once
#include "../include/dqm4/v1.hpp"
#include <algorithm>
#include "../include/dqm4/treasure.hpp"
namespace field {
using namespace dqm4::v1;
struct Card {
    Actor actor;
    bool uncollected;
    std::optional<int64_t> shortage;
    int target=0;
    std::optional<int> owned{};
    bool selected=false;
    bool unknown=false;
    bool detailed=false;
    bool candidate=false,medal=false;
    bool container=false;
    int plant=0; // 1=生命树之根, 2=生命树之花
    std::string rank;
    std::wstring skillTag;
    int meters=-1;
    uint32_t objectId=0;
    int format=0,order=0,alpha=255;
    float zoom=1.f;
    std::wstring icon,caption;
    bool highlighted() const { return container || plant || medal || candidate || uncollected || shortage.value_or(0) > 0 || !skillTag.empty(); }
};
// mode: 0 off, 1 confirmed medals only, 2 also show unverified searchable objects.
// showPlants: show unwatered Tree of Life roots and flowers.
inline void appendObjects(std::vector<Card>& rows,const treasure::Frame& frame,int mode,bool showPlants=true){
    if(!mode && !showPlants)return;
    for(uint32_t i=0;i<frame.count && i<128;++i){
        const auto& item=frame.items[i];
        if(item.state!=treasure::State::available)continue;
        if(item.kind==treasure::Kind::root || item.kind==treasure::Kind::flower){
            if(!showPlants)continue;
            bool isRoot=item.kind==treasure::Kind::root;
            std::string title=isRoot?"生命树之根":"生命树之花";
            if(item.meters>=0)title+="  "+std::to_string(item.meters)+"m";
            Card card{{0,title,item.x,item.y},false,0};
            card.container=true;card.plant=isRoot?1:2;
            card.meters=item.meters;card.objectId=item.id;
            rows.push_back(std::move(card));
            continue;
        }
        if(!mode || item.reward==treasure::Reward::other)continue;
        bool known=item.reward==treasure::Reward::medal;
        if(!known && mode!=2)continue;
        std::string title=known?"小徽章":"待调查";
        title+=item.kind==treasure::Kind::pot?" · 罐子":item.kind==treasure::Kind::chest?" · 宝箱":
               item.kind==treasure::Kind::crate?" · 木箱":item.kind==treasure::Kind::pickup?" · 拾取":" · 调查";
        if(item.meters>=0)title+="  "+std::to_string(item.meters)+"m";
        Card card{{0,title,item.x,item.y},false,0};
        card.container=true;card.medal=known;
        card.meters=item.meters;card.objectId=item.id;
        rows.push_back(std::move(card));
    }
}
using Needs = std::vector<std::pair<Species,int>>;

class Field {
    std::shared_ptr<const Snapshot> state_;
public:
    explicit Field(const Reading& view):state_(view.status==Status::ready?view.data:nullptr) {}
    std::optional<int64_t> shortage(Species id, const Needs& needs) const {
        if (!state_) return {};
        int64_t demand = 0;
        for (auto [key,count] : needs) {
            if (key != id) continue;
            if (count < 0) return {};
            demand += count;
        }
        if (!demand) return 0;
        auto i = state_->inventory.find(id);
        if (i == state_->inventory.end()) return {};
        const auto& stock = i->second;
        if (!stock.owned || *stock.owned < 0 ||
            (*stock.owned > 0 && (stock.record == Record::unseen || stock.record == Record::seen))) return {};
        return std::max<int64_t>(0,demand - *stock.owned);
    }
    std::vector<Card> cards(const Needs& needs) const {
        std::vector<Card> result;
        if (!state_ || !state_->inField) return result;
        for (const auto& actor : state_->visible) {
            if (!(actor.x >= 0 && actor.x <= 1 && actor.y >= 0 && actor.y <= 1)) continue;
            auto i = state_->inventory.find(actor.species);
            Stock s = i == state_->inventory.end() ? Stock{} : i->second;
            bool missing = (s.record == Record::unseen || s.record == Record::seen)
                           && (!s.owned || *s.owned == 0);
            Card card{actor,missing,shortage(actor.species,needs)};
            for(auto [id,n]:needs) if(id==actor.species && n>0)card.target+=std::min(n,999);
            card.owned=s.owned;
            card.unknown=s.record==Record::unknown;
            result.push_back(std::move(card));
        }
        return result;
    }
};
}
