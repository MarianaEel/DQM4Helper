#pragma once
#include "field.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
namespace field {
struct Pins {
    std::map<Species,int> counts;
    std::map<Species,std::string> labels;
    std::vector<std::wstring> skills;
    std::map<Species,std::vector<std::wstring>> monsterSkills;
    Needs needs() const {return {counts.begin(),counts.end()};}
    size_t totalGoals() const {return counts.size()+skills.size();}
    bool hasSkill(const std::wstring& s) const {
        return std::find(skills.begin(),skills.end(),s)!=skills.end();
    }
    void toggleSkill(const std::wstring& s) {
        if(s.empty())return;
        auto it=std::find(skills.begin(),skills.end(),s);
        if(it!=skills.end())skills.erase(it);
        else skills.push_back(s);
    }
    bool hasMonsterSkill(Species id,const std::wstring& s) const {
        auto it=monsterSkills.find(id);
        if(it==monsterSkills.end())return false;
        return std::find(it->second.begin(),it->second.end(),s)!=it->second.end();
    }
    bool toggleMonsterSkill(Species id,const std::wstring& s) {
        if(!id || s.empty())return false;
        auto& list=monsterSkills[id];
        auto it=std::find(list.begin(),list.end(),s);
        if(it!=list.end()){
            list.erase(it);
            if(list.empty())monsterSkills.erase(id);
            return true;
        }
        if(list.size()>=3)return false;
        list.push_back(s);
        return true;
    }
    std::vector<std::wstring> allWantedSkills() const {
        std::vector<std::wstring> out;
        auto add=[&](const std::wstring& s){
            if(!s.empty() && std::find(out.begin(),out.end(),s)==out.end())out.push_back(s);
        };
        for(auto& s:skills)add(s);
        for(auto& [id,list]:monsterSkills)if(counts.contains(id))for(auto& s:list)add(s);
        return out;
    }
    void edit(Species id,int delta) {
        int n=std::clamp(counts[id]+delta,0,999);
        if(n)counts[id]=n;
        else {counts.erase(id);monsterSkills.erase(id);}
    }
    static std::string toUtf8(const std::wstring& w) {
        std::string s;
        for(wchar_t c:w){
            uint32_t u=uint16_t(c);
            if(u<0x80)s.push_back(char(u));
            else if(u<0x800){s.push_back(char(0xC0|(u>>6)));s.push_back(char(0x80|(u&0x3F)));}
            else{s.push_back(char(0xE0|(u>>12)));s.push_back(char(0x80|((u>>6)&0x3F)));s.push_back(char(0x80|(u&0x3F)));}
        }
        return s;
    }
    static std::wstring fromUtf8(const std::string& s) {
        std::wstring w;
        for(size_t i=0;i<s.size();){
            unsigned char c=s[i];
            if(c<0x80){w.push_back(wchar_t(c));++i;}
            else if((c&0xE0)==0xC0 && i+1<s.size()){w.push_back(wchar_t(((c&0x1F)<<6)|(s[i+1]&0x3F)));i+=2;}
            else if((c&0xF0)==0xE0 && i+2<s.size()){w.push_back(wchar_t(((c&0x0F)<<12)|((s[i+1]&0x3F)<<6)|(s[i+2]&0x3F)));i+=3;}
            else ++i;
        }
        return w;
    }
    void loadSkills(const std::filesystem::path& path) {
        skills.clear();monsterSkills.clear();
        std::ifstream stream(path);
        for(std::string line;std::getline(stream,line);){
            if(!line.empty() && line.back()=='\r')line.pop_back();
            std::istringstream row(line);
            std::string tag;
            if(!(row>>tag))continue;
            if(tag=="SKILL"){
                std::string name;
                if(row>>std::quoted(name) && !name.empty()){
                    auto w=fromUtf8(name);
                    if(!hasSkill(w))skills.push_back(std::move(w));
                }
            }else if(tag=="BUILD"){
                Species id=0;std::string name;
                if((row>>id>>std::quoted(name)) && id && !name.empty()){
                    auto w=fromUtf8(name);
                    auto& list=monsterSkills[id];
                    if(list.size()<3 && std::find(list.begin(),list.end(),w)==list.end())list.push_back(std::move(w));
                }
            }
        }
    }
    bool saveSkills(const std::filesystem::path& path) const {
        auto tmp=path; tmp+=".new";
        std::ofstream stream(tmp,std::ios::trunc);
        for(auto& s:skills)stream<<"SKILL "<<std::quoted(toUtf8(s))<<'\n';
        for(auto& [id,list]:monsterSkills)if(counts.contains(id))
            for(auto& s:list)stream<<"BUILD "<<id<<' '<<std::quoted(toUtf8(s))<<'\n';
        stream.close();
        if(!stream)return false;
        std::error_code ec;
        std::filesystem::rename(tmp,path,ec);
        return !ec;
    }
    void load(const std::filesystem::path& path) {
        std::ifstream stream(path);Species id;int n;
        for(std::string line;std::getline(stream,line);){
            std::istringstream row(line);
            if(!(row>>id>>n) || !id || n<=0 || n>999)continue;
            counts[id]=n;
            std::string name;
            if(row>>std::quoted(name) && name.size()<=127)labels[id]=name;
        }
    }
    bool save(const std::filesystem::path& path) const {
        auto tmp=path; tmp+=".new";
        std::ofstream stream(tmp,std::ios::trunc);
        for(auto [id,n]:counts){
            stream<<id<<' '<<n;
            if(labels.contains(id))stream<<' '<<std::quoted(labels.at(id));
            stream<<'\n';
        }
        stream.close();
        if(!stream)return false;
        std::error_code ec;
        std::filesystem::rename(tmp,path,ec);
        return !ec;
    }
};
inline const Actor* center(const Snapshot& s,float aspect) {
    float minDist=100;
    const Actor* nearest=nullptr;
    for(const auto& a:s.visible) {
        float x=(a.x-.5f)*aspect,y=a.y-.5f;
        if(x*x+y*y<minDist){minDist=x*x+y*y;nearest=&a;}
    }
    return nearest;
}
}
