#pragma once
#include "routes.hpp"
#include <array>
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
    struct Stats {int cap[6]{};std::wstring traits[6];};
    struct TalentInfo { std::wstring name, summary, evo; std::vector<Species> owners; };
    std::map<Species,Stats> profiles;
    std::map<Species,std::wstring> innateSkill;
    std::map<std::wstring,TalentInfo> talentInfo;
    std::vector<std::wstring> talentOrder;
    SkillContext skillCtx;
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
            talentInfo[name]={name,std::move(sum),std::move(evo),{}};
        }
        for(auto& [sid,sname]:innateSkill){
            if(auto it=talentInfo.find(sname);it!=talentInfo.end())it->second.owners.push_back(sid);
        }
        skillCtx={};
        skillCtx.innate=innateSkill;
        auto trim=[](std::wstring s){
            while(!s.empty() && (s.front()==L' ' || s.front()==L'\t' || s.front()==L'\r'))s.erase(s.begin());
            while(!s.empty() && (s.back()==L' ' || s.back()==L'\t' || s.back()==L'\r'))s.pop_back();
            return s;
        };
        for(auto& [name,ti]:talentInfo){
            SkillNode node;
            node.name=name;
            node.owners=ti.owners;
            if(!ti.evo.empty()){
                auto sep=ti.evo.find(L'|');
                std::wstring part=trim(sep==std::wstring::npos?ti.evo:ti.evo.substr(0,sep));
                if(part.starts_with(L"合成：")){
                    std::wstring body=trim(part.substr(3));
                    auto lp=body.find(L'（');
                    if(lp!=std::wstring::npos){
                        auto rp=body.find(L'）',lp+1);
                        node.requirement=rp!=std::wstring::npos?body.substr(lp+1,rp-lp-1):body.substr(lp+1);
                        body=trim(body.substr(0,lp));
                    }
                    node.kind=2;
                    size_t pos=0;
                    while(pos<body.size()){
                        auto x=body.find(L" × ",pos);
                        std::wstring item=trim(x==std::wstring::npos?body.substr(pos):body.substr(pos,x-pos));
                        if(!item.empty())node.inputs.push_back(item);
                        if(x==std::wstring::npos)break;
                        pos=x+3;
                    }
                }else if(part.starts_with(L"来源：")){
                    std::wstring body=trim(part.substr(3));
                    if(body.find(L" / ")!=std::wstring::npos){
                        node.kind=3;
                        node.requirement=L"任选满SP";
                        size_t pos=0;
                        while(pos<body.size()){
                            auto sl=body.find(L" / ",pos);
                            std::wstring item=trim(sl==std::wstring::npos?body.substr(pos):body.substr(pos,sl-pos));
                            if(!item.empty())node.inputs.push_back(item);
                            if(sl==std::wstring::npos)break;
                            pos=sl+3;
                        }
                    }else{
                        node.kind=1;
                        auto sp=body.find(L' ');
                        if(sp!=std::wstring::npos){
                            node.inputs.push_back(trim(body.substr(0,sp)));
                            node.requirement=trim(body.substr(sp+1));
                        }else if(!body.empty()){
                            node.inputs.push_back(body);
                        }
                    }
                }
            }
            skillCtx.talents[name]=std::move(node);
        }
        refreshCacheCount();
    }
    bool matches(Species id,const std::wstring& q)const{
        if(profiles.contains(id)){
            for(auto& t:profiles.at(id).traits)if(t.find(q)!=std::wstring::npos)return true;
        }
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
        auto label=std::to_wstring(id-Book::offset);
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
            text(g,L"技能 · "+sit->second,497,185,172,12,hoveredSkill?white:mint,true);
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
                spark(g,x+6,484+i*25,4,col?gold:skyBlue);
                text(g,tr,x+16,475+i*25,142,14,hot?(col?gold:white):white,hot);
            }
        }
    }
    void drawTraitTooltip(Graphics& g,const std::wstring& trait) const {
        if(trait.empty())return;
        auto it=traitDesc.find(trait);
        std::wstring desc=it!=traitDesc.end()?it->second:L"暂无详细说明。";
        Box b{472,366,348,96};
        pill(g,b,0xf6111927,gold);
        spark(g,b.x+16,b.y+18,5,gold);
        text(g,trait,b.x+27,b.y+9,b.w-40,14,gold,true);
        Font f(L"Microsoft YaHei",13.f,FontStyleRegular,UnitPixel);
        SolidBrush brush{Color(white)};
        StringFormat fmt;fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        g.DrawString(desc.c_str(),-1,&f,RectF(REAL(b.x+14),REAL(b.y+33),REAL(b.w-28),38.f),&fmt,&brush);
        text(g,L"点击特性反查拥有此特性的全部怪物",b.x+14,b.y+74,b.w-28,11,skyBlue);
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
        text(g,L"点击技能反查自带此技能的全部怪物",b.x+14,b.y+b.h-21,b.w-28,11,skyBlue);
    }
};
}
