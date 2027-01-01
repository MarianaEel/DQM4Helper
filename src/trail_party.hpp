#pragma once
#include "ranch.hpp"

namespace hud {
// A team update can arrive while a card is being clicked. Bind every edit
// to a single profile and formation, including species for recycled UIDs.
struct TrailParty {
    using Cells=std::array<uint32_t,8>;
    struct Roster {
        Cells placed{},unknown{};
        std::map<uint32_t,Species> species;
        bool operator==(const Roster&)const=default;
        explicit Roster(const RanchProfile& book){
            int next[2]{};
            for(const auto& u:book.units)if(u.uid && (u.party==1 || u.party==2)){
                const int row=u.party-1;
                species.emplace(u.uid,u.species);
                if(!u.slotMask){
                    if(next[row]<4)unknown[4*row+next[row]++]=u.uid;
                }else for(int k=0;k<4;++k)if(u.slotMask&(1u<<k))placed[4*row+k]=u.uid;
            }
        }
        bool hasUnknown()const{return std::any_of(unknown.begin(),unknown.end(),[](auto uid){return uid!=0;});}
    };
    Roster roster;
    std::filesystem::path file;
    PartyPolicy draft;
    bool byMember=false;
    std::wstring error;

    template<class UI> explicit TrailParty(const UI& u):roster(u.book),file(u.book.partyPath(u.directory)),
        draft(u.book.partyPolicy),byMember(roster.hasUnknown()){
        std::erase_if(draft.unplaced,[&](const auto& item){
            const auto* unit=u.book.findUnit(std::get<0>(item.first));
            return !unit || unit->slotMask || PartyPolicy::key(*unit)!=item.first;
        });
    }
    template<class UI> bool matches(const UI& u)const{
        return file==u.book.partyPath(u.directory) && roster==Roster(u.book);
    }
    bool guarded(const Individual& unit)const{
        auto rule=draft.rule(unit);
        return rule==Individual::Guard::lock || (rule==Individual::Guard::standard && unit.party==1);
    }
    void toggle(const RanchProfile& book,int i){
        if(i<0 || i>=8 || file.empty())return;
        if(byMember){
            if(auto unit=book.findUnit(roster.unknown[i]))
                draft.unplaced[PartyPolicy::key(*unit)]=!guarded(*unit);
        }else draft.toggle(i);
        error.clear();
    }
    template<class UI,class Desk>
    void paint(UI& u,Desk& d,Graphics& g,int width,int height)const{
        d.links.clear();
        SolidBrush shade{Color(0xbc080f18)};g.FillRectangle(&shade,0,0,width,height);
        constexpr int w=956,h=562;
        const int x=(width-w)/2,y=(height-h)/2;
        pill(g,{x,y,w,h},0xff152235,0xff47627f);
        text(g,L"出战保护",x+25,y+17,130,22,white,true);
        text(g,u.book.activeLabel()+(u.offline?L"  ·  离线快照":L"  ·  游戏同步"),x+146,y+24,363,14,soft);
        if(roster.hasUnknown()){
            d.button(g,{x+592,y+14,138,34},L"未同步位置的队员",Desk::partyMode,1,byMember);
            d.button(g,{x+738,y+14,132,34},L"按槽位保护",Desk::partyMode,0,!byMember);
        }
        d.button(g,{x+w-60,y+14,36,34},L"×",Desk::cancelParty);
        const bool stale=!matches(u);
        const bool editable=!file.empty() && !stale && !u.reserveLoadError;
        text(g,byMember?L"快照没有槽位编号。点队员可单独放行，下一次同步到位置后改用槽位设置。":
             L"点卡片切换保护。换人后保护跟着槽位走，同一只占多格时有一格保护就会保留。",
             x+26,y+59,w-52,14,skyBlue);
        for(int row=0;row<2;++row){
            const int rowY=y+92+row*179;
            text(g,row?L"替补队伍":L"出战队伍",x+26,rowY,134,15,white,true);
            rule(g,x+115,rowY+10,w-140);
            for(int col=0;col<4;++col){
                int i=row*4+col;
                const auto* unit=u.book.findUnit((byMember?roster.unknown:roster.placed)[i]);
                const bool enabled=editable && (!byMember || unit);
                const bool protect=byMember?unit && guarded(*unit):(draft.mask()&(1u<<i))!=0;
                const bool advance=!row && (unit?draft.rule(*unit)==Individual::Guard::standard:bool(draft.automatic()&(1u<<i)));
                const Box card{x+25+col*229,rowY+29,218,137};
                const bool hot=enabled && d.inside(card,d.mx,d.my);
                const DWORD color=protect?gold:mint;
                pill(g,card,hot?0xff2c425d:protect?0xff292e37:0xff192c3b,hot?white:protect?0xff947148:0xff356162);
                if(enabled)d.add(card,Desk::partyToggle,i);
                const int a=card.x+13,b=card.y;
                text(g,byMember?L"个体":std::to_wstring(col+1)+L" 号位",a,b+10,81,13,soft,true);
                if(!byMember || unit){
                    pill(g,{a+103,b+7,89,25},protect?0xff49392c:0xff133a37,color);
                    text(g,advance?L"可进阶":protect?L"已保护":L"可作亲本",a+(protect?126:119),b+10,78,13,color,true);
                }
                if(unit){
                    u.art.icon(g,unit->species,a,b+42,48);
                    text(g,u.book.name(unit->species),a+56,b+40,140,16,white,true);
                    text(g,L"#"+std::to_wstring(unit->uid)+(unit->level>0?L"   Lv."+std::to_wstring(unit->level):L""),
                         a+57,b+65,138,13,soft);
                    const bool other=!byMember && !protect && guarded(*unit);
                    const auto note=unit->reserved?L"个体已保留 · 优先生效":unit->lineup?L"队伍或培养计划另有保留":other?L"同一只的其他槽位受保护":
                        advance?L"直系升级时可带走技能":protect?L"自动选材会跳过":L"可参与自动选材";
                    text(g,note,a,b+103,194,13,unit->reserved || unit->lineup || other?gold:soft);
                }else{
                    text(g,byMember?L"—":roster.hasUnknown() || roster.species.empty()?L"待同步":L"空位",
                         a,b+51,164,17,soft,true);
                    if(!byMember)text(g,L"队员入位后生效",a,b+103,194,13,soft);
                }
            }
        }
        const auto note=stale?L"存档或队员已变化，请关闭后重新核对。":file.empty()?L"请先同步存档或选择本地档案。":
            u.reserveLoadError?L"个体保留记录读取失败，请先检查档案。":!error.empty()?error.c_str():
            u.book.partyPolicyError?L"队伍设置读取失败，已暂时全保护。保存将替换损坏的设置。":
            byMember?L"只调整当前列出的个体。点右上角「按槽位保护」可提前设置新阵容。":
            L"个体保留优先于槽位。这里只改选材规则，不会更改游戏队伍。";
        text(g,note,x+26,y+455,w-52,14,!editable || !error.empty() || u.book.partyPolicyError?gold:soft);
        rule(g,x+24,y+486,w-48);
        if(editable)d.button(g,{x+25,y+504,124,36},L"恢复默认",Desk::partyDefault);
        d.button(g,{x+w-293,y+504,110,36},L"取消  Esc",Desk::cancelParty);
        if(editable)d.button(g,{x+w-171,y+504,146,36},L"保存并刷新",Desk::applyParty,0,true);
    }
};
}
