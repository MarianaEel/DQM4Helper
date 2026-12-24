#pragma once
#include "v1.hpp"
#include <locale>
#include <sstream>
#include <iomanip>

namespace dqm4::v1 {
inline std::string encode(const Reading& reading) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    auto quote=[&](const std::string& s){
        out << '"';
        for(unsigned char c:s){
            if(c=='"' || c=='\\') out << '\\' << char(c);
            else if(c<32) out << "\\u00" << std::hex << std::setw(2) << std::setfill('0') << int(c) << std::dec;
            else out << char(c);
        }
        out << '"';
    };
    static constexpr const char* status[]={"waiting","ready","disconnected","stale"};
    static constexpr const char* records[]={"unknown","unseen","seen","recruited"};
    out << "{\"schema\":\"dqm4.v1\",\"status\":\"" << status[int(reading.status)] << '"';
    if(!reading.data || reading.status!=Status::ready) return out.str()+",\"snapshot\":null}";
    const auto& s=*reading.data;
    out << ",\"ageMs\":" << reading.age.count() << ",\"snapshot\":{\"source\":\""
        << (s.origin==Origin::replay?"replay":s.origin==Origin::steam?"steam":"qa") << "\",\"session\":\"" << s.session
        << "\",\"sequence\":\"" << s.sequence << "\",\"inField\":" << std::boolalpha << s.inField
        << ",\"inventory\":[";
    bool first=true;
    for(const auto& [id,stock]:s.inventory) {
        if(!first)out<<',';
        first=false;
        out << "{\"species\":" << id << ",\"record\":\"" << records[int(stock.record)]
            << "\",\"owned\":" << (stock.owned?std::to_string(*stock.owned):"null") << '}';
    }
    out << "],\"visible\":[";
    first=true;
    for(const auto& a:s.visible) {
        if(!first)out<<',';
        first=false;
        out << "{\"species\":" << a.species << ",\"label\":";
        quote(a.label);
        out << ",\"x\":" << a.x << ",\"y\":" << a.y << ",\"level\":"
            << (a.level?std::to_string(*a.level):"null") << '}';
    }
    return out.str()+"]}}";
}
}
