#pragma once
#include "lineup.hpp"

namespace hud {
struct LineupAdvice : Lineup {
    struct Option {
        Plan plan;
        int priority=0,inherit=-1,earn=-1,levels=0;
        std::wstring reason,tradeoff;
        bool partyMaterial=false;
        bool consent()const{return plan.spends() || partyMaterial;}
    };
    struct Move {
        std::wstring tree,name,style;
        int sp=0,value=0,paid=0,power=0;
    };
    static int actionBonus(const Profiles::Stats& st,int size,int level){
        int bonus=0;
        for(int i=0;i<(size==2?6:3);++i)if(Profiles::unlocked(i,level)){
            auto& t=st.traits[i];
            if(t==L"2次行动")bonus=26;
            else if(t==L"2~3次行动")bonus=30;
            else if(t==L"1~2次行动" || t==L"1~3次行动")bonus=10;
        }
        return bonus;
    }
    // Quality is an ordering hint. Only compare an explicit power tier
    // when the descriptions on both sides actually provide one.
    static int grade(const Profiles::Ability& a){
        for(auto [tag,n]:{std::pair{L"威力极大",5},{L"威力特大",4},{L"威力大",3},{L"威力中",2},{L"威力小",1}})
            if(a.description.find(tag)!=std::wstring::npos)return n;
        return 0;
    }
    static std::vector<Move> moves(const Individual& u,int role,const Profiles& art){
        std::vector<Move> out;
        if(!art.profiles.contains(u.species))return out;
        for(auto& k:u.skills)if(k.sp>=0 && art.talentInfo.contains(k.name)){
            for(auto& step:art.talentInfo.at(k.name).steps)if(art.abilities.contains(step.effect)){
                const auto& a=art.abilities.at(step.effect);
                auto v=rateMove(art.profiles.at(u.species),a,step,k,u.size==2,std::max(1,u.level));
                if(v.move.empty())continue;
                if(role!=freeRole && !(role==clear && v.role==1) && !(role==strike && v.role==2) &&
                   !(role==heal && (v.role==0 || v.role==3)) && !(role==assist && v.role==4))continue;
                int bonus=actionBonus(art.profiles.at(u.species),u.size,u.level);
                if(role==heal && v.role==0 && a.target==L"我方全体")bonus+=40;
                if(a.description.find(L"连斩同一目标")!=std::wstring::npos)bonus+=16;
                if(a.tags.contains(L"吸血"))bonus+=7;
                int power=grade(a);
                out.push_back({k.name,v.move,a.kind,step.sp,v.value+bonus+power*6,k.sp,power});
            }
        }
        return out;
    }
    static Move current(const std::vector<Move>& known){
        Move core;
        for(auto& m:known)if(m.paid>=m.sp && m.value>core.value)core=m;
        if(core.tree.empty())for(auto& m:known)if(m.value>core.value)core=m;
        return core;
    }
    static int levelCost(const Individual* u){return u?std::max(0,10-u->level):0;}
    static std::wstring sizeName(int size){return size==2?L"L 型":L"S 型";}
    static std::wstring title(const Book& b,const Slot& slot,const Option& o){
        auto& p=o.plan;
        if(p.kind==study)return b.name(p.id)+L"学会「"+p.move+L"」";
        return b.name(slot.who.id)+L" → "+b.name(p.id)+L"   ·   "+p.move;
    }
    static std::wstring cost(const Option& o){
        auto& p=o.plan;
        if(p.later())return L"待补素材";
        if(!p.pairs())return o.earn<0?L"核对余点":o.earn?L"还需 "+num(o.earn)+L" SP":p.kind==study?L"可直接加点":L"牧场已有";
        return num(p.pairs())+L" 次配种"+(o.levels?L" · 亲本还需 "+num(o.levels)+L" 级":L"");
    }
    static std::wstring benefit(const Profiles& art,Species from,Species to,const Move& core,int size,int& gain){
        const auto& before=art.profiles.at(from);
        const auto& after=art.profiles.at(to);
        auto& a=art.abilities.at(core.name);
        auto score=[&](const Profiles::Stats& st,std::vector<std::wstring>& notes){
            int total=0;
            auto add=[&](const std::wstring& label,int pts){total+=pts;notes.push_back(label);};
            for(int j=0;j<(size==2?6:3);++j){
                if(!Profiles::unlocked(j,20))continue;
                auto& t=st.traits[j];
                if(int points=MoveFit::traitBenefit(a,t))add(t,points);
            }
            const auto scale=MoveFit::scaling(a);
            int k=scale==MoveFit::Stat::attack?2:scale==MoveFit::Stat::wisdom?5:scale==MoveFit::Stat::mp?1:4;
            return total+st.cap[k]/(k==4?70:22)+st.cap[4]/60;
        };
        std::vector<std::wstring> old,now;
        gain=score(after,now)-score(before,old);
        if(gain<=0)return {};
        std::erase_if(now,[&](auto& t){return std::find(old.begin(),old.end(),t)!=old.end();});
        if(now.empty())return {};
        auto& key=now.front();
        std::wstring note=key==after.traits[1]?L"Lv.20 解锁":L"新增";
        note+=L"「"+key+L"」";
        if(art.traitDesc.contains(key))note+=L"   "+art.traitDesc.at(key);
        return note;
    }

    // An unowned species can be a future target, never an available parent.
    std::vector<Option> suggest(const Book& book,const Profiles& art,const Snapshot& snap,
                               const field::Pins& pins,int index,bool breeding,int stage=0)const{
        std::vector<Option> out;
        if(bad || book.waitingForSave || unsigned(index)>=rows.size())return out;
        const auto& slot=rows[index];auto self=slot.who.get(book);
        if(!self || self->size!=slot.size || slot.plan.kind || !art.profiles.contains(self->species))return out;
        auto known=moves(*self,slot.role,art);
        if(!slot.style.empty())std::erase_if(known,[&](auto& m){return m.style!=slot.style;});
        const auto active=current(known);
        auto make=[](const Move& m,int kind,Species id,int size){
            Plan p;p.kind=kind;p.id=id;p.size=size;p.tree=m.tree;p.move=m.name;p.sp=m.sp;p.keep={m.tree};return p;
        };
        auto consider=[&](const Individual& v,const Move& m,bool own){
            if(slot.pref==sameStyle && m.style!=(slot.style.empty()?active.style:slot.style))return;
            if(own && m.paid>=m.sp)return;
            if(active.sp && active.paid>=active.sp){
                if(!own && v.size>=slot.size && (m.value<active.value+8 ||
                   (active.power && m.power && m.power<active.power)))return;
                if(own && m.value<active.value && m.tree!=active.tree)return;
            }
            Option o;o.plan=make(m,own?study:swap,v.species,v.size);
            if(!own)o.plan.a=Key::of(v);
            int due=std::max(0,m.sp-m.paid);
            o.earn=!due?0:v.unspentSp<0?-1:std::max(0,due-v.unspentSp);
            o.priority=m.value-(o.earn<0?25:o.earn/3)+(own?13:0)+(!o.earn?28:0);
            if(own && !o.earn && (!active.sp || m.value>active.value))o.priority+=60;
            if(v.size<slot.size && m.value<=active.value){
                o.priority-=65;o.tradeoff=L"空出 1 格，需权衡招式与行动次数";
            }
            o.reason=m.tree+L"   "+num(m.paid)+L" SP"+(due?L" → "+num(m.sp)+L" SP，投入 "+num(due)+L" 点":L" · 已学会 "+m.name);
            if(!o.tradeoff.empty())o.reason+=L"   ·   "+o.tradeoff;
            else if(!own)o.reason+=L"   ·   "+sizeName(v.size)+L" "+m.style;
            out.push_back(std::move(o));
        };
        for(auto& m:known)consider(*self,m,true);
        if(slot.pref!=stay){
            for(auto& v:book.units)if(v.uid && v.synced && !v.lineup && v.size>=1 &&
                v.size+cells(rows,index)<=4 && book.entries.contains(v.species)){
                for(auto& m:moves(v,slot.role,art))consider(v,m,false);
            }
        }
        if(slot.pref!=stay && breeding && !active.tree.empty()){
            Move core=active;
            std::set<uint32_t> temporary;
            for(auto& u:book.units)if(u.synced && u.needsConsent())temporary.insert(u.uid);
            Trail::Supply stock(book,snap,pins,std::nullopt,false,nullptr,&temporary);
            std::map<Species,std::vector<const Individual*>> freeUnits;
            for(auto& u:book.units)if(u.synced && u.uid && stock.usable(u) && stock.available[u.species]>0 &&
                !book.precious(u.species) && book.entries.contains(u.species))freeUnits[u.species].push_back(&u);
            for(auto& [id,list]:freeUnits)std::sort(list.begin(),list.end(),[&](auto a,auto b){
                return std::tuple(a->skillSp(core.tree),a->level)>std::tuple(b->skillSp(core.tree),b->level);
            });
            const auto src=self->species;
            const bool spend=!self->reserved && self->guard!=Individual::Guard::lock && !stock.blocked.contains(self->uid) &&
                !book.precious(src) && !pins.counts.contains(src) && stock.available[src]>=0 &&
                snap.lookup(src).owned.value_or(0)>book.planningKeep(src,-1);
            for(auto& [id,e]:book.entries){
                if(id==src || !art.profiles.contains(id))continue;
                int gain=0,highest=0;
                std::wstring reason;
                for(auto& m:known)if(m.tree==active.tree && m.style==active.style){
                    if(active.power && m.power && m.power<active.power)continue;
                    int value=0;
                    auto note=benefit(art,src,id,m,slot.size,value);
                    if(value<5 || note.empty() || m.value+value<=highest)continue;
                    core=m;gain=value;reason=std::move(note);highest=m.value+value;
                }
                if(reason.empty())continue;
                const bool aligned=core.name==active.name || (!active.name.empty() &&
                    art.abilities.at(core.name).description.substr(0,2)==art.abilities.at(active.name).description.substr(0,2));
                const size_t start=out.size();
                Species missing=0;
                auto offer=[&](int kind,const Individual* a,const Individual* b=nullptr){
                    if(!a || (b && (a==b || (a->species==b->species && stock.available[a->species]<2))))return;
                    if(kind!=independent && !spend)return;
                    if(a->species==src && stock.available[src]<1)return;
                    Option o;o.plan=make(core,kind,id,slot.size);auto& p=o.plan;
                    p.a=Key::of(*a);if(b)p.b=Key::of(*b);
                    o.partyMaterial=a->needsConsent() || (b && b->needsConsent());
                    for(auto& k:self->skills)if(k.name!=core.tree && art.talentInfo.contains(k.name) && p.keep.size()<3 &&
                       (p.spends() || a->hasSkill(k.name) || (b && b->hasSkill(k.name))))p.keep.push_back(k.name);
                    int total=0;bool unknown=false;
                    for(auto v:{a,b})if(v && v->hasSkill(core.tree)){
                        if(v->skillSp(core.tree)<0)unknown=true;
                        else total+=v->skillSp(core.tree);
                    }
                    if(kind==prepare)total/=2;
                    if(p.spends())total+=core.paid;
                    if(!unknown)o.inherit=total/2;
                    o.levels=levelCost(a)+levelCost(b)+(p.spends()?levelCost(self):0)+(kind==prepare?9:0);
                    o.priority=core.value+gain+int(p.keep.size())*4-7*p.pairs()-o.levels-
                        std::max(0,p.sp-std::max(o.inherit,0))/8+(kind==independent?10:0);
                    if(!aligned && core.power<=active.power)o.priority-=16;
                    o.reason=reason;
                    out.push_back(std::move(o));
                };
                if(freeUnits.contains(id))for(auto u:freeUnits.at(id))if(u->size==slot.size){offer(returnTo,u);break;}
                for(auto& r:e.recipes){
                    if(!r.condition.empty() || r.parents.size()>2)continue;
                    auto pair=[&](Species x,Species y){
                        auto pick=[&](Species s,int n)->const Individual*{
                            auto it=freeUnits.find(s);
                            return it==freeUnits.end() || int(it->second.size())<=n?nullptr:it->second[n];
                        };
                        if(x==src)offer(direct,pick(y,0));
                        else if(y==src)offer(direct,pick(x,0));
                        auto a=pick(x,0),b=pick(y,x==y);
                        if(!a || !b)return;
                        if(a->hasSkill(core.tree) || b->hasSkill(core.tree))offer(independent,a,b);
                        offer(prepare,a,b);
                    };
                    if(r.parents.size()==2){
                        pair(r.parents[0],r.parents[1]);
                        if(r.parents[0]==src)missing=r.parents[1];
                        else if(r.parents[1]==src)missing=r.parents[0];
                    }
                    else if(r.parents.size()==1){
                        for(auto& [y,list]:freeUnits)if(book.matches(r,r.parents[0],y))pair(r.parents[0],y);
                        if(book.matches(r,r.parents[0],src))pair(r.parents[0],src);
                    }else{
                        // Only the best carrier for each family/rank is needed.
                        std::map<std::pair<std::string,std::string>,Species> best;
                        for(auto& [x,list]:freeUnits){
                            auto& entry=book.entries.at(x);
                            if(entry.family!=r.a && entry.family!=r.b)continue;
                            auto& old=best[{entry.family,entry.rank}];
                            if(!old || list.front()->skillSp(core.tree)>freeUnits.at(old).front()->skillSp(core.tree))old=x;
                            if(book.matches(r,src,x))pair(src,x);
                        }
                        for(auto& [key,x]:best)if(key.first==r.a)
                            for(auto& [other,y]:best)if(other.first==r.b && book.matches(r,x,y))pair(x,y);
                    }
                }
                // A named partner is useful even when the player hasn't
                // reached it. Other long-term options follow the region tier.
                if(start!=out.size() || !spend || book.precious(id))continue;
                int rank=Book::rankScore(e.rank);
                if(!missing && (e.recipes.empty() || rank>4+stage*2))continue;
                Option o;o.plan=make(core,missing?seekMate:seekBody,id,slot.size);
                auto& p=o.plan;p.a.id=missing?missing:id;
                for(auto& k:self->skills)if(k.name!=core.tree && art.talentInfo.contains(k.name) && p.keep.size()<3)
                    p.keep.push_back(k.name);
                o.inherit=core.paid/2;
                o.priority=core.value+gain-(missing?70:95)-rank*2;
                o.reason=std::move(reason);
                out.push_back(std::move(o));
            }
        }
        std::stable_sort(out.begin(),out.end(),[](auto& a,auto& b){return a.priority>b.priority;});
        std::set<std::tuple<int,Species,std::wstring>> seen;
        std::erase_if(out,[&](auto& o){
            auto& p=o.plan;
            return !seen.emplace(p.spends()?direct:p.kind,p.id,p.kind==study?p.move:L"").second;
        });
        return out;
    }

    static Trail route(const Book& book,const Slot& slot,const Snapshot& snapshot,const field::Pins& pins,
                       const SkillContext& skills,const HuntAccess& access){
        const auto& p=slot.plan;
        Trail t;if(!p.kind)return t;
        auto add=[&](Species id,int parent,Key key,const std::vector<std::wstring>& keep){
            int i=int(t.nodes.size());auto& node=t.nodes.emplace_back();
            node.id=id;node.parent=parent;node.depth=parent<0?0:t.nodes[parent].depth+1;node.keep=keep;node.end=i+1;
            node.preferred=key.uid;node.note=key.uid?(parent<0?L"指定牧场个体":L"主力传承"):L"配种";
            if(!key.uid && !p.prior.empty()){node.remakeCount=int(p.prior.size());node.priorUnits.assign(p.prior.begin(),p.prior.end());}
        };
        add(p.id,-1,p.kind==study?slot.who:p.kind==swap?p.a:Key{},p.keep);
        if(p.kind==direct){
            add(slot.who.id,0,slot.who,p.keep);add(p.a.id,0,p.a,{});
        }else if(p.kind==independent || p.kind==prepare){
            int parent=p.kind==prepare?1:0;
            if(parent)add(p.id,0,{},{});
            std::vector<std::wstring> a,b;
            auto left=p.a.get(book),right=p.b.get(book);
            for(auto& k:p.keep){
                const bool x=left && left->hasSkill(k),y=right && right->hasSkill(k);
                if(x || (!y && !parent))a.push_back(k);
                if(y)b.push_back(k);
            }
            if(parent){
                auto& body=t.nodes[1];body.keep=a;
                for(auto& k:b)if(std::find(a.begin(),a.end(),k)==a.end())body.keep.push_back(k);
            }
            add(p.a.id,parent,p.a,a);add(p.b.id,parent,p.b,b);
            if(parent){t.nodes[1].end=4;add(slot.who.id,0,slot.who,p.keep);}
        }else if(p.kind==returnTo){
            add(p.id,0,p.a,{});add(slot.who.id,0,slot.who,p.keep);
        }else if(p.later()){
            // Keep the last-generation transfer fixed. Expand the missing
            // body or partner against the current inventory and open regions.
            Trail part;
            auto goals=pins;goals.monsterSkills.erase(p.a.id);
            std::set<Species> avoid;
            if(p.kind==seekMate)avoid.insert(p.id);
            part.build(book,snapshot,goals,skills,access,p.a.id,false,std::move(avoid));
            if(part.nodes.empty())return {};
            t.estimated=part.estimated;t.limited=part.limited;
            for(auto& n:part.nodes){
                ++n.depth;++n.parent;++n.end;
                t.nodes.push_back(std::move(n));
            }
            add(slot.who.id,0,slot.who,p.keep);
        }
        auto& root=t.nodes.front();root.end=int(t.nodes.size());
        if(p.kind==prepare || p.kind==returnTo || p.kind==seekBody)root.note=L"技能配种 · 选回亲本";
        t.team.size=p.size;
        t.aim={p.keep.size()==1?Trail::practical:Trail::complete,p.keep,p.tree,p.move,p.sp};
        return t;
    }
};
}
