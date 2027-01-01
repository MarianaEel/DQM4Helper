#pragma once
#include "team_tactics.hpp"
#include "trail_work.hpp"

namespace hud {
// The live party is only an import source. An offline manual record must
// never take the place of a synced UID, even if its number is identical.
struct Lineup {
    enum Role { clear, strike, heal, assist, freeRole };
    enum Preference { flexible, sameStyle, stay };
    enum Kind { none, study, swap, direct, returnTo, prepare, independent, seekMate, seekBody };
    static constexpr const wchar_t* roles[]={L"群体清场",L"单体输出",L"治疗恢复",L"辅助控场",L"自由位置"};
    static constexpr const wchar_t* kinds[]={L"",L"继续培养",L"牧场换人",L"主力直传",L"选回本种",L"先合再传",L"独立培养",L"先找亲本",L"取得后传承"};
    struct Key {
        uint32_t uid=0;
        Species id=0;
        bool operator==(const Key&)const=default;
        static Key of(const Individual& u){return {u.uid,u.species};}
        const Individual* get(const Book& b)const{
            auto v=uid?b.findUnit(uid):nullptr;
            return v && v->synced && v->species==id?v:nullptr;
        }
    };
    struct Plan {
        int kind=none;
        Species id=0;
        int size=0,sp=0;
        std::wstring tree,move;
        Key a,b;
        std::vector<std::wstring> keep;
        std::set<uint32_t> prior;
        bool operator==(const Plan&)const=default;
        bool later()const{return kind==seekMate || kind==seekBody;}
        bool spends()const{return kind==direct || kind==returnTo || kind==prepare || later();}
        int pairs()const{return kind==prepare?2:kind>=direct?1:0;}
        bool fits(const Individual& u)const{
            return u.synced && u.uid && u.species==id && u.size==size && !prior.contains(u.uid) &&
                std::all_of(keep.begin(),keep.end(),[&](auto& t){return u.hasSkill(t);});
        }
    };
    struct Slot {
        Key who;
        int size=1,role=freeRole,pref=flexible;
        Plan plan;
        std::wstring style;
        bool operator==(const Slot&)const=default;
    };
    using Rows=std::vector<Slot>;
    Rows rows;
    bool bad=false;
    std::filesystem::path file;
    std::wstring message;
    static std::wstring num(int v){return std::to_wstring(v);}
    static std::wstring uid(uint32_t v){return L"#"+std::to_wstring(v);}
    static int cells(const Rows& lineup,int omit=-1){
        int result=0;
        for(int i=0;i<int(lineup.size());++i)if(i!=omit)
            result+=std::max(lineup[i].size,lineup[i].plan.size);
        return result;
    }
    static bool contains(const Rows& lineup,uint32_t id,int omit=-1){
        for(int i=0;i<int(lineup.size());++i)if(i!=omit){
            const auto& s=lineup[i];
            if(id==s.who.uid || id==s.plan.a.uid || id==s.plan.b.uid)return true;
        }
        return false;
    }
    static int infer(const Individual& u,const Profiles& art){
        int mask=TeamTactics::scan(u,art).mask;
        if(mask&TeamTactics::bit(TeamTactics::groupHeal))return heal;
        if(mask&TeamTactics::bit(TeamTactics::sweep))return clear;
        if(mask&TeamTactics::bit(TeamTactics::healing))return heal;
        if(mask&TeamTactics::bit(TeamTactics::hit))return strike;
        if(mask)return assist;
        return freeRole;
    }
    static Rows party(const Book& b,const Profiles& art){
        Rows out;
        for(auto& v:b.units)if(v.synced && v.party==1 && v.uid){
            if(v.size<1 || v.size>2 || contains(out,v.uid))return {};
            out.push_back({Key::of(v),v.size,infer(v,art)});
        }
        if(cells(out)>4)return {};
        std::stable_sort(out.begin(),out.end(),[&](auto& l,auto& r){
            return l.who.get(b)->slotMask<r.who.get(b)->slotMask;
        });
        return out;
    }
    static std::filesystem::path path(const Book& b,const std::filesystem::path& dir){
        auto p=b.partyPath(dir);
        return p.empty()?p:p.parent_path()/(L"lineup-"+p.filename().wstring().substr(5));
    }
    static bool valid(const Rows& list,const Book& book,const Profiles& art){
        if(list.size()>4 || cells(list)>4)return false;
        std::set<uint32_t> used;
        auto take=[&](Key k){return k.uid && book.entries.contains(k.id) && used.insert(k.uid).second;};
        for(auto& slot:list){
            if(!take(slot.who) || slot.size<1 || slot.size>2 || unsigned(slot.role)>freeRole || unsigned(slot.pref)>stay)return false;
            if(slot.style.size()>20 || (!slot.style.empty() && slot.pref!=sameStyle))return false;
            const auto& p=slot.plan;
            if(!p.kind){if(p!=Plan{})return false;continue;}
            if(unsigned(p.kind)>seekBody || !book.entries.contains(p.id) || p.size<1 || p.size>2 ||
               p.sp<1 || p.sp>999 || p.keep.empty() || p.keep.size()>3 || p.keep.front()!=p.tree ||
               p.prior.size()>4096 || !art.talentInfo.contains(p.tree))return false;
            const auto& steps=art.talentInfo.at(p.tree).steps;
            if(std::none_of(steps.begin(),steps.end(),[&](auto& step){return step.sp==p.sp && step.effect==p.move;}))return false;
            if(!slot.style.empty() && (!art.abilities.contains(p.move) || art.abilities.at(p.move).kind!=slot.style))return false;
            std::set<std::wstring> seen;
            for(auto& t:p.keep)if(!art.talentInfo.contains(t) || !seen.insert(t).second)return false;
            if(p.kind==study){
                if(p.id!=slot.who.id || p.size!=slot.size || p.a!=Key{})return false;
            }else if(p.later()){
                if(p.a.uid || !book.entries.contains(p.a.id) || (p.kind==seekBody && p.id!=p.a.id))return false;
            }else if(!take(p.a))return false;
            if((p.pairs() && (slot.size!=p.size || p.id==slot.who.id)) || (!p.pairs() && !p.prior.empty()))return false;
            if(slot.pref==stay && p.kind!=study)return false;
            if((p.kind==swap || p.kind==returnTo) && p.a.id!=p.id)return false;
            if(p.kind==prepare || p.kind==independent){if(!take(p.b))return false;}
            else if(p.b!=Key{})return false;
            if(p.pairs() && p.kind!=returnTo && p.kind!=seekBody){
                Species left=p.kind==direct || p.kind==seekMate?slot.who.id:p.b.id;
                auto& rules=book.entries.at(p.id).recipes;
                if(std::none_of(rules.begin(),rules.end(),[&](auto& r){return r.condition.empty() && book.matches(r,left,p.a.id);}))return false;
            }
        }
        return true;
    }
    static bool read(const std::filesystem::path& f,const Book& book,const Profiles& art,Rows& result){
        std::error_code ec;
        if(f.empty() || !std::filesystem::exists(f,ec)){result.clear();return !ec;}
        if(std::filesystem::file_size(f,ec)>131072 || ec)return false;
        std::ifstream in(f);
        std::string tag;
        int count;
        if(!(in>>tag>>count) || (tag!="LINEUP1" && tag!="LINEUP2") || unsigned(count)>4)return false;
        Rows next(count);
        for(auto& r:next){
            auto& p=r.plan;
            if(!(in>>r.who.uid>>r.who.id>>r.size>>r.role>>r.pref>>p.kind))return false;
            if(tag=="LINEUP2"){
                std::string style;
                if(!(in>>std::quoted(style)))return false;
                r.style=field::Pins::fromUtf8(style);
            }
            if(!p.kind)continue;
            std::string move,talent;
            int keep,prior;
            if(!(in>>p.id>>p.size>>p.sp>>std::quoted(move)>>p.a.uid>>p.a.id>>p.b.uid>>p.b.id>>keep) || keep<1 || keep>3)return false;
            p.move=field::Pins::fromUtf8(move);
            for(int i=0;i<keep;++i){
                if(!(in>>std::quoted(talent)))return false;
                p.keep.push_back(field::Pins::fromUtf8(talent));
            }
            p.tree=p.keep.front();
            if(!(in>>prior) || unsigned(prior)>4096)return false;
            for(int i=0;i<prior;++i){
                uint32_t id;
                if(!(in>>id) || !id || !p.prior.insert(id).second)return false;
            }
        }
        if(!(in>>std::ws).eof() || !valid(next,book,art))return false;
        result=std::move(next);return true;
    }
    void protect(Book& b)const{
        b.lineupKeys.clear();
        for(auto& r:rows){
            const auto& p=r.plan;
            b.lineupKeys[{r.who.uid,r.who.id}]=p.spends()?p.id:0;
            for(auto k:{p.a,p.b})if(k.uid)b.lineupKeys[{k.uid,k.id}]=p.pairs()?p.id:0;
        }
        // Protect a unique new match while the child earns its remaining
        // skill points. Binding the actual successor still needs a click.
        for(auto& r:rows)if(r.plan.pairs()){
            const Individual* match=nullptr;
            for(auto& u:b.units)if(r.plan.fits(u) && !contains(rows,u.uid)){
                if(match){match=nullptr;break;}
                match=&u;
            }
            if(match)b.lineupKeys.emplace(std::pair{match->uid,match->species},0);
        }
        for(auto& u:b.units)b.applyLineup(u);
        b.dirty=true;
    }
    bool sync(Book& b,const Profiles& art,const std::filesystem::path& dir,bool force=false){
        auto next=path(b,dir);
        bool changed=file!=next;
        if(!force && !changed)return false;
        if(changed){rows.clear();file=next;message.clear();}
        Rows value;
        bool error=!read(next,b,art,value);
        if(!changed && error==bad && (error || rows==value))return false;
        bad=error;
        if(!bad)rows=std::move(value);
        protect(b);return true;
    }
    bool commit(Book& b,const Profiles& art,const std::filesystem::path& dir,Rows next){
        if(file.empty() || file!=path(b,dir) || bad || !valid(next,b,art)){message=L"档案或计划无效，未保存";return false;}
        auto lock=file;lock+=L".lock";
        HANDLE guard=CreateFileW(lock.c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_FLAG_DELETE_ON_CLOSE,nullptr);
        if(guard==INVALID_HANDLE_VALUE){message=L"暂时无法写入，请检查目录或稍后重试";return false;}
        Rows disk;
        if(!read(file,b,art,disk) || rows!=disk){
            CloseHandle(guard);sync(b,art,dir,true);message=L"另一窗口已更新主力，请重新核对";return false;
        }
        auto tmp=file;tmp+=L".tmp";
        std::ofstream out(tmp);
        out<<"LINEUP2 "<<next.size()<<'\n';
        for(auto& r:next){
            const auto& p=r.plan;
            out<<r.who.uid<<' '<<r.who.id<<' '<<r.size<<' '<<r.role<<' '<<r.pref<<' '<<p.kind
               <<' '<<std::quoted(field::Pins::toUtf8(r.style));
            if(p.kind){
                out<<' '<<p.id<<' '<<p.size<<' '<<p.sp<<' '<<std::quoted(field::Pins::toUtf8(p.move))
                   <<' '<<p.a.uid<<' '<<p.a.id<<' '<<p.b.uid<<' '<<p.b.id<<' '<<p.keep.size();
                for(auto& k:p.keep)out<<' '<<std::quoted(field::Pins::toUtf8(k));
                out<<' '<<p.prior.size();
                for(auto id:p.prior)out<<' '<<id;
            }
            out<<'\n';
        }
        out.close();
        bool ok=out && MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
        CloseHandle(guard);
        if(!ok){message=L"无法保存主力，请检查目录权限";return false;}
        rows=std::move(next);message.clear();protect(b);return true;
    }
};
}
