#pragma once
#include "routes.hpp"
#include <array>
#include <set>
namespace hud {
struct MedalSpot {const wchar_t *area,*hint,*type;bool fixed;};
inline constexpr MedalSpot spots[]={
    {L"枯木城",L"驯服 Q 第 5 题，奖励 10 枚",L"任务",true},
    {L"漉漉湿原",L"登上悬崖，检查崖顶宝箱",L"固定",true},
    {L"沉默祠堂 · 地下 1 层",L"南侧宝箱",L"固定",true},
    {L"涡流海底",L"东侧宝箱",L"固定",true},
    {L"沉船 · 上层",L"西北角宝箱",L"固定",true},
    {L"沉船 · 下层",L"东北角宝箱",L"固定",true},
    {L"枯木平原",L"沿途检查木箱",L"随机",false},
    {L"沉默祠堂 · 地下 1 层",L"西北角木箱",L"随机",false},
    {L"盛夏海岸",L"西北小岛的木箱",L"随机",false},
    {L"盛夏海岸",L"中央小岛的木箱",L"随机",false},
    {L"沉船 · 下层",L"东南角的罐子",L"随机",false},
    {L"沉船 · 下层",L"北边木箱",L"随机",false},
    {L"沉船 · 下层",L"东北木箱",L"随机",false},
    {L"沉船 · 下层",L"西北木箱",L"随机",false},
    {L"沉船 · 下层",L"西南木箱",L"随机",false},
    {L"沉船 · 上层",L"北侧偏西小房间里的罐子",L"随机",false},
    {L"沉船 · 上层",L"北侧偏东小房间里的罐子",L"随机",false},
    {L"沉船 · 上层",L"东北角的罐子",L"随机",false},
    {L"紫电梯田",L"在被遗忘的水田附近找宝箱",L"固定",true},
    {L"机关大宅 · 1 楼",L"东北角宝箱",L"固定",true},
    {L"机关大宅 · 地下 1 楼",L"东北角宝箱",L"固定",true},
    {L"树冰地区",L"西北宝箱",L"固定",true},
    {L"灾祸之塔 · 2 楼",L"东侧宝箱",L"固定",true},
    {L"大树地区",L"西南宝箱",L"固定",true},
    {L"丰收神殿 · 1 楼",L"西北宝箱",L"固定",true},
    {L"丰收神殿 · 地下 1 楼",L"爬上东北角梯子后开箱",L"固定",true},
    {L"菠萝宫殿 · 下层",L"东边小房间里的宝箱",L"固定",true},
    {L"愁叹魔巢 · 6 楼",L"从中央向东找宝箱",L"固定",true},
    {L"愁叹魔巢 · 11 楼",L"东北宝箱",L"固定",true},
    {L"愁叹魔巢 · 3 楼",L"北侧宝箱",L"固定",true},
    {L"枯木城",L"检查城堡东南侧房间的罐子",L"固定",true},
    {L"枯木镇",L"打破小徽章兑换处的罐子",L"固定",true},
    {L"丰收神殿 · 2 楼",L"东侧房间的宝箱",L"固定",true},
    {L"愁叹魔巢 · 6 楼",L"房间中央略偏北的罐子",L"随机",false},
    {L"愁叹魔巢 · 6 楼",L"东侧的罐子",L"随机",false},
    {L"愁叹魔巢 · 6 楼",L"南侧的罐子",L"随机",false},
};
inline bool medalCandidate(Species id){return id==Book::offset+20 || id==Book::offset+292 || id==Book::offset+304 || id==Book::offset+370;}
struct Profiles {
    // stats.tsv lists three shared traits, then three L-only additions.
    static constexpr int traitLevel[6]={1,20,40,1,1,60};
    static constexpr int matureLevel=traitLevel[5];
    static constexpr bool unlocked(int slot,int level){
        return traitLevel[slot]<=std::max(1,level); // Unknown level guarantees initial traits only.
    }
    struct Stats {int cap[6]{};std::wstring traits[6];};
    struct Milestone { int sp; std::wstring effect; };
    struct TalentInfo {
        std::wstring name, summary, evo;
        std::vector<Species> owners;
        std::vector<Milestone> steps;
    };
    struct Ability {
        std::wstring kind,target,cost,description;
        std::set<std::wstring> tags;
        // Fractions, "全部 MP" and passives cannot be compared as fixed costs.
        int fixedMp()const{
            if(cost==L"不耗 MP")return 0;
            if(!cost.ends_with(L" MP") || cost.size()<=3 || cost.size()>12 ||
               cost.find_first_not_of(L"0123456789")!=cost.size()-3)return INT_MAX;
            return _wtoi(cost.c_str());
        }
    };
    std::set<std::wstring> effectTags;
    std::map<std::wstring,Ability> abilities;
    // Every page renders at most one SP table. Use the actual painted cells for hit testing.
    std::vector<Box> stepHits;
    int hoverStep=-1;
    std::map<Species,Stats> profiles;
    std::map<Species,std::wstring> catalogNumbers;
    std::map<Species,std::wstring> innateSkill;
    std::map<std::wstring,TalentInfo> talentInfo;
    std::vector<std::wstring> talentOrder;
    SkillContext skillCtx;
    std::map<Species,std::vector<std::wstring>> randomSkills;
    std::map<std::wstring,std::wstring> traitDesc;
    std::vector<std::pair<Box,std::wstring>> traitHits;
    Box skillHit{};
    std::wstring skillHitName;
    int maxCap[6]{};
    std::set<Species> wanted,inFlight,fromWiki;
    std::map<Species,ULONGLONG> retry;
    HANDLE worker=nullptr,bulkWorker=nullptr;
    bool online=false,canFetch=false;
    int cachedCount=0,totalCount=0;
    ULONGLONG lastCountAt=0;
    ~Profiles(){if(worker)CloseHandle(worker);if(bulkWorker)CloseHandle(bulkWorker);}
    std::filesystem::path findPython() const {
        wchar_t home[2048]{};
        DWORD length=GetEnvironmentVariableW(L"USERPROFILE",home,2048);
        std::filesystem::path python;
        std::error_code ec;
        if(length && length<2048){
            for(auto env:{L"miniconda3",L"anaconda3"}){
                auto path=std::filesystem::path(home)/env/L"python.exe";
                if(std::filesystem::is_regular_file(path,ec)){python=path;break;}
            }
        }
        if(python.empty()){
            wchar_t path[32768]{},dirs[32768]{};
            length=GetEnvironmentVariableW(L"PATH",dirs,32768);
            if(length && length<32768){
                auto count=SearchPathW(dirs,L"python.exe",nullptr,32768,path,nullptr);
                if(count && count<32768)python=path;
            }
        }
        return python;
    }
    void refreshCacheCount(){
        int n=0;
        std::error_code ec;
        auto portraits=root/L"portraits";
        auto cache=root.parent_path()/L"build"/L"wiki-icons";
        for(auto& [id,_]:profiles){
            auto filename=std::to_wstring(id-Book::offset)+L".png";
            if(std::filesystem::is_regular_file(portraits/filename,ec) ||
               std::filesystem::is_regular_file(cache/filename,ec))++n;
        }
        cachedCount=n;
        totalCount=int(profiles.size());
        lastCountAt=GetTickCount64();
    }
    bool bulkRunning() const {return bulkWorker!=nullptr;}
    bool startBulk(HWND hwnd){
#ifdef DQM4_PUBLIC_BUILD
        (void)hwnd;return false;
#else
        if(!canFetch || bulkWorker)return false;
        auto script=root.parent_path()/L"src"/L"wiki_icons.py";
        auto python=findPython();
        std::error_code ec;
        if(!python.is_absolute() || !std::filesystem::is_regular_file(script,ec))return false;
        std::wstring cmd=L"\""+python.wstring()+L"\" -I \""+script.wstring()+L"\" --all";
        STARTUPINFOW startup{};startup.cb=sizeof(startup);
        PROCESS_INFORMATION process{};
        if(CreateProcessW(python.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,
                          root.c_str(),&startup,&process)){
            CloseHandle(process.hThread);bulkWorker=process.hProcess;
            refreshCacheCount();
            if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);
            return true;
        }
        return false;
#endif
    }
    void tick(HWND hwnd){
#ifdef DQM4_PUBLIC_BUILD
        (void)hwnd;
#else
        if(!canFetch)return;
        if(bulkWorker){
            if(WaitForSingleObject(bulkWorker,0)!=WAIT_TIMEOUT){
                CloseHandle(bulkWorker);bulkWorker=nullptr;
                for(auto it=custom.begin();it!=custom.end();){
                    if(!it->second)it=custom.erase(it);
                    else ++it;
                }
                retry.clear();
                refreshCacheCount();
                InvalidateRect(hwnd,nullptr,FALSE);
                return;
            }
            if(GetTickCount64()-lastCountAt>=800){
                int prev=cachedCount;
                refreshCacheCount();
                if(cachedCount!=prev)InvalidateRect(hwnd,nullptr,FALSE);
            }
        }
        if(worker){
            if(WaitForSingleObject(worker,0)==WAIT_TIMEOUT)return;
            CloseHandle(worker);worker=nullptr;
            for(auto id:inFlight)custom.erase(id);
            inFlight.clear();
            refreshCacheCount();
            InvalidateRect(hwnd,nullptr,FALSE);return;
        }
        if(!online || wanted.empty() || bulkWorker)return;
        auto now=GetTickCount64();
        std::wstring args;
        for(auto id:wanted){
            if(retry[id]>now)continue;
            retry[id]=now+60000;
            args+=L" "+std::to_wstring(id-Book::offset);
            inFlight.insert(id);
            if(inFlight.size()>=6)break;
        }
        if(args.empty())return;
        auto script=root.parent_path()/L"src"/L"wiki_icons.py";
        auto python=findPython();
        std::error_code ec;
        if(!python.is_absolute() || !std::filesystem::is_regular_file(script,ec)){inFlight.clear();return;}
        std::wstring cmd=L"\""+python.wstring()+L"\" -I \""+script.wstring()+L"\""+args;
        STARTUPINFOW startup{};startup.cb=sizeof(startup);
        PROCESS_INFORMATION process{};
        if(CreateProcessW(python.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,
                          root.c_str(),&startup,&process)){
            CloseHandle(process.hThread);worker=process.hProcess;
        }else inFlight.clear();
        InvalidateRect(hwnd,nullptr,FALSE);
#endif
    }
    std::filesystem::path root;
    std::map<Species,std::unique_ptr<Bitmap>> custom;
    std::unique_ptr<Bitmap> banner;
    void load(std::filesystem::path data){
        // Scale once on menu initialization. No image I/O in the field render loop.
        banner.reset();
        wchar_t fromLauncher[32768]{};
        auto length=GetEnvironmentVariableW(L"DQM4_LOCAL_HERO",fromLauncher,32768);
        std::vector<std::filesystem::path> candidates={data/L"home"/L"library_hero.jpg"};
        if(length>0 && length<32768 && fromLauncher[1]==L':' && fromLauncher[2]==L'\\'){
            std::filesystem::path path(fromLauncher);
            if((path.filename()==L"library_hero.jpg" || path.filename()==L"3681610_library_hero.jpg")
                && path.wstring().find(L"\\appcache\\librarycache\\")!=std::wstring::npos)candidates.push_back(path);
        }
        candidates.push_back(data/L"meadow.png");
        for(auto& file:candidates){
            std::error_code ec;
            if(!std::filesystem::is_regular_file(file,ec) || std::filesystem::file_size(file,ec)>16*1024*1024)continue;
            Bitmap original(file.c_str());
            if(original.GetLastStatus()!=Ok || !original.GetWidth() || !original.GetHeight() ||
               uint64_t(original.GetWidth())*original.GetHeight()>20000000)continue;
            banner=std::make_unique<Bitmap>(288,63,PixelFormat32bppPARGB);
            Graphics strip(banner.get());strip.SetInterpolationMode(InterpolationModeHighQualityBicubic);
            if(strip.DrawImage(&original,0,-7,288,93)!=Ok){banner.reset();continue;}
            LinearGradientBrush fade(Point(0,0),Point(288,0),Color(journalInk),Color(journalInk));
            Color tones[]={Color(journalInk),Color(journalInk),Color(0x18101622),Color(0x18101622),Color(journalInk)};
            REAL stops[]={0.f,.31f,.45f,.79f,1.f};
            fade.SetInterpolationColors(tones,stops,5);
            strip.FillRectangle(&fade,0,0,288,63);
            break;
        }
        root=data;
        online=canFetch=false;
#ifndef DQM4_PUBLIC_BUILD
        std::error_code ec;
        canFetch=std::filesystem::is_regular_file(data/L"wiki.tsv",ec) &&
                 std::filesystem::is_regular_file(data.parent_path()/L"src"/L"wiki_icons.py",ec);
        if(canFetch)std::ifstream(data.parent_path()/L"build"/L"wiki.ini")>>online;
#endif
        catalogNumbers.clear();
        std::ifstream locations(data/L"locations.tsv");
        for(std::string line;std::getline(locations,line);){
            std::istringstream row(line);
            Species id;std::string number;
            if(row>>id>>number)catalogNumbers[id+Book::offset]=wide(number);
        }
        std::ifstream in(data/L"stats.tsv");
        for(std::string line;std::getline(in,line);){
            std::istringstream row(line);
            Species id;Stats info;
            if(!(row>>id))continue;
            for(int& cap:info.cap)row>>cap;
            for(auto& trait:info.traits){std::string label;row>>label;trait=wide(label);}
            if(!row)continue;
            profiles[id+Book::offset]=info;
            for(int j=0;j<6;++j)maxCap[j]=std::max(maxCap[j],info.cap[j]);
        }
        traitDesc.clear();
        std::ifstream tin(data/L"traits.tsv");
        for(std::string line;std::getline(tin,line);){
            auto tab=line.find('\t');
            if(tab==std::string::npos || !tab)continue;
            traitDesc[wide(line.substr(0,tab))]=wide(line.substr(tab+1));
        }
        innateSkill.clear();
        std::ifstream sin(data/L"skills.tsv");
        for(std::string line;std::getline(sin,line);){
            auto tab=line.find('\t');
            if(tab==std::string::npos || !tab)continue;
            Species sid=Species(std::stoul(line.substr(0,tab)));
            innateSkill[sid+Book::offset]=wide(line.substr(tab+1));
        }
        abilities.clear();effectTags.clear();
        std::ifstream effects(data/L"ability_effects.tsv");
        for(std::string line;std::getline(effects,line);){
            std::istringstream row(line);
            std::string name,kind,target,cost,desc;
            if(std::getline(row,name,'\t') && std::getline(row,kind,'\t') &&
               std::getline(row,target,'\t') && std::getline(row,cost,'\t') && std::getline(row,desc,'\t') &&
               !name.empty() && !desc.empty()){
                Ability a{wide(kind),wide(target),cost=="-"?L"":wide(cost),wide(desc),{}};
                for(std::string tag;row>>tag;)a.tags.insert(wide(tag));
                effectTags.insert(a.tags.begin(),a.tags.end());
                abilities[wide(name)]=std::move(a);
            }
        }
        stepHits.clear();hoverStep=-1;
        talentInfo.clear();
        talentOrder.clear();
        std::ifstream tlin(data/L"talents.tsv");
        for(std::string line;std::getline(tlin,line);){
            auto t1=line.find('\t');
            if(t1==std::string::npos || !t1)continue;
            auto t2=line.find('\t',t1+1);
            if(t2==std::string::npos)continue;
            std::wstring name=wide(line.substr(0,t1));
            std::wstring sum=wide(line.substr(t1+1,t2-t1-1));
            std::wstring evo=wide(line.substr(t2+1));
            if(sum==L"-")sum.clear();
            if(evo==L"-")evo.clear();
            if(!talentInfo.contains(name))talentOrder.push_back(name);
            talentInfo[name]={name,std::move(sum),std::move(evo),{},{}};
        }
        std::ifstream points(data/L"skill_points.tsv");
        for(std::string line;std::getline(points,line);){
            std::istringstream row(line);
            std::string key,field;
            if(!std::getline(row,key,'\t'))continue;
            auto it=talentInfo.find(wide(key));
            if(it==talentInfo.end())continue;
            std::vector<Milestone> steps;
            while(std::getline(row,field,'\t')){
                std::istringstream cell(field);
                int sp=0;
                std::string effect;
                if(!(cell>>sp) || sp<=0 || (!steps.empty() && sp<=steps.back().sp) ||
                   !std::getline(cell>>std::ws,effect) || effect.empty() || steps.size()>=10){
                    steps.clear();break;
                }
                steps.push_back({sp,wide(effect)});
            }
            it->second.steps=std::move(steps);
        }
        for(auto& [sid,sname]:innateSkill){
            if(auto it=talentInfo.find(sname);it!=talentInfo.end())it->second.owners.push_back(sid);
        }
        skillCtx={};
        randomSkills.clear();
        for(auto& [name,ti]:talentInfo){
            auto& node=skillCtx.talents[name];
            node.name=name;node.owners=ti.owners;
            if(!ti.steps.empty())node.maxSp=ti.steps.back().sp;
        }
        // Localized descriptions are for display only. Read the rules independently.
        std::ifstream rules(data/L"skill_sources.tsv");
        for(std::string line;std::getline(rules,line);){
            std::istringstream row(line);
            std::string key,mode,value;
            if(!std::getline(row,key,'\t') || !std::getline(row,mode,'\t'))continue;
            auto name=wide(key);
            if(!talentInfo.contains(name))continue;
            auto& node=skillCtx.talents.at(name);
            auto& info=talentInfo.at(name);
            if(mode=="random"){
                node.kind=SkillNode::random;
                for(Species raw;row>>raw;){
                    Species id=raw+Book::offset;
                    if(!innateSkill.contains(id))continue;
                    randomSkills[id].push_back(name);
                    node.owners.push_back(id);
                }
                info.owners=node.owners;
                node.requirement=L"同种怪物的随机技能也可能不同";
            }else if(mode=="reward"){
                node.kind=SkillNode::reward;
                std::getline(row,value);node.requirement=wide(value);
            }else{
                if(mode=="points"){
                    node.kind=SkillNode::evolve;
                    std::getline(row,value,'\t');
                    std::istringstream spRule(value);
                    if(int n=0;spRule>>n && n>0 && n<=200)node.requiredSp=n;
                    node.requirement=L"合计 "+wide(value)+L" SP";
                }else{
                    if(mode=="allMax")node.kind=SkillNode::combine;
                    else if(mode=="anyMax")node.kind=SkillNode::pair;
                    else if(mode=="requiredAny")node.kind=SkillNode::requiredPair;
                    else continue;
                    node.requirement=L"两项技能都要点满";
                }
                while(std::getline(row,value,'\t'))node.inputs.push_back(wide(value));
            }
            if(node.kind==SkillNode::random || node.kind==SkillNode::reward)
                info.evo=node.requirement+(info.evo.empty()?L"":L"。"+info.evo);
        }
        refreshCacheCount();
    }
    bool matchesTrait(Species id,const std::wstring& q,int size,bool exact)const{
        auto it=profiles.find(id);
        if(it==profiles.end())return false;
        // The dex searches both sizes. An S build cannot access L additions.
        for(int j=0;j<(size==1?3:6);++j){
            const auto& t=it->second.traits[j];
            if(exact?t==q:t.find(q)!=std::wstring::npos)return true;
        }
        return false;
    }
    bool matches(Species id,const std::wstring& q,int size=0)const{
        if(matchesTrait(id,q,size,false))return true;
        if(randomSkills.contains(id))
            for(const auto& skill:randomSkills.at(id))if(skill.find(q)!=std::wstring::npos)return true;
        if(auto sit=innateSkill.find(id);sit!=innateSkill.end()){
            if(sit->second.find(q)!=std::wstring::npos)return true;
            if(auto tit=talentInfo.find(sit->second);tit!=talentInfo.end()){
                if(tit->second.summary.find(q)!=std::wstring::npos || tit->second.evo.find(q)!=std::wstring::npos)return true;
            }
        }
        return false;
    }
    bool icon(Graphics& g,Species id,int x,int y,int size){
        if(!custom.contains(id)){
            auto filename=std::to_wstring(id-Book::offset)+L".png";
            auto& image=custom[id];
            std::error_code ec;
            for(auto folder:{root/L"portraits",root.parent_path()/L"build"/L"wiki-icons",root/L"home"}){
                auto file=folder/filename;
                if(!std::filesystem::is_regular_file(file,ec))continue;
                if(folder.filename()==L"wiki-icons"){
                    auto stamp=std::filesystem::last_write_time(file,ec);
                    if(!ec && decltype(stamp)::clock::now()-stamp>std::chrono::hours(24*365))continue;
                }
                image.reset(Bitmap::FromFile(file.c_str()));
                if(image && image->GetLastStatus()==Ok && image->GetWidth() && image->GetHeight()){
                    if(folder.filename()!=L"portraits")fromWiki.insert(id);
                    break;
                }
                image.reset();
            }
        }
        auto& image=custom.at(id);
        if(image){
            int w=int(image->GetWidth()),h=int(image->GetHeight()),d=std::max(w,h);
            w=size*w/d;h=size*h/d;
            auto state=g.Save();
            GraphicsPath circle;circle.AddEllipse(x,y,size,size);
            g.SetClip(&circle,CombineModeIntersect);
            g.DrawImage(image.get(),x+(size-w)/2,y+(size-h)/2,w,h);
            g.Restore(state);return true;
        }
        wanted.insert(id);
        pill(g,{x,y,size,size},0xff1b2531,0xff334155);
        auto label=catalogNumbers.contains(id)?catalogNumbers.at(id):std::wstring(L"?");
        int font=size>60?22:12;
        text(g,label,x+(size-int(label.size())*font*3/5)/2-2,y+(size-font)/2-3,size,font,soft,true);
        return false;
    }
    static void backdrop(Graphics& g,DWORD tint=0xff34557a){
        pill(g,{459,82,375,476},panelBlue,edgeBlue);
        LinearGradientBrush shade(Point(460,82),Point(831,205),Color(0xff20304b),Color(tint));
        GraphicsPath cap;
        cap.AddArc(460,83,16,16,180,90);cap.AddArc(817,83,16,16,270,90);
        cap.AddLine(833,91,833,209);cap.AddLine(833,209,460,209);cap.CloseFigure();
        g.FillPath(&shade,&cap);
        auto saved=g.Save();g.SetClip(Rect(460,83,373,126));
        Pen orbit{Color(0x22edce9a),1.f};
        g.DrawArc(&orbit,641,52,169,182,206.f,109.f);
        g.DrawArc(&orbit,604,34,204,242,195.f,85.f);
        spark(g,647,119,5,0xffd0b895);spark(g,806,173,5,0xffd0b895);
        spark(g,617,98,3,0xff9c97b8);spark(g,803,105,3,0xffaea7c4);g.Restore(saved);
    }
    void draw(Graphics& g,const Book& book,Species id,bool summary=true,const std::wstring& hoveredTrait={},bool hoveredSkill=false){
        traitHits.clear();
        skillHit={};skillHitName.clear();
        DWORD tint=0xff34557a;
        if(book.entries.contains(id)){
            const auto& family=book.entries.at(id).family;
            if(family=="nature" || family=="dragon")tint=0xff235c54;
            if(family=="beast")tint=0xff734359;
            if(family=="demon" || family=="undead" || family=="material")tint=0xff504478;
        }
        backdrop(g,tint);
        if(!book.entries.contains(id)){
            text(g,L"怪物资料",482,113,240,20,white,true);
            text(g,L"在图鉴中选择怪物查看能力与特性",482,157,272,14,soft);
            return;
        }
        auto& e=book.entries.at(id);
        Pen ring{Color(gold),1.5f};
        g.DrawEllipse(&ring,677,90,110,110);
        auto layer=g.Save();
        GraphicsPath mask;mask.AddEllipse(682,95,100,100);g.SetClip(&mask);
        bool specific=icon(g,id,682,95,100);
        g.Restore(layer);
        text(g,L"No. "+e.number,482,98,117,13,gold,true);
        auto label=book.name(id);
        text(g,label,480,120,195,label.size()>9?16:label.size()>7?19:23,white,true);
        text(g,wide(e.rank)+L" 级    /    "+Book::family(e.family)+(specific?L"":inFlight.contains(id)?L"   加载中":L"   暂无图"),482,160,196,13,soft);
        if(auto sit=innateSkill.find(id);sit!=innateSkill.end()){
            skillHit={478,182,194,22};
            skillHitName=sit->second;
            pill(g,skillHit,hoveredSkill?0xff28424d:0xbb162333,hoveredSkill?mint:0xff3e6b6b);
            spark(g,488,193,4,mint);
            text(g,L"固有技能",496,185,54,12,soft);
            text(g,sit->second,551,184,105,sit->second.size()>8?11:12,hoveredSkill?white:mint,true);
            text(g,L"›",656,181,14,16,mint,true);
        }
        if(!summary || !profiles.contains(id))return;
        auto& st=profiles.at(id);
        text(g,L"基础能力上限",481,267,175,15,white,true);
        text(g,L"以单项最高值为满格",670,269,153,12,soft);
        const wchar_t* labels[]={L"HP",L"MP",L"攻击",L"防御",L"速度",L"智慧"};
        for(int j=0;j<6;++j){
            int y=296+j*22;
            text(g,labels[j],483,y,50,13,soft,true);
            int length=211*st.cap[j]/std::max(1,maxCap[j]);
            rule(g,536,y+9,211,0xff444654);
            SolidBrush bg{Color(edgeBlue)};
            g.FillRectangle(&bg,536,y+8,211,5);
            LinearGradientBrush fill(Point(536,y),Point(747,y),Color(0xff499cdd),Color(0xffa1e1f3));
            g.FillRectangle(&fill,536,y+8,length,5);
            for(int n=1;n<5;++n){SolidBrush cut{Color(panelBlue)};g.FillRectangle(&cut,536+42*n,y+8,1,5);}
            text(g,std::to_wstring(st.cap[j]),765,y-1,60,14,white,true);
        }
        rule(g,482,437,328);
        for(int col=0;col<2;++col){
            int x=482+col*171;
            text(g,col?L"L 型追加":L"基础特性",x,448,144,13,col?gold:skyBlue,true);
            for(int i=0;i<3;++i){
                const auto& tr=st.traits[col*3+i];
                Box box{x-4,473+i*25,160,22};
                traitHits.push_back({box,tr});
                bool hot=!hoveredTrait.empty() && hoveredTrait==tr;
                if(hot)pill(g,box,0xff2b3d57,col?gold:skyBlue);
                text(g,L"Lv."+std::to_wstring(traitLevel[col*3+i]),x,477+i*25,40,12,col?gold:skyBlue);
                text(g,tr,x+42,475+i*25,116,14,hot?(col?gold:white):white,hot);
            }
        }
    }
    int stepAt(int x,int y)const{
        for(int i=0;i<int(stepHits.size());++i){
            const auto& b=stepHits[i];
            if(x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h)return i;
        }
        return -1;
    }
    Ability stepEffect(const TalentInfo& info,int index)const{
        const auto& name=info.steps[index].effect;
        if(auto it=abilities.find(name);it!=abilities.end())return it->second;
        // Attribute gains stack within this talent. Show the running total, not the final bonus.
        auto plus=name.find(L'+');
        if(plus!=std::wstring::npos){
            auto stat=name.substr(0,plus);
            int total=0;
            for(int i=0;i<=index;++i){
                const auto& s=info.steps[i].effect;
                if(s.starts_with(stat+L"+"))total+=_wtoi(s.c_str()+plus+1);
            }
            return {L"能力提升",L"自身",L"",L"学到这一步，"+stat+L"累计提高 "+std::to_wstring(total)+L" 点。",{}};
        }
        return {L"特技",L"",L"",L"暂未收录这项效果。",{}};
    }
    // Replace only the explanatory text below the table. Keep every cell and action accessible.
    bool drawStepTooltip(Graphics& g,const TalentInfo& info,Box box)const{
        if(hoverStep<0 || hoverStep>=int(info.steps.size()))return false;
        const auto& step=info.steps[hoverStep];
        auto effect=stepEffect(info,hoverStep);
        bool compact=box.h<100;
        pill(g,box,0xff101b2b,gold);
        spark(g,box.x+16,box.y+18,5,gold);
        text(g,step.effect,box.x+26,box.y+6,compact?136:220,compact?14:16,gold,true);
        if(!compact)text(g,std::to_wstring(step.sp)+L" SP",box.x+277,box.y+8,71,14,skyBlue,true);
        std::wstring meta=effect.kind;
        if(!effect.target.empty())meta+=L"  ·  "+effect.target;
        if(!effect.cost.empty())meta+=L"  ·  "+effect.cost;
        if(compact)text(g,meta,box.x+165,box.y+8,187,12,mint,true);
        else text(g,meta,box.x+14,box.y+32,322,13,mint,true);
        int bodyY=compact?31:54;
        Font font(L"Microsoft YaHei",compact?13.f:14.f,FontStyleRegular,UnitPixel);
        StringFormat fmt;
        SolidBrush ink{Color(white)};
        auto& desc=effect.description;
        auto split=desc.find(L'。');
        if(desc.size()>22 && split<21 && desc.size()-split>1 && desc.size()-split<=22)
            desc.insert(split+1,L"\n");
        g.DrawString(desc.c_str(),-1,&font,RectF(REAL(box.x+14),REAL(box.y+bodyY),REAL(box.w-28),REAL(box.h-bodyY)),&fmt,&ink);
        return true;
    }
    void drawSkillSteps(Graphics& g,const TalentInfo& info,int firstY,unsigned matches=0){
        constexpr int rowHeight=18;
        if(info.steps.empty()){
            Font font(L"Microsoft YaHei",13.f,FontStyleRegular,UnitPixel);
            SolidBrush ink{Color(white)};
            StringFormat fmt;fmt.SetTrimming(StringTrimmingEllipsisCharacter);
            g.DrawString(info.summary.c_str(),-1,&font,RectF(480.f,REAL(firstY),334.f,REAL(rowHeight*5)),&fmt,&ink);
            return;
        }
        text(g,L"悬停查看效果",729,firstY-23,96,12,soft);
        const int rows=(int(info.steps.size())+1)/2;
        for(int i=0;i<int(info.steps.size());++i){
            const auto& step=info.steps[i];
            int x=479+(i/rows)*172,y=firstY+(i%rows)*rowHeight;
            Box cell{x-3,y-1,166,rowHeight};
            stepHits.push_back(cell);
            bool hot=hoverStep==i,emphasize=hot || (matches & (1u<<i));
            if(hot)pill(g,cell,0xff3e352d,0xff957349);
            text(g,std::to_wstring(step.sp)+L" SP",x,y,50,12,emphasize?gold:skyBlue,true);
            text(g,step.effect,x+50,y-1,114,13,emphasize?gold:step.effect.find(L'+')!=std::wstring::npos?mint:white,emphasize);
        }
    }
    void drawMonsterSkills(Graphics& g,const Book& book,Species id){
        auto innate=innateSkill.find(id);
        if(innate==innateSkill.end()){
            text(g,L"未能读取这只怪物的技能资料",480,272,334,14,soft);
            return;
        }
        const auto& name=innate->second;
        auto it=talentInfo.find(name);
        const TalentInfo* info=it==talentInfo.end()?nullptr:&it->second;
        auto paragraph=[&](const std::wstring& line,int y,int height,DWORD ink){
            Font f(L"Microsoft YaHei",13.f,FontStyleRegular,UnitPixel);
            SolidBrush brush{Color(ink)};
            StringFormat fmt;fmt.SetTrimming(StringTrimmingEllipsisCharacter);
            g.DrawString(line.c_str(),-1,&f,RectF(480.f,REAL(y),334.f,REAL(height)),&fmt,&brush);
        };
        text(g,L"可习得的特技与效果",479,263,320,16,mint,true);
        if(info)drawSkillSteps(g,*info,291);
        else text(g,L"暂无技能详情",480,295,334,13,soft);
        if(info && drawStepTooltip(g,*info,{470,385,354,116}))return;
        rule(g,480,384,333);
        std::wstring heading,detail;
        if(info && !info->evo.empty()){
            heading=L"技能进化";
            detail=info->evo;
        }else if(info && info->owners.size()>1){
            heading=L"其他持有该技能的怪物";
            for(auto other:info->owners)if(other!=id)
                detail+=(detail.empty()?L"":L"、")+book.name(other);
        }else{
            heading=L"技能继承";
            detail=L"用"+book.name(id)+L"作亲代，配种时可让子代继承「"+name+L"」。";
        }
        text(g,heading,480,389,322,14,gold,true);
        paragraph(detail,410,40,white);
        if(auto r=randomSkills.find(id);r!=randomSkills.end()){
            rule(g,480,453,333);
            text(g,L"随机技能",480,462,85,13,skyBlue,true);
            std::wstring line;
            for(const auto& skill:r->second)line+=(line.empty()?L"":L" / ")+skill;
            text(g,line,558,462,258,r->second.size()>3?12:13,white,true);
            text(g,id==WildSkill::metalSlime?L"弱化在枯木，电击在树冰，休息在原木、大木和大树。":
                 L"同种怪物的随机技能也可能不同。",480,482,334,12,soft);
        }
    }
    void drawTraitTooltip(Graphics& g,const std::wstring& trait) const {
        if(trait.empty())return;
        auto it=traitDesc.find(trait);
        std::wstring desc=it!=traitDesc.end()?it->second:L"暂无详细说明。";
        Box b{472,344,348,118};
        pill(g,b,0xf6111927,gold);
        spark(g,b.x+16,b.y+18,5,gold);
        text(g,trait,b.x+27,b.y+9,b.w-40,14,gold,true);
        Font f(L"Microsoft YaHei",13.f,FontStyleRegular,UnitPixel);
        SolidBrush brush{Color(white)};
        StringFormat fmt;fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        g.DrawString(desc.c_str(),-1,&f,RectF(REAL(b.x+14),REAL(b.y+33),REAL(b.w-28),60.f),&fmt,&brush);
        text(g,L"点击特性反查拥有此特性的全部怪物",b.x+14,b.y+96,b.w-28,11,skyBlue);
    }
    void drawSkillTooltip(Graphics& g,const std::wstring& skill) const {
        if(skill.empty())return;
        auto it=talentInfo.find(skill);
        std::wstring sum=(it!=talentInfo.end() && !it->second.summary.empty())?it->second.summary:L"暂无招式说明。";
        std::wstring evo=(it!=talentInfo.end())?it->second.evo:L"";
        Box b{472,212,348,evo.empty()?108:136};
        pill(g,b,0xf6111927,mint);
        spark(g,b.x+16,b.y+18,5,mint);
        text(g,skill+L"  （固有技能）",b.x+27,b.y+9,b.w-40,14,mint,true);
        Font f(L"Microsoft YaHei",12.5f,FontStyleRegular,UnitPixel);
        SolidBrush brush{Color(white)};
        StringFormat fmt;fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        g.DrawString(sum.c_str(),-1,&f,RectF(REAL(b.x+14),REAL(b.y+33),REAL(b.w-28),50.f),&fmt,&brush);
        if(!evo.empty()){
            SolidBrush gb{Color(gold)};
            Font fb(L"Microsoft YaHei",12.f,FontStyleBold,UnitPixel);
            g.DrawString(evo.c_str(),-1,&fb,RectF(REAL(b.x+14),REAL(b.y+86),REAL(b.w-28),26.f),&fmt,&gb);
        }
        text(g,L"点击查看技能详情",b.x+14,b.y+b.h-21,b.w-28,11,skyBlue);
    }
};
}
