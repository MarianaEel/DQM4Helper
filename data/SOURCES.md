# 本地资料来源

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
