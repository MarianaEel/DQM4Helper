#include "../src/controls.hpp"
#include <cassert>
#include <iostream>
using namespace hud;
int main(){
    GdiplusStartupInput input;ULONG_PTR token{};
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
    {
        Controls c;
        auto root=std::filesystem::temp_directory_path()/(L"dqm4-controls-"+std::to_wstring(GetCurrentProcessId()));
        assert(std::filesystem::create_directory(root));
        c.directory=root;
        assert(c.book.load("data"));c.art.load("data");
        assert(c.art.banner);
        auto s=std::make_shared<Snapshot>();
        s->inventory={{1,{Record::recruited,2}},{2,{Record::unseen,0}},{3,{Record::seen,0}}};
        s->visible={{1,"史莱姆骑士",.3f,.5f},{2,"小恶魔",.5f,.5f},{2,"小恶魔",.6f,.5f},
                    {3,"龙",.75f,.4f},{4,"史莱姆",.25f,.5f}};
        c.frozen=s;c.populate();assert(c.ids.size()==4);
        const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        auto render=[&](const wchar_t* path){
            Bitmap image(Controls::width,Controls::height);
            { Graphics g(&image);c.paint(g); }
            assert(image.Save(path,&png)==Ok);
            for(auto hit:c.hits)assert(hit.rect.x+hit.rect.w<=Controls::width && hit.rect.y+hit.rect.h<=Controls::height);
        };
        {
            Bitmap view(620,188);
            {
                Graphics canvas(&view);configure(canvas);canvas.Clear(Color(0xff324558));
                Panel panel;panel.box={321,17,274,144};panel.total=2;
                panel.rows={{L"杀戮机器",L"0 / 1",false},{L"史莱姆",L"2 / 2",true}};
                paintPanel(canvas,panel);
                field::Card need{{10004,"多拉奇",.5f,.5f,12},true,1,1,0};
                need.rank="B";
                field::Card other{{10003,"史莱姆",.5f,.5f,7},false,0,0,3};
                other.rank="G";
                paintCards(canvas,{{need,{25,18,220,62},130,98},{other,{105,111,158,36},177,164}});
            }
            assert(view.Save(L"build/field-ui.png",&png)==Ok);
        }
        {
            using namespace treasure;
            Frame f{};f.count=5;
            f.items[0]={1,Kind::pot,Reward::medal,State::available,.22f,.42f,12};
            f.items[1]={2,Kind::chest,Reward::unknown,State::available,.76f,.42f};
            f.items[2]={3,Kind::crate,Reward::other,State::available,.65f,.7f};
            f.items[3]={4,Kind::root,Reward::unknown,State::available,.25f,.82f,24};
            f.items[4]={5,Kind::flower,Reward::unknown,State::available,.75f,.82f,16};
            std::vector<field::Card> rows;
            field::appendObjects(rows,f,0,false);assert(rows.empty());
            field::appendObjects(rows,f,1,false);assert(rows.size()==1 && rows[0].medal);
            rows.clear();field::appendObjects(rows,f,2,false);assert(rows.size()==2 && !rows[1].medal);
            rows.clear();field::appendObjects(rows,f,0,true);assert(rows.size()==2 && rows[0].plant==1 && rows[1].plant==2);
            rows.clear();field::appendObjects(rows,f,2,true);assert(rows.size()==4);
            Bitmap view(560,200);
            {Graphics g(&view);g.Clear(Color(0xff25344a));configure(g);
             text(g,L"原野探索标记预览   /   模拟数据",19,10,400,14,soft,true);
             paintCards(g,arrange(rows,560,200));}
            assert(view.Save(L"build/containers.png",&png)==Ok);
            f.items[0].state=State::collected;rows.clear();field::appendObjects(rows,f,1,false);assert(rows.empty());
        }
        c.act(Controls::inc,1); c.act(Controls::inc,2);
        assert(c.pins.counts.at(1)==3 && c.pins.counts.at(2)==1);
        render(L"build/nearby.png");
        c.act(Controls::goals);assert(c.ids.size()==2);
        render(L"build/goals.png");
        c.act(Controls::dec,1);c.act(Controls::remove,2);
        assert(c.pins.counts.at(1)==2 && !c.pins.counts.contains(2));
        c.act(Controls::settings);render(L"build/settings.png");
        c.navigate(VK_DOWN);
        c.navigate(VK_RIGHT);
        c.navigate(VK_RETURN);
        assert(c.opts.mode==1);
        c.navigate(VK_NEXT);assert(c.tab==Controls::nearby);
        c.navigate(VK_PRIOR);assert(c.tab==Controls::settings);
        c.act(Controls::display);
        c.act(Controls::mode+2);c.act(Controls::size+2);c.act(Controls::side);c.act(Controls::alpha);c.act(Controls::list);
        Options o;o.load(root/L"display.ini");
        assert(o.mode==2 && o.size==2 && o.side==0 && o.opacity==0 && !o.enabled && !o.list);
        c.act(Controls::reset);o.load(root/L"display.ini");
        assert(o.mode==0 && o.size==1 && o.side==1 && o.opacity==2 && o.list && o.enabled);
        std::ofstream(root/L"display.ini")<<"2 1 0 1 0";
        o.load(root/L"display.ini");assert(o.enabled && o.mode==2 && !o.list);
        assert(c.book.load("data"));assert(c.book.entries.size()==580);
        size_t total=0;for(auto& [id,e]:c.book.entries)total+=e.recipes.size();
        assert(total==850);
        c.pins={};c.book.dirty=true;
        c.act(Controls::dex);assert(c.ids.size()==580);
        assert(c.art.profiles.size()==580);
        assert(c.art.matches(10003,L"电击秘诀"));
        c.act(Controls::medals);assert(c.ids.size()==36);
        c.act(Controls::onlyPots);assert(c.ids.size()==9);
        c.act(Controls::setSpotSource+1);assert(c.ids.size()==2);
        c.act(Controls::setSpotSource+2);assert(c.ids.size()==7);
        render(L"build/pots.png");
        c.act(Controls::setSpotSource+0);c.act(Controls::onlyPots);assert(c.ids.size()==36);
        c.act(Controls::trackSpot,4);c.act(Controls::setSpotSource+1);assert(c.ids.size()==21);
        render(L"build/medals.png");
        {
            using namespace treasure;
            Frame f{};f.count=3;
            f.items[0]={1,Kind::pot,Reward::medal,State::available,.25f,.7f,12};
            f.items[1]={2,Kind::chest,Reward::unknown,State::available,.5f,.6f,21};
            f.items[2]={3,Kind::pot,Reward::medal,State::collected,.6f,.5f,3};
            assert(c.updateScan(true,f,{1,3,2,5,0,1}) && c.stars==1 && c.questions==1);
            assert(!c.updateScan(true,f,{1,3,2,5,0,1}));
            render(L"build/medals-live-demo.png");
            assert(c.updateScan(false,f,{}) && !c.stars && !c.questions);
        }
        c.act(Controls::setSpotSource+2);assert(c.ids.size()==15);
        c.tracked=0;c.readMedals();assert(c.tracked==4);
        c.spotQuery=L"沉船";c.populate();assert(c.ids.size()==8);
        c.act(Controls::setSpotSource+0);assert(c.ids.size()==10);
        c.act(Controls::mode+2);
        c.act(Controls::next);assert(c.page==1 && c.opts.mode==2);
        c.act(Controls::prev);assert(c.page==0 && c.opts.mode==2);
        o.load(root/L"display.ini");assert(o.mode==2);
        c.act(Controls::mode);assert(c.page==0);
        auto renderButtons=[&](){
            Bitmap buffer(Controls::width,Controls::height);Graphics canvas(&buffer);c.paint(canvas);
        };
        auto press=[&](int x,int y){
            renderButtons();
            for(auto h:c.hits){
                auto b=h.rect;
                if(x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h){c.act(h.action,h.id);return;}
            }
            assert(false);
        };
        press(740,510);assert(c.medalFocus && c.notifyMedals);
        press(740,510);assert(!c.medalFocus);
        press(571,405);assert(c.containerMode==2);
        c.containerMode=0;c.readMedals();assert(c.containerMode==2 && c.showPlants);
        press(730,405);assert(!c.showPlants);
        c.showPlants=true;c.readMedals();assert(!c.showPlants);
        press(730,405);assert(c.showPlants);
        press(390,200);assert(c.tracked==5);
        press(555,510);assert(!c.notifyMedals);
        press(390,200);assert(!c.tracked);
        c.readMedals();assert(!c.notifyMedals && !c.tracked);
        press(105,105);assert(c.tab==Controls::dex && c.ids.size()==580);
        press(160,105);assert(c.tab==Controls::skills && c.skillIds.size()==318);
        c.skillQuery=L"混沌术士";c.populate();assert(c.skillIds.size()>=1);
        assert(c.art.talentOrder.at(c.skillIds.front())==L"混沌术士");
        c.skillQuery.clear();c.populate();
        press(360,155);assert(c.filterOpen && c.skillFilter==0 && c.skillIds.size()==318);
        render(L"build/skill-filter.png");
        assert((c.sourceCounts==std::array<int,5>{318,232,25,54,7}));
        press(648,387);assert(c.filterOpen && c.skillIds.size()==7);
        press(744,520);assert(!c.filterOpen && c.skillIds.size()==7);
        render(L"build/skill-reward.png");
        c.act(Controls::next);assert(c.page==1);
        press(360,155);press(754,353);assert(c.skillIds.size()==25 && !c.page);
        press(360,155);render(L"build/skill-random.png");
        press(360,155);press(526,386);assert(c.skillIds.size()==54);
        press(648,353);assert(c.skillIds.size()==232);
        c.skillQuery=L"史莱姆源力";c.populate();
        assert(!c.skillIds.empty() && c.sourceCounts[1]==int(c.skillIds.size()));
        press(648,387);assert(c.skillIds.empty() && c.sourceCounts[1]>0);
        press(520,520);assert(c.filterOpen && !c.skillFilter && c.skillQuery==L"史莱姆源力" && !c.skillIds.empty());
        c.skillQuery.clear();c.populate();
        press(640,448);assert(c.skillState()==1 && c.skillIds.empty());
        press(745,448);assert(c.skillState()==2 && c.skillIds.size()==318);
        press(520,520);press(744,520);assert(!c.filterOpen && !c.skillState() && c.skillIds.size()==318);
        press(360,155);press(601,171);press(579,297);
        assert(c.skillEffect==1 && c.skillScope==1 && c.skillIds.size()==34);
        const auto heals=c.skillIds;
        assert(c.art.talentOrder.at(heals.front())==L"白龙王" && c.skillMatches[heals.front()].sp==20);
        assert(c.skillMatchLine(heals.front()).find(L"26 MP")!=std::wstring::npos);
        assert(c.skillMatchLine(heals.back()).find(L"下回合")!=std::wstring::npos);
        for(size_t i=0;i<c.art.talentOrder.size();++i){
            const auto& ti=c.art.talentInfo.at(c.art.talentOrder[i]);
            unsigned mask=0;
            for(size_t j=0;j<ti.steps.size();++j){
                const auto& name=ti.steps[j].effect;
                if(name==L"贝霍玛拉" || name==L"贝霍玛曾" || name==L"治愈之雨")mask|=1u<<j;
            }
            assert(c.skillMatches[i].mask==mask);
            assert((std::find(heals.begin(),heals.end(),int(i))!=heals.end())==(mask!=0));
        }
        render(L"build/skill-healing-filter.png");
        press(645,352);assert(c.skillIds.size()==size_t(c.sourceCounts[1]) && c.sourceCounts[0]==34);
        press(525,354);press(642,448);assert(c.skillIds.empty() && c.stateCounts[0]==34);
        press(526,448);press(744,520);assert(!c.filterOpen && c.skillIds==heals);
        render(L"build/skill-healing.png");
        c.act(Controls::clearFilter);assert(!c.skillEffect && !c.skillScope);
        for(auto q:{L"全体回血",L"群奶",L"全队加血",L"全体 治疗",L"群体恢复ＨＰ",L"群疗",L"给全队回血",L"全体回hp",L"全体回 HP",L"全体 HP 恢复"}){
            c.skillQuery=q;c.populate();assert(c.skillIds==heals);
        }
        c.skillQuery=L"全体恢复";c.populate();
        assert(c.art.talentOrder.at(c.skillIds.front())==L"全体恢复" && c.skillMatches[c.skillIds.front()].count==3);
        c.skillQuery=L"全体复活";c.populate();assert(!c.skillIds.empty());
        for(auto i:c.skillIds)assert(c.skillMatchLine(i).find(L"美加扎尔")!=std::wstring::npos);
        c.skillQuery=L"贝霍玛拉";c.populate();
        assert(!c.skillIds.empty() && c.skillIds.size()<heals.size());
        for(auto i:c.skillIds)assert(c.skillMatches[i].count==1 && c.skillMatchLine(i).find(L"贝霍玛拉")!=std::wstring::npos);
        c.skillQuery=L"霍伊米";c.act(Controls::setScope+1);assert(c.skillIds.empty());
        c.act(Controls::clearFilter);assert(!c.skillIds.empty());
        c.previewSkill=-1;c.skillQuery=L"超恢复sp";c.populate();
        assert(c.art.talentOrder.at(c.previewSkill)==L"超恢复ＳＰ");
        render(L"build/skills.png");
        c.skillQuery=L"娱乐家";c.populate();renderButtons();
        c.art.hoverStep=c.art.stepAt(739,242);
        assert(c.art.hoverStep==7 && c.art.talentOrder.at(c.previewSkill)==L"娱乐家");
        render(L"build/ability-long.png");
        c.act(Controls::filter);renderButtons();assert(c.art.stepHits.empty() && c.art.hoverStep==-1);
        c.act(Controls::filter);
        c.skillQuery.clear();c.populate();
        press(350,105);assert(c.tab==Controls::medals && c.ids.size()==10);
        press(360,155);press(746,263);assert(c.filterOpen && c.spotView==2 && c.ids.size()==8);
        render(L"build/medal-filter.png");
        press(572,355);assert(c.potsOnly);
        press(520,520);assert(c.spotView==0 && !c.potsOnly && c.spotQuery==L"沉船" && c.ids.size()==10);
        press(745,520);assert(!c.filterOpen);
        renderButtons();c.navigate(VK_DOWN);c.navigate(VK_DOWN);c.navigate(VK_RETURN);
        assert(c.tracked==5);
        assert(medalCandidate(10020) && medalCandidate(10292) && medalCandidate(10304) && medalCandidate(10370) && !medalCandidate(10282) && !medalCandidate(10097));
        for(auto& [key,entry]:c.book.entries){
            assert(c.art.profiles.contains(key));
            for(auto& trait:c.art.profiles.at(key).traits)assert(!trait.empty());
        }
        std::cout<<"Menu hit regions, paging, keyboard tracking, alerts and 580 profile IDs OK\n";
        std::filesystem::remove(root/L"medals.ini");
        c.act(Controls::dex);c.query=L"电击秘诀";c.populate();
        assert(std::find(c.ids.begin(),c.ids.end(),10003u)!=c.ids.end());
        c.query.clear();c.populate();
        c.act(Controls::filter);assert(c.filterOpen);
        c.act(Controls::setRank+8);assert(!c.ids.empty());
        c.act(Controls::setFamily+2);
        c.act(Controls::setSort+3);
        render(L"build/dex-filter.png");
        c.act(Controls::clearFilter);c.act(Controls::filter);assert(!c.filterOpen && c.ids.size()==580);
        c.previewId=10003;
        c.selectRow(2);assert(c.locked && c.previewId==10003);
        c.selectRow(2);assert(!c.locked);
        render(L"build/dex.png");
        assert(!c.art.traitDesc.empty() && c.art.innateSkill.size()==580 && !c.art.talentInfo.empty());
        c.hoverTrait=L"电击秘诀";render(L"build/trait-tip.png");c.hoverTrait.clear();
        c.hoverSkill=true;render(L"build/skill-tip.png");c.hoverSkill=false;
        press(569,228);
        assert(c.infoMode==Controls::monsterSkills && c.art.skillHitName==L"史莱姆源力");
        size_t milestoneCount=0;
        for(const auto& [name,info]:c.art.talentInfo){
            assert(!info.steps.empty() && info.steps.size()<=10);
            milestoneCount+=info.steps.size();
            for(int i=0;i<int(info.steps.size());++i){
                auto& key=info.steps[i].effect;
                auto effect=c.art.stepEffect(info,i);
                assert(!effect.description.empty() && !effect.target.empty());
                if(key.find(L'+')==std::wstring::npos)assert(c.art.abilities.contains(key));
                else assert(effect.kind==L"能力提升" && effect.cost.empty());
            }
        }
        assert(milestoneCount==2890 && c.art.abilities.size()==253);
        for(const auto& [name,a]:c.art.abilities){
            assert(std::any_of(std::begin(Controls::effects)+1,std::end(Controls::effects),[&](auto t){return a.tags.contains(t);}));
            assert(std::any_of(std::begin(Controls::scopes)+1,std::end(Controls::scopes),[&](auto t){return a.target.find(t)!=std::wstring::npos;}));
        }
        assert(c.art.abilities.at(L"霍伊米").cost==L"3 MP");
        assert(c.art.abilities.at(L"ＨＰ自动恢复").kind==L"被动特性");
        assert(c.art.abilities.at(L"混乱攻击").kind==L"打击");
        const auto& slime=c.art.talentInfo.at(L"史莱姆源力").steps;
        assert(slime.front().sp==3 && slime.front().effect==L"美拉");
        assert(slime.back().sp==100 && slime.back().effect==L"ＨＰ自动恢复");
        assert(c.art.talentInfo.at(L"暗之心").steps.at(3).effect==L"最大MP+4");
        assert(c.art.randomSkills.at(10003).size()==2);
        render(L"build/dex-skills.png");
        assert(c.art.stepHits.size()==8 && c.art.stepAt(645,299)==-1);
        c.art.hoverStep=c.art.stepAt(552,313);assert(c.art.hoverStep==1);
        render(L"build/ability-heal.png");
        c.art.hoverStep=c.art.stepAt(759,353);assert(c.art.hoverStep==7);
        render(L"build/ability-passive.png");
        press(720,525);assert(c.pins.hasSkill(L"史莱姆源力") && !c.saveError);
        press(720,525);assert(!c.pins.hasSkill(L"史莱姆源力"));
        std::filesystem::remove(root/L"skills.txt");
        press(560,525);assert(c.tab==Controls::dex && c.query==L"史莱姆源力" && c.ids.size()==2);
        c.query.clear();c.populate();c.previewId=10004;
        render(L"build/dex-evolution.png");
        c.art.hoverStep=c.art.stepAt(753,333);assert(c.art.hoverStep==6);
        assert(c.art.stepEffect(c.art.talentInfo.at(L"暗之心"),6).description.find(L"12")!=std::wstring::npos);
        render(L"build/ability-bonus.png");
        assert(c.art.skillHitName==L"暗之心" && c.infoMode==Controls::monsterSkills);
        c.act(Controls::filter);renderButtons();assert(c.art.skillHitName.empty());
        c.act(Controls::filter);c.previewId=10003;
        press(494,228);assert(c.infoMode==Controls::attributes);
        std::cout<<"Dex skill tab, random skills, owner lookup and wishlist OK\n";
        for(Species id=10001;id<=10005;++id){
            if(std::filesystem::exists(std::filesystem::path("build/wiki-icons")/(std::to_string(id-10000)+".png")))
                assert(c.art.custom.at(id));
            else assert(c.art.wanted.contains(id) || c.art.custom.at(id));
        }
        size_t places=0,monsters=0,conditions=0;
        std::set<std::wstring> nums;
        for(auto& [id,e]:c.book.entries){
            places+=e.locations.size();monsters+=!e.locations.empty();nums.insert(e.number);
            for(auto& recipe:e.recipes)conditions+=recipe.condition.starts_with(L"配种后");
        }
        assert(places==348 && monsters==205 && nums.size()==580 && conditions==5);
        c.query=L"干巴荒野 夜晚 多拉奇";c.populate();assert(c.ids==std::vector<Species>{10004});
        c.query=L"干巴荒野 白天 多拉奇";c.populate();assert(c.ids.empty());
        c.query=L"No.001";c.populate();assert(c.ids==std::vector<Species>{10003});
        c.query=L"#29";c.populate();assert(c.ids==std::vector<Species>{10029});
        c.query=L"枯木地区 夜晚";c.populate();
        assert(std::find(c.ids.begin(),c.ids.end(),10003u)!=c.ids.end());
        c.previewId=10003;press(669,228);assert(c.infoMode==Controls::habitats);
        render(L"build/habitats.png");
        press(755,229);assert(c.infoMode==Controls::uses);
        render(L"build/uses.png");
        auto child=c.book.entries.at(10003).children.front();
        press(751,318);assert(c.selected==child && c.pins.counts.empty());
        c.act(Controls::detail);assert(!c.selected && c.tab==Controls::dex);
        c.query.clear();c.act(Controls::dex);
        c.act(Controls::detail,10317);
        assert(c.book.entries.at(10317).recipes[1].condition.find(L"+20")!=std::wstring::npos);
        assert(c.book.entries.at(10317).recipes[0].condition.empty());
        c.act(Controls::detail);
        c.act(Controls::settings);
        std::cout<<"348 locations, 580 encyclopedia numbers, 5 plus gates, combined search and child navigation OK\n";
#ifdef DQM4_PUBLIC_BUILD
        assert(!c.art.canFetch && !c.art.online);
        c.act(Controls::wikiToggle);
        assert(!c.art.online && !std::filesystem::exists(root/L"wiki.ini"));
#else
        bool initial=c.art.online;
        press(725,590);assert(c.art.online!=initial);
        press(725,590);assert(c.art.online==initial);
        std::filesystem::remove(root/L"wiki.ini");
#endif
        std::cout<<"Portrait rendering, fallback and network switch OK\n";
        std::cout<<"580 profiles, trait search, medal filters and tracking OK\n";
        c.act(Controls::dex);c.query=L"杀戮机器";c.populate();assert(std::find(c.ids.begin(),c.ids.end(),10029u)!=c.ids.end());
        c.act(Controls::detail,10029);assert(c.ids.size()==2);
        s->inventory[10271]={Record::recruited,2};
        s->inventory[10029]={Record::seen,0};
        c.act(Controls::inc,10029);
        c.act(Controls::startBindSkill,10029);assert(c.tab==Controls::skills && c.bindMonster==10029);
        c.previewTalent(0,true);c.previewTalent(1,false);assert(c.previewSkill==0 && c.skillLocked);
        renderButtons();c.art.hoverStep=c.art.stepAt(538,240);assert(c.art.hoverStep==0);
        render(L"build/ability-loadout.png");
        c.skillQuery=L"娱乐家";c.populate();renderButtons();c.art.hoverStep=c.art.stepAt(741,294);
        assert(c.art.hoverStep==7);render(L"build/ability-loadout-long.png");
        c.skillQuery.clear();c.populate();
        c.act(Controls::filter);c.act(Controls::setSkillState+1);
        assert(c.filterOpen && c.skillIds.empty() && c.loadoutFilter==1 && c.wishlistFilter==0);
        c.act(Controls::filter);
        render(L"build/skill-bind-empty.png");
        c.act(Controls::finishBindSkill);assert(c.tab==Controls::dex && c.selected==10029 && !c.bindMonster);
        c.act(Controls::goals);render(L"build/goals.png");
        assert(c.art.custom.contains(10029));
        c.act(Controls::routes);
        assert(c.book.plan.steps.size()==1 && c.book.plan.used[10271]==2 && c.book.plan.missing.empty());
        render(L"build/routes.png");
        assert(c.book.nextAction.starts_with(L"亲代已齐"));
        c.act(Controls::inspectRecipe,10029);c.act(Controls::chooseRecipe,0);
        assert(c.book.chosen.at(10029)==0 && !c.book.plan.missing.empty());
        assert(c.book.availability(c.book.entries.at(10029).recipes[1],s.get()).starts_with(L"亲代已齐"));
        render(L"build/recipes.png");
        c.act(Controls::chooseRecipe,0);c.act(Controls::detail);
        assert(c.tab==Controls::routes && c.book.chosen.empty());
        s->inventory[10271].owned=1;c.populate();assert(!c.book.plan.missing.empty());
        assert(c.book.availability(c.book.entries.at(10029).recipes[1],s.get())==L"还缺 1 只");
        assert(!c.book.nextAction.starts_with(L"亲代已齐"));
        s->inventory[10029]={Record::recruited,1};c.populate();assert(c.book.plan.steps.empty());
        c.act(Controls::remove,10029);
        for(Species id:{10053u,10088u,10333u,10331u})s->inventory[id]={Record::recruited,1};
        c.act(Controls::inc,10035);assert(c.book.plan.steps.size()==1 && c.book.plan.steps[0].starts_with(L"四祖"));
        c.act(Controls::remove,10035);
        for(Species id:{10004u,10005u,10116u})s->inventory[id]={Record::recruited,1};
        c.act(Controls::inc,10008);c.act(Controls::inc,10294);
        assert(c.book.plan.used[10004]==1 && c.book.plan.missing[10004]==1);
        c.act(Controls::prioritize,10294);
        assert(c.book.lines.front().starts_with(L"优先") && c.book.plan.used[10004]==1);
        c.act(Controls::prefer);assert(c.book.preference==1);
        Snapshot sample{};
        for(auto& [id,e]:c.book.entries)sample.inventory[id]={Record::unseen,0};
        field::Pins familyGoal;familyGoal.counts[10004]=1;
        c.book.dirty=true;c.book.refresh(sample,familyGoal);
        assert(c.book.plan.families.at("demon")==1 && c.book.plan.families.at("dragon")==1);
        assert(!c.book.plan.actions.at(0).stocked);
        std::cout<<"Recipe selection, repeated-parent counts and family needs OK\n";
        field::Pins hunt;hunt.counts[10004]=1;
        c.book.preference=3;c.book.dirty=true;c.book.refresh(sample,hunt);
        assert(c.book.plan.steps.empty() && c.book.plan.missing.at(10004)==1);
        assert(c.book.fieldHint.find(L"夜晚")!=std::wstring::npos);
        assert(c.book.partner(10271,10029)==L"＋ 原型杀戮者");
        c.book.chosen[10004]=0;c.book.dirty=true;c.book.refresh(sample,hunt);
        assert(!c.book.plan.steps.empty());
        c.book.chosen.clear();
        c.frozen=std::make_shared<Snapshot>(sample);c.pins=hunt;c.book.dirty=true;c.act(Controls::routes);
        render(L"build/hunt.png");
        press(390,279);assert(c.selected==10004 && c.infoMode==Controls::habitats);
        c.act(Controls::detail);assert(c.tab==Controls::routes);
        std::cout<<"Hunt preference, hunt hints and manual recipe precedence OK\n";
        auto begin=Clock::now();
        for(int pref=0;pref<4;++pref)for(auto& [id,e]:c.book.entries){
            field::Pins goal;goal.counts[id]=1;
            c.book.preference=pref;c.book.dirty=true;
            c.book.refresh(sample,goal);
            assert(!c.book.lines.empty());
            assert(!c.book.plan.steps.empty() || c.book.plan.missing.contains(id));
            for(auto [x,n]:c.book.plan.used)assert(n==0);
        }
        std::cout<<"2320 full-catalog route cases OK in "<<std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-begin).count()<<" ms\n";
        auto snapshot=std::make_shared<Snapshot>(sample);
        snapshot->inField=true;snapshot->inventory.clear();
        Species raw=1;
        for(auto& [id,e]:c.book.entries){
            c.book.bind(raw,e.label);
            snapshot->inventory[raw++]={Record::recruited,int(id%4)};
        }
        Reading data{dqm4::v1::Status::ready,snapshot};
        c.book.checkAt=GetTickCount64()+10000;c.book.update(data);
        for(auto& [id,e]:c.book.entries)assert(data.data->lookup(id).owned==int(id%4));
        std::cout<<"580 simulated inventory translations OK\n";
        {
            assert(c.art.skillCtx.talents.contains(L"觉醒术士") && c.art.skillCtx.talents.at(L"觉醒术士").inputs.size()==2);
            const auto& ctx=c.art.skillCtx;
            const auto& talents=ctx.talents;
            assert(talents.at(L"攻击力提升４").kind==SkillNode::evolve);
            assert(c.art.innateSkill.at(10002)==L"和心");
            size_t random=0,rewards=0,pairs=0,recipes=0;
            for(const auto& [key,node]:talents){
                assert(!node.owners.empty() || !node.inputs.empty() || node.kind==SkillNode::reward);
                for(auto oid:node.owners)assert(c.book.entries.contains(oid));
                for(const auto& sub:node.inputs)assert(talents.contains(sub));
                if(node.kind==SkillNode::reward){++rewards;assert(!node.requirement.empty());}
                if(node.kind==SkillNode::random)random+=node.owners.size();
                if(!node.inputs.empty())++recipes;
                if(node.optionalPair())++pairs;
            }
            assert(random==417 && rewards==7 && pairs==5 && recipes==54);
            Snapshot stock{};
            field::Pins goals;goals.toggleSkill(L"伟大咒文ＳＰ");
            auto own=[&](const wchar_t* key){
                stock.inventory[talents.at(key).owners.front()]={Record::recruited,1};
            };
            own(L"光之心");own(L"冰结之心");own(L"异常解除");own(L"ＨＰ恢复");
            c.book.refresh(stock,goals,&ctx);
            auto picks=[&](const wchar_t* key){return c.book.skillChoices.at(key);};
            using Names=std::vector<std::wstring>;
            assert(picks(L"神圣暴雪ＳＰ")==Names({L"冰结之精髓",L"光之精髓"}));
            assert(picks(L"超恢复ＳＰ").front()==L"全体恢复");
            for(auto oid:talents.at(L"水之心").owners)assert(!c.book.skillSources.contains(oid));
            stock.inventory.clear();own(L"水之心");own(L"风之心");own(L"异常解除");
            c.book.refresh(stock,goals,&ctx);
            assert(picks(L"神圣暴雪ＳＰ")==Names({L"水之精髓",L"风之精髓"}));
            assert(picks(L"超恢复ＳＰ")==Names({L"全体恢复",L"异常解除"}));
            stock.inventory.clear();own(L"黄剑");own(L"蓝剑");own(L"绿剑");
            stock.inventory[talents.at(L"黄剑").owners.front()]={Record::recruited,2};
            own(L"暗之心");own(L"爆炸之心");own(L"气息");own(L"暴雪");
            goals={};goals.toggleSkill(L"剑豪ＳＰ");c.book.refresh(stock,goals,&ctx);
            assert(picks(L"剑豪ＳＰ")==Names({L"爆冰剑技",L"风雷剑技"}));
            assert(picks(L"黑暗爆炎ＳＰ")==Names({L"暗之精髓",L"爆炸之精髓"}));
            assert(picks(L"大吐息ＳＰ")==Names({L"冰狱",L"吐息至尊"}));
            assert(std::any_of(c.book.tips.begin(),c.book.tips.end(),[](const auto& t){return t.second.find(L"黄剑 ×2")!=std::wstring::npos;}));
            goals={};goals.toggleSkill(L"水之防护");goals.toggleSkill(L"奇迹防护ＳＰ");
            own(L"水之防护");c.book.refresh(stock,goals,&ctx);
            assert(c.book.skillSources.at(10003).find(L"随机")!=std::wstring::npos);
            assert(!c.book.synergyNotes.contains(10003));
            assert(std::any_of(c.book.lines.begin(),c.book.lines.end(),[](const auto& l){return l.find(L"奇迹防护ＳＰ")!=std::wstring::npos;}));
            assert(std::any_of(c.book.tips.begin(),c.book.tips.end(),[](const auto& t){return t.second.find(L"100 枚小徽章")!=std::wstring::npos;}));
            std::cout<<"318 skill sources, random/reward labels, constrained pairs and inventory replanning OK\n";
            c.pins={};c.pins.counts[10004]=1;c.pins.labels[10004]=c.book.entries.at(10004).label;
            assert(c.pins.toggleMonsterSkill(10004,L"攻击力提升４"));
            assert(c.pins.toggleMonsterSkill(10004,L"觉醒术士"));
            c.pins.toggleSkill(L"伟大咒文ＳＰ");
            assert(c.pins.saveSkills(root/L"skills.txt"));
            field::Pins reloaded;reloaded.counts[10004]=1;reloaded.loadSkills(root/L"skills.txt");
            assert(reloaded.hasSkill(L"伟大咒文ＳＰ") && reloaded.hasMonsterSkill(10004,L"攻击力提升４") && reloaded.hasMonsterSkill(10004,L"觉醒术士"));
            c.book.preference=0;c.book.dirty=true;c.book.refresh(sample,c.pins,&c.art.skillCtx);
            assert(!c.book.skillSources.empty());
            bool foundSkillLine=false;
            for(auto& l:c.book.lines)if(l.find(L"技能目标")!=std::wstring::npos){foundSkillLine=true;break;}
            assert(foundSkillLine);
            c.goalsMode=0;c.act(Controls::goals);render(L"build/goals_build.png");
            c.act(Controls::startBindSkill,10004);c.act(Controls::finishBindSkill);
            assert(c.tab==Controls::goals && !c.selected && c.previewId==10004);
            c.act(Controls::routes);c.treeView=false;c.act(Controls::selectRouteSkill,0);
            assert(c.treeView && c.routeSkillIdx==0);render(L"build/skill_tree.png");
            size_t allRows=c.routeRowMap.size();
            c.act(Controls::toggleRouteFocus);assert(c.routeFocusOnly && c.routeRowMap.size()<allRows && !c.routeRowMap.empty());
            c.act(Controls::toggleRouteFocus);assert(!c.routeFocusOnly && c.routeRowMap.size()==allRows);
            auto darkIdx=std::find(c.art.talentOrder.begin(),c.art.talentOrder.end(),L"黑暗爆炎ＳＰ");
            assert(darkIdx!=c.art.talentOrder.end());
            c.act(Controls::drillSkill,Species(darkIdx-c.art.talentOrder.begin()));
            assert(c.skillDrillStack.size()==1 && c.skillDrillStack.back()==L"黑暗爆炎ＳＰ");
            render(L"build/skill_tree_drill.png");
            c.act(Controls::drillSkillBack);assert(c.skillDrillStack.empty());
            std::filesystem::remove(root/L"skills.txt");
            std::cout<<"Skill wishlist, monster builds, skill routes, focus filter and drill-down OK\n";
        }
        std::filesystem::remove(root/L"route.ini");
        std::cout<<"Chinese catalog, recipes, four ancestors, duplicate parents, allocation and replan OK\n";
        std::filesystem::remove(root/L"display.ini");std::filesystem::remove(root/L"targets.txt");std::filesystem::remove(root);
    }
    GdiplusShutdown(token);std::cout<<"Controls, persistence, reset and rendering OK\n";
}
