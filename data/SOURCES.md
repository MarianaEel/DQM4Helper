# 本地资料来源

## v0.19.0 技能数据

本版对照 [GameWith 简体中文技能表](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents) 核对 318 个技能名、580 个资料编号和前置关系。招式摘要沿用 v0.18.0，进化说明按本次核对的条件重写。旧版提交未注明最初整理过程，以下列出本次逐项核对的依据。

- `skills.tsv` 按资料编号列出物种固有技能。按技能表的持有者编号剔除随机持有者，再反查每个物种，修正 131 条记录。例如[和心](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents/peacemaker)对应饭团史莱姆，ＨＰ提升１只可能随机出现。
- `talents.tsv` 依次为技能名、招式与加成摘要、进化说明。短横表示该项没有摘要或说明。显示文字不参与配方运算。
- `skill_points.tsv` 记录 318 项技能的 2,890 个习得条件。每行以技能名开头，之后每列为累计 SP 和对应效果。点数与名称按[技能表](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents)的编号配对，逐项核对旧表中的招式顺序与能力加成总数。例如[史莱姆源力](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents/slimer)在 3 SP 学会美拉，10 SP 学会霍伊米。
- `ability_effects.tsv` 根据 [GameWith 特技一览](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/abilities) 和[特性一览](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/traits)整理技能点可习得的 227 个主动招式与 26 个被动特性。列为名称、类别、目标、基础 MP 消耗、效果摘要和筛选标签。标签按每一招的实际用途整理，以空格分隔，可同时有多个效果。作用范围取自目标列。随机治疗、复活和攻击吸血均不计入全体回血。主动招式按名称与 SP 表匹配，独立于同名怪物特性。能力值加成从当前技能的 SP 表逐项累加。数值是攻略参考值，未模拟装备或战斗中的修正。
- `skill_sources.tsv` 每行先写技能名和规则类型，后续字段为参数。25 条 `random` 记录列出 417 个可能随机持有的物种关联，7 条 `reward` 记录列出奖励提示。其余 54 条为配种规则。`points` 后为所需 SP 与前置名，`allMax` 需要所有列出的技能，`anyMax` 任选两种，`requiredAny` 固定第一种并从其余技能中选一种。后三种要求各项 SP 分别达到上限。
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
