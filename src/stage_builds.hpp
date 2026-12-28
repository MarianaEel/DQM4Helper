#pragma once
#include "hunting.hpp"
#include "bestiary.hpp"
#include "advisor.hpp"
#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <vector>

namespace hud {

// One monster slot across 4 progression stages (S1 -> S2 -> S3 -> S4)
// plus its 3-skill asset blueprint (core / stat boost / utility).
struct SlotChain {
    const wchar_t* roleLabel = L"";
    int roleKind = 0; // 0=治疗, 1=群攻, 2=物攻/单攻, 3=辅助/抓怪
    bool largeCore = false;
    std::array<Species, 4> chainRaw{}; // species.tsv IDs for S1..S4 (without Book::offset)
    std::array<const wchar_t*, 4> coreSkill{};
    std::array<const wchar_t*, 4> statSkill{};
    std::array<const wchar_t*, 4> utilSkill{};

    Species speciesAt(int stage) const {
        return chainRaw[std::clamp(stage, 0, 3)] + Book::offset;
    }
    std::array<const wchar_t*, 3> skillsAt(int stage) const {
        int s = std::clamp(stage, 0, 3);
        return {coreSkill[s], statSkill[s], utilSkill[s]};
    }
};

struct Archetype {
    const wchar_t* shortName = L"";
    const wchar_t* title = L"";
    const wchar_t* tag = L"";
    const wchar_t* summary = L"";
    std::array<const wchar_t*, 4> stageFocus{}; // Explicit "凹什么技能" per stage
    std::array<SlotChain, 4> slots{};
};

struct SkillAssetStatus {
    std::wstring targetName;
    const wchar_t* slotKind = L""; // 核心 / 属性凹点 / 续航辅助
    int state = 0; // 0=待获取, 1=有前置待刷SP, 2=可立即进化, 3=已掌握
    uint32_t carrierUid = 0;
    Species carrierSpecies = 0;
    std::wstring precursorTree;
    std::wstring evolveStep;
    int currentSp = 0;
    int requiredSp = 0;
    int missingSp = 0;
    std::wstring summary;
};

struct SlotEvaluation {
    int slotIdx = 0;
    Species target = 0;
    const wchar_t* roleLabel = L"";
    bool largeCore = false;
    int state = 0; // 0=待补齐, 1=暂代过渡, 2=已就位(含上位演进)
    uint32_t unitUid = 0;
    Species unitSpecies = 0;
    int unitLevel = 0;
    bool usingStandIn = false;
    std::wstring statusText;
    std::wstring acquireHint;
    std::wstring chainText;
    std::array<SkillAssetStatus, 3> skills{};
};

struct BlueprintAction {
    enum Kind { kindGuard = 0, kindTrainSp = 1, kindWishSlot = 2, kindCarry = 3 };
    int kind = kindGuard;
    bool done = false;
    std::wstring title;
    std::wstring detail;
    std::wstring ctaLabel;
    // Payload for one-click action execution
    uint32_t trainUid = 0;
    std::wstring trainSkill;
    int trainTargetSp = 0;
    Species wishSpecies = 0;
    std::vector<std::wstring> wishSkills;
};

struct BlueprintEvaluation {
    int archetypeIdx = 0;
    int stageIdx = 0;
    int readySlots = 0;
    int standInSlots = 0;
    int readySkills = 0;
    int totalSkills = 0;
    int doneActions = 0;
    bool backupSafe = true;
    std::wstring safetyWarning;
    std::array<SlotEvaluation, 4> slots{};
    std::vector<BlueprintAction> actions;
};

struct MetalCarryRec {
    Species species = 0;
    int score = 0;
    int speedCap = 0;
    bool owned = false;
    bool wildNow = false;
    uint32_t ownedUid = 0;
    std::wstring rank;
    std::wstring traitsSummary;
    std::wstring acquireNote;
    std::array<std::wstring, 2> recSkills;
};

struct StageGuide {
    static constexpr const wchar_t* stageShort[] = {
        L"S1 刚配种", L"S2 中盘", L"S3 后期", L"S4 终盘"
    };
    static constexpr const wchar_t* stageNames[] = {
        L"S1 刚解锁配种（枯木 / 原木）",
        L"S2 中盘成型（树冰 / 大树）",
        L"S3 后期成型（大木 / 魔界前）",
        L"S4 终盘毕业（魔界 / 首领）"
    };

    static int detectStage(const Exploration& exp) {
        const auto& zones = exp.manual ? exp.open : exp.guesses;
        int best = 0;
        for (const auto& z : zones) {
            if (z.starts_with(L"魔界")) return 3;
            if (z.starts_with(L"大木地区")) best = std::max(best, 2);
            else if (z.starts_with(L"树冰地区") || z.starts_with(L"大树地区")) best = std::max(best, 1);
        }
        return best;
    }

    static const std::vector<Archetype>& archetypes() {
        static const std::vector<Archetype> list = {
            {
                L"主线演进", L"均衡主线演进", L"S×4 · 稳推推荐",
                L"双输出 + 稳定治疗 + 自由位；前期怪直接作为中后期高阶怪的跳板，技能一路继承。",
                {
                    L"S1 先点核心技（剑术/火之心/暗之心/全体恢复），属性只凹 提升２",
                    L"S2 重点凹 攻击力提升３ + 智力提升３，攒 金属猎人×2 为杀戮机器铺路",
                    L"S3 升级 杀戮机器×2 + 贝霍玛史莱姆，继续把属性提升往 ３→４ 进化",
                    L"S4 成型 杀戮机器2 + 圣鸟艾鲁罗，重点凹 提升４ + 杀戮魔神 / 超恢复ＳＰ"
                },
                {{
                    {L"物理核心", 2, false,
                        {6, 132, 29, 317},
                        {L"大力士", L"剑术", L"剑术", L"杀戮魔神"},
                        {L"攻击力提升２", L"攻击力提升３", L"攻击力提升３", L"攻击力提升４"},
                        {L"ＨＰ提升２", L"ＨＰ提升２", L"ＨＰ提升３", L"ＨＰ提升４"}},
                    {L"群攻清场", 1, false,
                        {263, 296, 460, 412},
                        {L"火之精髓", L"爆炸之精髓", L"爆炸之精髓", L"黑暗爆炎ＳＰ"},
                        {L"智力提升２", L"智力提升３", L"智力提升３", L"智力提升４"},
                        {L"ＭＰ提升２", L"ＭＰ提升２", L"ＭＰ提升３", L"ＭＰ提升４"}},
                    {L"主力治疗", 0, false,
                        {12, 73, 151, 574},
                        {L"全体恢复", L"全体恢复", L"全体恢复", L"超恢复ＳＰ"},
                        {L"智力提升２", L"智力提升３", L"智力提升３", L"智力提升４"},
                        {L"ＭＰ提升２", L"神圣", L"ＭＰ提升３", L"ＭＰ提升４"}},
                    {L"副攻/功能", 2, false,
                        {4, 132, 29, 326},
                        {L"暗之精髓", L"剑术", L"杀戮魔神", L"杀戮魔神"},
                        {L"智力提升２", L"攻击力提升３", L"攻击力提升３", L"攻击力提升４"},
                        {L"强化者", L"强化者", L"强化者", L"支援者"}}
                }}
            },
            {
                L"法系清场", L"双核法系清场流", L"S×4 · 推图最快",
                L"双元素秘诀/破防群法一轮清场，配合双恢复秘诀续航，推图和迷宫效率拉满。",
                {
                    L"S1 优先把 火之心/暗之心 点满 100 SP 进化精髓，属性先凹 智力提升２",
                    L"S2 全队统一凹 智力提升３ + 爆炸/冰结之精髓 + 全体恢复",
                    L"S3 进化 大恶魔 / 赛尔盖纳斯 + 贝霍玛史莱姆，准备合成双属性 ＳＰ",
                    L"S4 成型 贝利亚 + 赛尔盖纳斯 + 圣鸟艾鲁罗，凹 智力提升４ + 双ＳＰ"
                },
                {{
                    {L"主法核", 1, false,
                        {4, 149, 460, 412},
                        {L"暗之精髓", L"爆炸之精髓", L"爆炸之精髓", L"黑暗爆炎ＳＰ"},
                        {L"智力提升２", L"智力提升３", L"智力提升３", L"智力提升４"},
                        {L"ＭＰ提升２", L"ＭＰ提升２", L"ＭＰ提升３", L"ＭＰ提升４"}},
                    {L"副法核", 1, false,
                        {263, 207, 334, 334},
                        {L"火之精髓", L"冰结之精髓", L"冰结之精髓", L"神圣暴雪ＳＰ"},
                        {L"智力提升２", L"智力提升３", L"智力提升３", L"智力提升４"},
                        {L"ＭＰ提升２", L"ＭＰ提升２", L"ＭＰ提升３", L"ＭＰ提升４"}},
                    {L"主力治疗", 0, false,
                        {12, 129, 151, 574},
                        {L"全体恢复", L"全体恢复", L"全体恢复", L"超恢复ＳＰ"},
                        {L"智力提升２", L"智力提升３", L"智力提升３", L"智力提升４"},
                        {L"ＭＰ提升２", L"ＭＰ提升２", L"ＭＰ提升３", L"ＭＰ提升４"}},
                    {L"副奶/补盲", 0, false,
                        {251, 73, 86, 331},
                        {L"水之精髓", L"全体恢复", L"全体恢复", L"超恢复ＳＰ"},
                        {L"智力提升２", L"智力提升３", L"智力提升３", L"智力提升４"},
                        {L"敏捷提升２", L"支援者", L"支援者", L"支援者"}}
                }}
            },
            {
                L"L核集中", L"L体型核心集中流", L"L+S+S · 资源集中",
                L"把最核心的技能资产集中在 1 只 L 体型核心上（稳定多动+破防），搭配 2 只 S 辅助。",
                {
                    L"S1 重点培养 L 微笑蜥蜴（火之精髓），双 S 补物理与治疗",
                    L"S2 L 核心转 暴风雪/高阶破防手，集中凹 攻击力提升３ / 智力提升３",
                    L"S3 L 核心转 杀戮机器，配 战斧龙 + 贝霍玛史莱姆，爆发与续航兼备",
                    L"S4 L 杀戮机器2 配合 神骑士 + 圣鸟艾鲁罗，凹 攻击力提升４ + 杀戮魔神"
                },
                {{
                    {L"L 核心位", 1, true,
                        {263, 207, 29, 317},
                        {L"火之精髓", L"冰结之精髓", L"杀戮魔神", L"杀戮魔神"},
                        {L"智力提升２", L"智力提升３", L"攻击力提升３", L"攻击力提升４"},
                        {L"ＨＰ提升２", L"ＨＰ提升２", L"ＨＰ提升３", L"ＨＰ提升４"}},
                    {L"S 物理补伤", 2, false,
                        {6, 132, 72, 473},
                        {L"大力士", L"剑术", L"剑术", L"杀戮魔神"},
                        {L"攻击力提升２", L"攻击力提升３", L"攻击力提升３", L"攻击力提升４"},
                        {L"强化者", L"强化者", L"强化者", L"强化者"}},
                    {L"S 主力治疗", 0, false,
                        {12, 73, 151, 574},
                        {L"全体恢复", L"全体恢复", L"全体恢复", L"超恢复ＳＰ"},
                        {L"智力提升２", L"智力提升３", L"智力提升３", L"智力提升４"},
                        {L"ＭＰ提升２", L"神圣", L"ＭＰ提升３", L"ＭＰ提升４"}},
                    {L"S 替补轮换", 3, false,
                        {4, 128, 161, 331},
                        {L"暗之精髓", L"剑术", L"大力士", L"超恢复ＳＰ"},
                        {L"敏捷提升２", L"敏捷提升３", L"敏捷提升３", L"敏捷提升４"},
                        {L"支援者", L"支援者", L"支援者", L"支援者"}}
                }}
            },
            {
                L"抓怪特化", L"抓怪倍率特化流", L"S×4 · 高难抓怪",
                L"全员高攻上限 + 突发巴依奇尔托/全力冲刺 + 强化者，一回合把抓怪百分比拉满。",
                {
                    L"S1 优先凑 突发巴依奇尔托/全力冲刺 打手 + 强化者（巴依奇尔托）",
                    L"S2 全队统一凹 攻击力提升３ + 强化者，显著提升中盘野生怪抓捕率",
                    L"S3 换装 战斧龙 + 赤磷龙 + 杀戮机器，物理面板成型",
                    L"S4 终盘高攻多动阵，凹 攻击力提升４ + 强化者 + 超恢复ＳＰ 防翻车"
                },
                {{
                    {L"主抓手", 2, false,
                        {6, 72, 72, 317},
                        {L"大力士", L"剑术", L"剑术", L"杀戮魔神"},
                        {L"攻击力提升２", L"攻击力提升３", L"攻击力提升３", L"攻击力提升４"},
                        {L"强化者", L"强化者", L"强化者", L"强化者"}},
                    {L"副抓手", 2, false,
                        {84, 128, 161, 326},
                        {L"爆炸之心", L"剑术", L"大力士", L"杀戮魔神"},
                        {L"攻击力提升２", L"攻击力提升３", L"攻击力提升３", L"攻击力提升４"},
                        {L"强化者", L"强化者", L"强化者", L"强化者"}},
                    {L"会心/多动", 2, false,
                        {132, 132, 29, 473},
                        {L"剑术", L"剑术", L"剑术", L"杀戮魔神"},
                        {L"攻击力提升２", L"攻击力提升３", L"攻击力提升３", L"攻击力提升４"},
                        {L"强化者", L"强化者", L"强化者", L"强化者"}},
                    {L"加攻续航", 0, false,
                        {12, 73, 129, 574},
                        {L"全体恢复", L"全体恢复", L"全体恢复", L"超恢复ＳＰ"},
                        {L"强化者", L"强化者", L"强化者", L"强化者"},
                        {L"支援者", L"支援者", L"支援者", L"支援者"}}
                }}
            }
        };
        return list;
    }

    // Walk skill evolution / synthesis tree to find the best carrier in ranch and exact SP needed.
    static SkillAssetStatus trackSkillAsset(const std::wstring& target, const wchar_t* slotKind,
                                            const Book& book, const Profiles& art) {
        SkillAssetStatus st;
        st.targetName = target;
        st.slotKind = slotKind;
        if (target.empty()) return st;

        // 1. Check if any synced unit in ranch already has the exact target skill.
        for (const auto& u : book.units) {
            if (!u.synced || !u.uid || !u.hasSkill(target)) continue;
            st.state = 3;
            st.carrierUid = u.uid;
            st.carrierSpecies = u.species;
            st.currentSp = std::max(0, u.skillSp(target));
            st.summary = L"✓ 已有 · " + book.name(u.species) + L" #" + std::to_wstring(u.uid);
            return st;
        }

        // 2. BFS/DFS up the prerequisite chain to find the closest precursor owned in ranch.
        struct PrecursorHit {
            int depth = 99;
            int missing = 9999;
            uint32_t uid = 0;
            Species species = 0;
            std::wstring tree;
            std::wstring nextStep;
            int curSp = 0;
            int reqSp = 0;
        };
        PrecursorHit best;

        auto search = [&](auto&& self, const std::wstring& nodeName, int depth) -> void {
            if (depth > 4 || !art.skillCtx.talents.contains(nodeName)) return;
            const auto& node = art.skillCtx.talents.at(nodeName);
            for (const auto& inName : node.inputs) {
                int req = node.requiredSp > 0 ? node.requiredSp : 0;
                if (!req) {
                    if (auto ti = art.talentInfo.find(inName); ti != art.talentInfo.end() && !ti->second.steps.empty())
                        req = ti->second.steps.back().sp;
                    else req = 100;
                }
                for (const auto& u : book.units) {
                    if (!u.synced || !u.uid) continue;
                    int cur = u.skillSp(inName);
                    if (cur < 0) continue;
                    int eff = cur + std::max(0, u.unspentSp);
                    int miss = std::max(0, req - eff);
                    if (depth < best.depth || (depth == best.depth && miss < best.missing)) {
                        best = {depth, miss, u.uid, u.species, inName, nodeName, cur, req};
                    }
                }
                self(self, inName, depth + 1);
            }
        };
        search(search, target, 1);

        if (best.uid) {
            st.carrierUid = best.uid;
            st.carrierSpecies = best.species;
            st.precursorTree = best.tree;
            st.evolveStep = best.nextStep;
            st.currentSp = best.curSp;
            st.requiredSp = best.reqSp;
            st.missingSp = best.missing;
            if (best.missing == 0) {
                st.state = 2;
                st.summary = L"★ 可进化 · #" + std::to_wstring(best.uid) + L" " + best.tree +
                             L" (" + std::to_wstring(best.curSp) + L"/" + std::to_wstring(best.reqSp) + L")";
            } else {
                st.state = 1;
                st.summary = L"差 " + std::to_wstring(best.missing) + L" SP · #" + std::to_wstring(best.uid) +
                             L" " + best.tree + L"→" + best.nextStep;
            }
            return st;
        }

        // 3. Not in ranch yet. Give concise acquisition hint.
        st.state = 0;
        if (auto it = art.skillCtx.talents.find(target); it != art.skillCtx.talents.end()) {
            const auto& node = it->second;
            if (!node.inputs.empty()) st.summary = L"待进化 · 需 " + node.inputs.front();
            else if (node.kind == SkillNode::random) st.summary = L"随机携带 · 查技能图鉴";
            else if (!node.owners.empty()) st.summary = L"待获取 · 来源 " + book.name(node.owners.front());
            else st.summary = L"待获取";
        } else {
            st.summary = L"待获取";
        }
        return st;
    }

    static bool matchesRole(int roleKind, const Individual& u, const Profiles& art) {
        int mask = 0;
        for (const auto& s : u.skills) {
            auto ti = art.talentInfo.find(s.name);
            if (ti == art.talentInfo.end()) continue;
            int avail = std::max(0, s.sp) + std::max(0, u.unspentSp);
            for (const auto& step : ti->second.steps) {
                if (step.sp > avail) continue;
                auto ab = art.abilities.find(step.effect);
                if (ab == art.abilities.end()) continue;
                const auto& a = ab->second;
                if (a.tags.contains(L"被动") || a.tags.contains(L"下回合")) continue;
                if (a.tags.contains(L"回血") && (a.target == L"我方单体" || a.target == L"我方全体")) mask |= 1;
                if (a.tags.contains(L"攻击") && a.target == L"敌方全体") mask |= 2;
                if (a.tags.contains(L"攻击") && a.target == L"敌方单体") mask |= 4;
                if (a.tags.contains(L"强化") || a.tags.contains(L"弱化")) mask |= 8;
            }
        }
        if (roleKind == 0) return (mask & 1) != 0;
        if (roleKind == 1) return (mask & 2) != 0;
        if (roleKind == 2) return (mask & (4 | 2)) != 0;
        return mask != 0;
    }

    static BlueprintEvaluation evaluate(int archetypeIdx, int stageIdx, const Exploration& exp,
                                        const Book& book, const Profiles& art) {
        const auto& all = archetypes();
        BlueprintEvaluation ev;
        ev.archetypeIdx = std::clamp(archetypeIdx, 0, int(all.size()) - 1);
        ev.stageIdx = std::clamp(stageIdx, 0, 3);
        const auto& arch = all[ev.archetypeIdx];
        const auto access = exp.access();

        // Anti-brick check: count backup units (non-main-party synced Lv>=5) and healers
        int backupFighters = 0, totalHealers = 0;
        for (const auto& u : book.units) {
            if (!u.synced || !u.uid) continue;
            if (u.party != 1 && u.level >= 5) ++backupFighters;
            if (matchesRole(0, u, art)) ++totalHealers;
        }
        if (backupFighters < 2) {
            ev.backupSafe = false;
            ev.safetyWarning = L"⚠ 备用战力偏少（非主力Lv5+仅 " + std::to_wstring(backupFighters) +
                               L" 只），请分批合成，别把主力一口气掏空！";
        } else if (totalHealers <= 1) {
            ev.backupSafe = false;
            ev.safetyWarning = L"⚠ 全牧场仅 " + std::to_wstring(totalHealers) +
                               L" 只治疗怪，配种前请先留好备用治疗位。";
        }

        std::set<uint32_t> claimedUids;
        static constexpr const wchar_t* skillKinds[3] = {L"核心", L"属性凹点", L"续航辅助"};

        for (int i = 0; i < 4; ++i) {
            const auto& sc = arch.slots[i];
            auto& se = ev.slots[i];
            se.slotIdx = i;
            se.target = sc.speciesAt(ev.stageIdx);
            se.roleLabel = sc.roleLabel;
            se.largeCore = sc.largeCore;

            // Build concise evolution chain label (deduplicating adjacent identical species)
            Species prevSp = 0;
            for (int s = 0; s < 4; ++s) {
                Species sp = sc.speciesAt(s);
                if (sp == prevSp) continue;
                if (!se.chainText.empty()) se.chainText += L" → ";
                if (s == ev.stageIdx) se.chainText += L"[" + book.name(sp) + L"]";
                else se.chainText += book.name(sp);
                prevSp = sp;
            }

            // 1. Look for exact target or later-stage evolution in the same chain!
            const Individual* bestMatch = nullptr;
            bool isHigherStage = false;
            for (const auto& u : book.units) {
                if (!u.synced || !u.uid || claimedUids.contains(u.uid)) continue;
                bool match = (u.species == se.target);
                bool higher = false;
                if (!match) {
                    for (int s = ev.stageIdx + 1; s < 4; ++s) {
                        if (u.species == sc.speciesAt(s)) { match = true; higher = true; break; }
                    }
                }
                if (!match) continue;
                if (!bestMatch || (higher && !isHigherStage) || (higher == isHigherStage && u.level > bestMatch->level)) {
                    bestMatch = &u;
                    isHigherStage = higher;
                }
            }

            if (bestMatch) {
                claimedUids.insert(bestMatch->uid);
                se.state = 2;
                se.unitUid = bestMatch->uid;
                se.unitSpecies = bestMatch->species;
                se.unitLevel = std::max(0, bestMatch->level);
                se.statusText = (isHigherStage ? L"✓ 上位已就位 · " : L"✓ 已就位 · ") +
                                book.name(bestMatch->species) + L" #" + std::to_wstring(bestMatch->uid) +
                                L" Lv." + std::to_wstring(se.unitLevel);
                ++ev.readySlots;
            } else {
                // 2. Find best stand-in from current ranch matching this slot's role
                const Individual* standIn = nullptr;
                for (const auto& u : book.units) {
                    if (!u.synced || !u.uid || claimedUids.contains(u.uid)) continue;
                    if (!matchesRole(sc.roleKind, u, art)) continue;
                    if (!standIn || std::tuple{u.party == 1, u.level} > std::tuple{standIn->party == 1, standIn->level}) {
                        standIn = &u;
                    }
                }
                if (standIn) {
                    claimedUids.insert(standIn->uid);
                    se.state = 1;
                    se.usingStandIn = true;
                    se.unitUid = standIn->uid;
                    se.unitSpecies = standIn->species;
                    se.unitLevel = std::max(0, standIn->level);
                    se.statusText = L"◐ 暂代 · " + book.name(standIn->species) + L" #" +
                                    std::to_wstring(standIn->uid) + L" → 换 " + book.name(se.target);
                    ++ev.standInSlots;
                } else {
                    se.state = 0;
                    se.statusText = L"○ 待补齐 · 目标 " + book.name(se.target);
                }
            }

            // Acquire hint for target species
            if (access.places.contains(se.target)) {
                se.acquireHint = L"当前可抓 · " + access.places.at(se.target);
            } else if (auto it = book.entries.find(se.target); it != book.entries.end()) {
                if (!it->second.locations.empty()) se.acquireHint = L"原野 · " + it->second.locations.front();
                else if (!it->second.recipes.empty()) se.acquireHint = L"配种 · " + book.describe(it->second.recipes.front());
                else se.acquireHint = it->second.notice;
            }

            // 3. Evaluate the 3 skill asset slots
            auto skNames = sc.skillsAt(ev.stageIdx);
            for (int k = 0; k < 3; ++k) {
                ++ev.totalSkills;
                se.skills[k] = trackSkillAsset(skNames[k], skillKinds[k], book, art);
                if (se.skills[k].state == 3) ++ev.readySkills;
            }
        }

        // Build dynamic auto-checked "Next Best Actions" queue (up to 6 items)
        // Action 1: Backup guard
        {
            BlueprintAction a;
            a.kind = BlueprintAction::kindGuard;
            a.done = ev.backupSafe;
            a.title = ev.backupSafe ? L"✓ 备用战力充足，可安全分批配种"
                                    : L"先保留备用战力与治疗位，勿掏空主力";
            a.detail = ev.backupSafe ? L"非主力 Lv.5+ 备用怪 ≥ 2 且治疗位安全"
                                     : ev.safetyWarning;
            ev.actions.push_back(std::move(a));
        }

        // Action 2: Top SP evolution opportunities (deduplicated by carrierUid + precursorTree)
        std::set<std::pair<uint32_t, std::wstring>> seenSp;
        int spActions = 0;
        for (const auto& se : ev.slots) {
            for (const auto& sk : se.skills) {
                if ((sk.state == 1 || sk.state == 2) && sk.carrierUid && spActions < 2) {
                    auto key = std::pair{sk.carrierUid, sk.precursorTree};
                    if (!seenSp.insert(key).second) continue;
                    BlueprintAction a;
                    a.kind = BlueprintAction::kindTrainSp;
                    a.done = (sk.state == 2);
                    a.trainUid = sk.carrierUid;
                    a.trainSkill = sk.precursorTree;
                    a.trainTargetSp = sk.requiredSp;
                    a.title = (sk.state == 2 ? L"✓ 可进化「" : L"刷 SP 进化「") + sk.evolveStep + L"」";
                    a.detail = book.name(sk.carrierSpecies) + L" #" + std::to_wstring(sk.carrierUid) +
                               L" · " + sk.precursorTree + L" " + std::to_wstring(sk.currentSp) +
                               L"/" + std::to_wstring(sk.requiredSp) + L" SP" +
                               (sk.missingSp > 0 ? L"（差 " + std::to_wstring(sk.missingSp) + L"）" : L"（已满可配）");
                    a.ctaLabel = sk.state == 2 ? L"去配种" : L"送去代练";
                    ev.actions.push_back(std::move(a));
                    ++spActions;
                }
            }
        }

        // Action 3: Missing / stand-in slot targets (up to 3)
        int slotActions = 0;
        for (const auto& se : ev.slots) {
            if (slotActions >= 3) break;
            BlueprintAction a;
            a.kind = BlueprintAction::kindWishSlot;
            a.done = (se.state == 2);
            a.wishSpecies = se.target;
            for (const auto& sk : se.skills) if (!sk.targetName.empty()) a.wishSkills.push_back(sk.targetName);
            if (se.state == 2) {
                a.title = L"✓ " + std::wstring(se.roleLabel) + L"「" + book.name(se.target) + L"」已就位";
                a.detail = se.statusText;
            } else {
                a.title = std::wstring(se.usingStandIn ? L"升级" : L"补齐") + se.roleLabel +
                          L" → " + book.name(se.target);
                a.detail = se.acquireHint.empty() ? se.statusText : se.acquireHint;
                a.ctaLabel = L"+ 追踪";
            }
            ev.actions.push_back(std::move(a));
            ++slotActions;
        }

        // Action 4: Stage EXP carry recommendation
        {
            int metalTier = std::clamp(ev.stageIdx == 0 ? 0 : ev.stageIdx <= 2 ? 1 : 2, 0, 2);
            auto recs = recommendMetalCarries(metalTier, exp, book, art);
            if (!recs.empty()) {
                const auto& bestCarry = recs.front();
                BlueprintAction a;
                a.kind = BlueprintAction::kindCarry;
                a.done = bestCarry.owned;
                a.wishSpecies = bestCarry.species;
                a.wishSkills = {bestCarry.recSkills[0], bestCarry.recSkills[1]};
                a.title = bestCarry.owned
                    ? L"✓ 阶段经验打手「" + book.name(bestCarry.species) + L"」已有"
                    : L"制作阶段经验打手「" + book.name(bestCarry.species) + L"」";
                a.detail = bestCarry.traitsSummary + L" · 配 " + bestCarry.recSkills[0] + L"+" + bestCarry.recSkills[1];
                a.ctaLabel = bestCarry.owned ? L"去代练" : L"+ 追踪";
                ev.actions.push_back(std::move(a));
            }
        }

        for (const auto& a : ev.actions) if (a.done) ++ev.doneActions;
        return ev;
    }

    // Recommend stage-appropriate EXP / metal-hunting carries (not limited to already-owned units).
    static std::vector<MetalCarryRec> recommendMetalCarries(int tier, const Exploration& exp,
                                                            const Book& book, const Profiles& art) {
        const int stage = detectStage(exp);
        const auto access = exp.access();
        std::map<Species, uint32_t> owned;
        for (const auto& u : book.units) {
            if (u.synced && u.uid && !owned.contains(u.species)) owned[u.species] = u.uid;
        }
        auto maxRankForStage = [&](int st) {
            if (tier == 0) return st == 0 ? 3 : 5;
            if (tier == 1) return st == 0 ? 4 : st == 1 ? 6 : 8;
            return 9;
        };
        const int maxRank = maxRankForStage(stage);
        std::vector<MetalCarryRec> recs;
        for (const auto& [id, e] : book.entries) {
            auto stIt = art.profiles.find(id);
            if (stIt == art.profiles.end()) continue;
            const auto& st = stIt->second;
            int rScore = Book::rankScore(e.rank);
            bool isOwned = owned.contains(id);
            bool isWildNow = access.places.contains(id);
            if (!isOwned && !isWildNow && rScore > maxRank) continue;
            if (!isOwned && !isWildNow && e.recipes.empty() && e.locations.empty()) continue;

            int traitScore = 0;
            bool hasCoreMetalTrait = false;
            std::vector<std::wstring> matchedTraits;
            for (int j = 0; j < 3; ++j) {
                const auto& t = st.traits[j];
                if (t.empty()) continue;
                int bonus = 0;
                if (t == L"金属杀手") { bonus = 56; hasCoreMetalTrait = true; }
                else if (t == L"金属猎人") { bonus = 46; hasCoreMetalTrait = true; }
                else if (t == L"2~3次行动") { bonus = 36; hasCoreMetalTrait = true; }
                else if (t == L"2次行动") { bonus = 32; hasCoreMetalTrait = true; }
                else if (t == L"1~2次行动") { bonus = 24; hasCoreMetalTrait = true; }
                else if (t == L"会心率提升超") bonus = 30;
                else if (t == L"会心率提升大") bonus = 20;
                else if (t == L"全力冲刺") bonus = 18;
                else if (t == L"全体攻击") bonus = 16;
                else if (t == L"突发比奥拉") bonus = 14;
                else if (t == L"突发巴依奇尔托") bonus = 12;
                else if (t == L"抗闪避") bonus = 10;
                if (bonus) {
                    traitScore += bonus;
                    matchedTraits.push_back(t);
                }
            }
            if (!hasCoreMetalTrait || traitScore < (tier == 0 ? 40 : 50)) continue;

            int score = traitScore + st.cap[4] / (tier == 2 ? 18 : tier == 1 ? 26 : 38);
            if (isOwned) score += 16;
            else if (isWildNow) score += 14;
            else if (!e.locations.empty()) score += 4;

            MetalCarryRec rec;
            rec.species = id;
            rec.score = score;
            rec.speedCap = st.cap[4];
            rec.owned = isOwned;
            rec.wildNow = isWildNow;
            rec.ownedUid = isOwned ? owned[id] : 0;
            rec.rank = wide(e.rank);
            for (size_t i = 0; i < matchedTraits.size() && i < 3; ++i) {
                if (i) rec.traitsSummary += L" · ";
                rec.traitsSummary += matchedTraits[i];
            }
            if (isOwned) rec.acquireNote = L"✓ 牧场已有 #" + std::to_wstring(rec.ownedUid);
            else if (isWildNow) rec.acquireNote = L"当前可抓 · " + access.places.at(id);
            else if (!e.locations.empty()) rec.acquireNote = L"原野线索 · " + e.locations.front();
            else rec.acquireNote = L"配种合成 · 阶位 " + rec.rank;

            if (tier == 0) {
                rec.recSkills = {L"大力士", L"敏捷提升２"};
            } else if (tier == 1) {
                rec.recSkills = {L"剑术", L"敏捷提升３"};
            } else {
                rec.recSkills = {L"杀戮魔神", L"敏捷提升４"};
            }
            recs.push_back(std::move(rec));
        }
        std::stable_sort(recs.begin(), recs.end(), [](const MetalCarryRec& a, const MetalCarryRec& b) {
            if (a.score != b.score) return a.score > b.score;
            if (a.speedCap != b.speedCap) return a.speedCap > b.speedCap;
            return a.species < b.species;
        });
        if (recs.size() > 5) recs.resize(5);
        return recs;
    }
};

} // namespace hud
