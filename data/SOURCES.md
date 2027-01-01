# 本地资料来源

## DQM4 物种特性校对

`stats.tsv` 按资料编号关联物种，`traits.tsv` 按特性名提供效果摘要。2026-12-31 按物种逐项核对 580 只、139 种特性，共 3,480 个栏位。基础特性在 Lv.1、20、40 解锁，L 型在 Lv.1、1、60 追加三项。两种体型共享基础特性。初始体型是另一个字段，图鉴中初始 S 型 468 只、L 型 112 只，不能据此推断某只个体的体型。

- [中文记录](../docs/trait-reference.tsv)来自 [GameWith 图鉴目录](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/monsters)及每只的详情页。逐页核对图鉴号、资料 ID 和名字，读取每个特性旁边的体型与等级标签，记录为 `S:等级:名称`（基础）或 `L:等级:名称`（追加）。同一物种的六项与本地名称、分组、等级、顺序均相符。
- [日文记录](../docs/trait-reference-ja.tsv)保留日文名、中文对照、原始条件和出处。[HyperWiki 物种表](https://hyperwiki.jp/dqm4/monster/)覆盖所有物种。001–573 的 3,438 项条件来自 138 个特性持有者页面，如[火之破防](https://hyperwiki.jp/dqm4/ability/ab148/)。574–580 在总表没有编号，用日文名关联 [DQM4 DB](https://games.ki2.dev/dqm4/m/574/) 的 7 个详情页补核 42 项。按物种、基础或追加、等级、特性名称逐项比较，两项 L 型 Lv.1 不依赖列表先后。3,480 项相符。
- [Gamerch 行动次数名单](https://gamerch.com/monsters4/1038643)另核对了全部物种的行动类特性及体型。该汇总表未给等级，另抽查了 18 个详情页，含 [574](https://gamerch.com/monsters4/1038359) 至 [580](https://gamerch.com/monsters4/1038365) 全部特典物种。上述网站可能共用底层资料，未逐只进行实机测试。

在仓库根目录使用 Python 3.10 以上运行 `python -X utf8 tools/audit_traits.py` 可以离线复查。脚本从 `src/bestiary.hpp` 读取本地解锁等级，按图鉴号和资料 ID 关联，统一全半角。任一来源有错配或缺失则返回非零。重新抓取中文资料需要 requests，运行 `python -X utf8 tools/fetch_traits.py --refresh` 后用 `python -X utf8 tools/audit_traits.py --export build/new-traits.tsv` 生成新的对照文件，保留原快照供核对。中断后去掉 `--refresh` 可复用已完成的页面记录。

单独核对了[微笑蜥蜴的中文资料](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/monsters/raptile)和[日文图鉴](https://gamerch.com/monsters4/1012242)。图鉴 084 对应资料编号 263，固有技能为气息。基础特性是连续×4、狂战士、带电体质。L 型追加 2次行动、火之破防大、全体攻击。两种体型都没有火之秘诀。火属性破防的数值另见[吐息机制](https://gamewith.jp/monsters4/594317)。以上核对基于攻略资料，未逐只实机测试。

## v0.19.0 技能数据

本版对照 [GameWith 简体中文技能表](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents) 核对 318 个技能名、580 个资料编号和前置关系。招式摘要沿用 v0.18.0，进化说明按本次核对的条件重写。旧版提交未注明最初整理过程，以下列出本次逐项核对的依据。

- `skills.tsv` 按资料编号列出物种固有技能。按技能表的持有者编号剔除随机持有者，再反查每个物种，修正 131 条记录。例如[和心](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents/peacemaker)对应饭团史莱姆，ＨＰ提升１只可能随机出现。
- `talents.tsv` 依次为技能名、招式与加成摘要、进化说明。短横表示该项没有摘要或说明。显示文字不参与配方运算。
- `skill_points.tsv` 记录 318 项技能的 2,890 个习得条件。每行以技能名开头，之后每列为累计 SP 和对应效果。点数与名称按[技能表](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents)的编号配对，逐项核对旧表中的招式顺序与能力加成总数。例如[史莱姆源力](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents/slimer)在 3 SP 学会美拉，10 SP 学会霍伊米。
- `ability_effects.tsv` 根据 [GameWith 特技一览](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/abilities) 和[特性一览](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/traits)整理技能点可习得的 227 个主动招式与 26 个被动特性。列为名称、类别、目标、基础 MP 消耗、效果摘要和筛选标签。标签按每一招的实际用途整理，以空格分隔，可同时有多个效果。作用范围取自目标列。随机治疗、复活和攻击吸血均不计入全体回血。主动招式按名称与 SP 表匹配，独立于同名怪物特性。能力值加成从当前技能的 SP 表逐项累加。数值是攻略参考值，未模拟装备或战斗中的修正。
- [鲁卡南](https://gamewith.jp/monsters4/576460)和[鲁卡尼](https://gamewith.jp/monsters4/576459)只降低防御力，标记为弱化、降防。保留抓怪辅助用途，清场与单攻统计排除这两招。
- `skill_sources.tsv` 每行先写技能名和规则类型，后续字段为参数。25 条 `random` 记录列出 419 个可能随机持有的物种关联，7 条 `reward` 记录列出奖励提示。其余 54 条为配种规则。`points` 后为所需 SP 与前置名，`allMax` 需要所有列出的技能，`anyMax` 任选两种，`requiredAny` 固定第一种并从其余技能中选一种。后三种要求各项 SP 分别达到上限。
- 2026-12-31 的 Steam 26482399 实机牧场中，有一只金属史莱姆同时持有火之心和弱化防护。按 [HyperWiki 的金属史莱姆出现场所表](https://hyperwiki.jp/dqm4/monster/mn341/)补入弱化防护和休息防护。金属史莱姆在各地都可能携带 ＨＰ提升１，另一个候选随地区变化。枯木地区为弱化防护，原木、大木和大树地区为休息防护，树冰地区为电击防护。地区条件只用于野外捕获，已持有个体按实际技能核对。未逐地区实抓。
- 已见过带红剑和智力提升１的蜡烛怪。[初始伙伴的记录](https://dqm4.gmnavi.jp/monster/obakekyandoru/)也提到了这两项技能，无法据此推断野外随机技能，因此未将它加入智力提升１的捕获来源。
- 对照 [超恢复ＳＰ](https://gamewith.jp/monsters4/591712)、[剑豪ＳＰ](https://gamewith.jp/monsters4/576404)、[大吐息ＳＰ](https://gamewith.jp/monsters4/576360)、[神圣暴雪ＳＰ](https://gamewith.jp/monsters4/576415)和[黑暗爆炎ＳＰ](https://gamewith.jp/monsters4/576414)核对可选前置。徽章兑换数量见 [SP 技能奖励表](https://gamewith.jp/monsters4/575824)，共斗蛋条件见[新手术士](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents/minor-mage)等技能详情。

以上为攻略资料核对，未逐个实机验证。物种数量无法确定个体的技能、继承状态或 SP。

物种和配方两份 TSV 从 [xiaofei-dev/dqm4-pc-mods](https://github.com/xiaofei-dev/dqm4-pc-mods/tree/4d5889417ecb467ba434e0d2f122869386d6371e/mods/SynthesisAssist/Scripts) 的 local_names.lua 与 species_recipes.lua 整理。只取物种身份、中文名、系别、阶级与配方事实，按编号和日文名交叉核对。原配方资料指向 [GameWith 配种计算器](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/synthesis/calculator)。本地资料可能与游戏更新后的名称或条件有差异。

保留上游 [PolyForm Noncommercial 1.0.0](LICENSE.txt) 许可。这些社区资料保留原许可，完整包用于个人非商业用途。未取得商业 QA 授权。助手的路线实现与这些数据文件分离。

species.tsv 每行依次是资料编号、中文名、系别、阶级。recipes.tsv 每行是结果编号、阶级条件或短横、各亲本编号或系别。共 580 个物种，527 条指定双亲、49 条指定亲本加系别、252 条系别、22 条四祖配方。

## 第六版

stats.tsv 根据同一版本的 [monster_traits_data.lua](https://github.com/xiaofei-dev/dqm4-pc-mods/blob/4d5889417ecb467ba434e0d2f122869386d6371e/mods/SynthesisAssist/Scripts/monster_traits_data.lua) 按日文物种名匹配，对应上面的非商业许可。每行依次包含资料编号、六项上限、三项基础特性和三项 L 型追加特性。第七版开始不再使用系别插画。

小徽章地点参考 [GameWith 中文攻略](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/articles/mini-medals) 和[日文位置表](https://gamewith.jp/monsters4/576176)。地名按中文攻略整理，未逐条实机核对。界面参考 [HunterPie 怪物组件](https://docs.hunterpie.com/posts/monster-widget/) 的信息分组，绘制与布局使用本项目代码。


## 第七版

wiki.tsv 每行记录资料 ID 和图标地址的发布版本号。数据源为 [GameWith 怪物一览](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/monsters) 与[配种目录](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/synthesis)。这是第三方 Wiki 的物种图片来源，不代表获得官方发行授权。图标权利归原权利人。助手按需显示，本地缓存不随压缩包提供。

## 第九版

locations.tsv 按[中文怪物一览](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/monsters)核对资料编号、显示序号、同种配方加值条件、获得途径及原野出没记录。每行依次为资料 ID、三位图鉴号、同种组合所需加值、额外提示以及零至多条地点记录。没有额外提示用短横表示。加值为 0 代表没有收录附加值条件。数据文件沿用前述本机预览使用范围。配种用途由本地配方反查生成。

界面设计参考 HunterPie 的[配色分层](https://github.com/HunterPie/HunterPie/blob/1fa919b7706624dc1a956e9e6e113183b001ce1f/HunterPie.UI/Resources/Colors/Scheme.xaml)和[精简组件](https://github.com/HunterPie/HunterPie/blob/1fa919b7706624dc1a956e9e6e113183b001ce1f/HunterPie/Themes/Minimal/MonsterWidget.xaml)。未引入其源码、主题或图标。

第十四版核对了 [HyperWiki 固定容器](https://hyperwiki.jp/dqm4/medal/) 和 [GameWith 随机容器](https://gamewith.jp/monsters4/576176) 中愁叹魔巢 6 楼的三处罐子。怪物掉落参考 [恶魔罐](https://hyperwiki.jp/dqm4/monster/mn418/) 与 [罐子怪](https://hyperwiki.jp/dqm4/monster/mn475/)。线索仅供查找，不表示已检测容器内容。

## 第十六版

原野手记的容器提供端参考 Tashi 的 [Minimap Explorer 物件定义](https://github.com/xiaofei-dev/dqm4-pc-mods/blob/4d5889417ecb467ba434e0d2f122869386d6371e/mods/MinimapExplorer/Scripts/mapitems.lua) 与[奖励表处理](https://github.com/xiaofei-dev/dqm4-pc-mods/blob/4d5889417ecb467ba434e0d2f122869386d6371e/mods/MinimapExplorer/Scripts/fullmap_chests.lua)。provider/field_query.hpp 根据同一提交的 [chest_flags.cpp](https://github.com/xiaofei-dev/dqm4-pc-mods/blob/4d5889417ecb467ba434e0d2f122869386d6371e/native/MinimapExplorer/chest_flags.cpp) 适配了当前构建的只读查询与版本限制。保留 [PolyForm Noncommercial 1.0.0](LICENSE.txt)，用于非商业试验。包内没有其地图插件、图标和预编译模块。未取得额外的商业授权。
