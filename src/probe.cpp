#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include "layout.hpp"
#include "channel.hpp"
namespace fs = std::filesystem;

static void test() {
    using namespace field;
    int passed = 0;
    auto check = [&](bool ok, const char* name) {
        if (!ok) throw std::runtime_error(name);
        std::cout << "[通过] " << name << '\n';
        ++passed;
    };
    dqm4::internal::Channel model;
    auto view = [&](){return Field(model.read());};
    model.begin(1);
    Needs needs{{11,1},{11,1},{22,2}};
    Snapshot s{1,1,true,{{11,{Record::recruited,1}},{22,{Record::recruited,0}},
                         {33,{Record::seen,0}}},{{11,"甲",.4f,.5f},{33,"乙",.7f,.3f}}};
    model.publish(s);
    auto card = [&]() { return view().cards(needs).at(0); };
    check(card().shortage == 1 && card().highlighted(), "两个目标各需一只，现有一只，只分配一次");
    check(view().shortage(22,needs) == 2, "当前区域外的材料也参与统计");
    check(view().cards(needs).at(1).uncollected, "见过但没收服，标记未收集");
    s.inField = false; ++s.sequence; model.publish(s);
    check(view().cards(needs).empty(),"进入战斗隐藏原野提示");
    s.inField = true; ++s.sequence; model.publish(s);
    check(card().shortage == 1,"驯服失败，缺口不变");
    auto old = s;
    s.inventory.at(11).owned = 2; ++s.sequence; model.publish(s);
    check(!card().highlighted() && card().shortage == 0,"驯服成功后取消缺料高亮");
    model.publish(s); model.publish(old);
    check(card().shortage == 0,"忽略重复或迟到的快照");
    s.inventory.at(11).owned = 0; ++s.sequence; model.publish(s);
    check(card().shortage == 2 && !card().uncollected,"配种消耗后保留图鉴记录");
    s.inventory.erase(11); ++s.sequence; model.publish(s);
    check(!card().shortage && !card().highlighted(),"数据缺失不能当作零库存");
    s.inventory[11] = {Record::unseen,1}; ++s.sequence; model.publish(s);
    check(!card().shortage && !card().uncollected,"相互矛盾的数据不触发误报");
    s.inventory[11] = {Record::unseen,0}; ++s.sequence; model.publish(s);
    check(card().uncollected && card().shortage == 2,"同时显示未收集与配种缺口");
    model.begin(2); model.publish(s);
    check(view().cards(needs).empty() && !view().shortage(22,needs),"切换存档，丢弃旧会话");
    s.session = 2; s.sequence = 1; s.visible[1].x = -1; model.publish(s);
    check(view().cards(needs).size() == 1,"过滤屏幕外个体");
    model.disconnect(2);
    check(view().cards(needs).empty(),"断开后清空原野提示");
    model.begin(3); s.session=3;
    const auto t = Clock::now();
    s.visible = {{33,"普通",.3f,.5f},{11,"目标",.3f,.5f},{11,"边缘",.99f,.01f}};
    s.inventory[33] = {Record::recruited,2};
    ++s.sequence; model.publish(s,t);
    auto labels = hud::arrange(view().cards(needs),960,480);
    check(labels.size()==3 && labels[0].card.highlighted(),"拥挤时优先保留目标标签");
    bool valid = true;
    for (size_t i=0;i<labels.size();++i) {
        auto b = labels[i].rect;
        valid &= b.x>=0 && b.y>=0 && b.x+b.w<=960 && b.y+b.h<=480;
        for (size_t j=0;j<i;++j) valid &= !b.overlaps(labels[j].rect);
    }
    check(valid,"标签避让并限制在可见区域");
    check(hud::arrange(view().cards(needs),120,90).empty(),"窗口太小时不绘制截断标签");
    model.publish(s,t+std::chrono::seconds(1));
    auto stale = model.at(t+std::chrono::seconds(2));
    check(Field(stale).cards(needs).empty(),"重复旧帧不能延长两秒有效期");
    ++s.sequence; model.publish(s);
    check(view().cards(needs).size()==3,"新帧到达后恢复显示");
    std::cout << passed << " 项模拟测试通过，未连接游戏。\n";
}

static std::string version(const fs::path& file) {
    DWORD unused = 0;
    auto size = GetFileVersionInfoSizeW(file.c_str(), &unused);
    std::vector<BYTE> buffer(size);
    VS_FIXEDFILEINFO* info = nullptr;
    UINT len = 0;
    if (!size || !GetFileVersionInfoW(file.c_str(),0,size,buffer.data()) ||
        !VerQueryValueW(buffer.data(),L"\\",reinterpret_cast<void**>(&info),&len) ||
        len < sizeof(*info) || info->dwSignature != VS_FFI_SIGNATURE)
        throw std::runtime_error("未取得游戏文件版本");
    std::ostringstream out;
    out << HIWORD(info->dwFileVersionMS) << '.' << LOWORD(info->dwFileVersionMS)
        << '.' << HIWORD(info->dwFileVersionLS) << '.' << LOWORD(info->dwFileVersionLS);
    return out.str();
}

static int inspect(const fs::path& steamapps) {
    std::ifstream manifest(steamapps / "appmanifest_3681610.acf");
    if (!manifest) throw std::runtime_error("找不到 Steam 清单，请传入 steamapps 目录");
    std::map<std::string,std::string> meta;
    for (std::string line; std::getline(manifest,line);) {
        std::istringstream pair(line);
        std::string key,value;
        if (pair >> std::quoted(key) >> std::quoted(value)) meta.emplace(key,value);
    }
    if (meta["appid"] != "3681610" || meta["installdir"] != "DRAGON QUEST MONSTERS ４")
        throw std::runtime_error("清单与预期的 DQM4 安装目录不符");
    auto bin = steamapps / L"common\\DRAGON QUEST MONSTERS ４\\DragonQuestMonsters4\\Binaries\\Win64";
    auto ver = version(bin / L"DragonQuestMonsters4-Win64-Shipping.exe");
    bool same = meta["buildid"] == "26482399" && ver == "1.0.1.0";
    std::cout << "DQM4 Companion | 安装环境检查\nSteam " << meta["appid"]
              << "    构建 " << meta["buildid"] << "    文件版本 " << ver
              << (same ? "\n与初次记录一致，尚未验证实时兼容性。\n" : "\n版本变化，需要重新验证。\n")
              << "实时数据源未连接。未读取游戏进程或存档。\n";
    return same ? 0 : 2;
}
int wmain(int argc,wchar_t** argv) {
    SetConsoleOutputCP(CP_UTF8);
    try {
        if (argc==2 && std::wstring(argv[1])==L"--test") { test(); return 0; }
        return inspect(argc > 1 ? argv[1] : L"M:\\SteamLibrary\\steamapps");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
