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
    Needs needs() const {return {counts.begin(),counts.end()};}
    void edit(Species id,int delta) {
        int n=std::clamp(counts[id]+delta,0,999);
        if(n)counts[id]=n;else counts.erase(id);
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
