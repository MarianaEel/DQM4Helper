# DQM4 Companion · 数据接口 v1 预览

目标平台为 Windows x64 Steam 正式版。已为 1.0.1.0、构建 26482399 编译测试模块。接口无需 QA 调试器、游戏源码、内网或账号。已验证跨进程传输，尚未验证游戏内采集。

## 玩家工具如何接入

1. C++20 消费者只需 include 文件夹。包含 dqm4/local.hpp，实例化 dqm4::v1::LocalReader 并调用 read()。每次绘制只读一次。没有快照时立即隐藏旧信息。
2. 其他语言启动 build/DQM4-Feed.exe --watch，按行读取标准输出中的 UTF-8 JSON。--once 只取一次。调用者应停止自己启动的 --watch 子进程。输出不含地址、存档路径、用户标识和游戏内部对象。
3. 使用 build/DQM4-Feed.exe --demo 在独立控制台启动回放源，Ctrl+C 退出。回放源与 Steam 提供端不能同时运行。测试后关闭回放源。
4. build/DQM4-Overlay.exe 默认只接受 steam 数据，并且只在游戏窗口处于前台时尝试绘制。客户端仅查询前台程序文件名和窗口尺寸。没有提供端时会等待。Ctrl+C 关闭。正式版客户端不加载模拟目标，按 F10 开关中文菜单。

本机 Windows 会话内采用命名共享内存，读取端只申请 FILE_MAP_READ，按帧复制。单一提供端，多个读者，无网络端口。上限为 1024 条库存和 256 个个体，名称最多 127 个 UTF-8 字节。超限帧拒绝发送。原始共享内存结构是内部实现，外部工具请使用 Reader 或 JSON。通道使用 Windows 默认访问控制，来源字段不是身份凭证，不能据此信任其他本机进程或执行其命令。

## 查看示例

在项目根目录运行 `build\DQM4-Inspect.exe`，每行一个完整 JSON 对象。可对照 本地构建生成的 build/sample.jsonl。五帧依次为原野、战斗、驯服后、配种后、连接超时。演示物种编号和数量都是测试值。

```cpp
#include <dqm4/v1.hpp>

void update(const dqm4::v1::Reader& source) {
    const auto view = source.read();
    if (!view.data) return; // 有旧标签时应在这里清除
    for (const auto& actor : view.data->visible) {
        const auto stock = view.data->lookup(actor.species);
        if (!stock.owned.has_value()) continue;
        // 数量为 *stock.owned，包括已核实的 0。
    }
}
```

将 include 加入 C++20 的头文件路径。见 [只读接口](include/dqm4/v1.hpp)、[JSON 编码](include/dqm4/json.hpp) 和 [示例客户端](examples/inspect.cpp)。C++ 类型供同一构建内的模块使用，不保证跨编译器的二进制兼容性。独立工具可消费 UTF-8 JSON Lines。当前没有网络服务、玩家账户或远程访问。

## 快照约定

| 字段 | 约定 |
|---|---|
| schema | 固定为 dqm4.v1。消费端应拒绝无法识别的主版本。 |
| status | waiting 等待首帧、ready 可用、stale 超时、disconnected 主动断开。仅在 ready 时读取 snapshot。 |
| ageMs | 读取时距本地收到快照的毫秒数。两秒未收到新帧则清空返回值。消费端也应在数据流停止时隐藏旧画面。 |
| source | steam 为正式版提供端，replay 为回放，qa 为测试提供端。此标记不用于身份认证。 |
| session、sequence | 十进制字符串，避免 JavaScript 丢失整数精度。切档更换递增的会话编号（本轮每次重新进入原野也会更新），帧号在会话内严格递增。 |
| inField | 非原野时 visible 为空，仍可携带库存。 |
| visible | 屏幕内的个体，包括 species、label、可空 level 和坐标 x、y。左上角为 (0,0)，右下角为 (1,1)。相同物种可出现多次。 |
| inventory | 每物种一行。record 取 unknown、unseen、seen、recruited，owned 为总持有数或 null。缺行等同未知，不能当零。支持当前区域之外的物种。 |

## 提供端接入

1. 正式版宿主创建 [RetailBridge](src/retail_bridge.hpp)，调用 start(构建号, 会话编号)。构建号由宿主提供。只接受 26482399，未知版本先停用并重新做兼容性验证。内部 [Channel](src/channel.hpp) 管理会话，消费者只取得 Reader。
2. 通过 [适配器](src/flat_source.hpp) 提交同帧的相机、视口、原野个体。Input.valid 分别指明物种的图鉴和数量查询是否成功。上游帧只有数值，不能单凭默认值推断查询成功。没有可靠标志就保留未知。Input.extra 可带上同一时刻对画面外物种的查询结果，优先于个体附带值。
3. 在同一提供端线程调用 frame(meta, camera, actors)，来源选择 Origin::steam，使用同一帧的相机和个体。切换场景时提交 inField=false。断开时调用 stop()，重新连接时使用更大的会话编号。上游没有返回成功标志时应保持未知。不要将测试值作为真实数据发送。
4. 仅在内部宿主已包含原版 overlay.h 时定义 DQM4_HOST_TYPES。默认构建使用提取出的类型。参考 [上游固定提交](https://github.com/Unnamed-User-01/DQM4-FlatWorld-Overlay/tree/cfd4ae00b140b4892d5d4039313e441e24868509)，独立消费者仅用结构与投影函数。正式版提供端另由 provider/build.cmd 编译，采用上游原有进程内加载方式。

## 验证范围

运行 build.cmd 可编译并执行测试。如果 build/flat-reference/overlay.h 存在，还会用该头文件重新编译同一套 15 项接口测试。两套类型都通过，含 5000 次并发发布、远处库存、中文、真零和未知、切档、镜头及视口变化。另有 19 项模型及布局测试。远处库存用额外测试数据验证，实际运行时能否取得该数据仍需 QA 宿主确认。

已用两个独立消费进程同时读取回放源，验证原野、非原野、库存 1 → 2 → 1、断开后的清屏。独立通道测试覆盖错误版本、重复提供端、错误来源、损坏帧、过期帧和缺失计数。首次实机运行已读到原野数据，新版另用自动重置事件通知悬浮窗。外部消费者仍可独立使用 Reader。上游原版 Mod 不会自动调用这些接口。尚需验证真实的场景事件、相机时间一致性、查询成功标志、物种编号映射、库存覆盖与刷新延迟。接口预览只用于本地验证，面向玩家发布前需要另行确定公开字段、版本维护和分发许可。




## 04 物种名称映射

原有 v1 快照中的 species 仍为游戏内部编号。include/dqm4/catalog.hpp 的 CatalogNames::read() 可读取本地只读名称表，数组下标对应游戏物种，编码 UTF-8。旧模块和未就绪时可能没有名称。不要将资料编号直接当成游戏编号。

图鉴在助手端通过中文名称匹配。内部愿望文件将资料编号加 10000 后保存，用以区分旧原野目标。这个偏移仅在客户端使用。偏好与优先目标保存在 build/route.ini。没有向提供端发送查询指令的接口。

## 05 客户端

--book 独立打开本地数据库，与原野显示端互斥。route.ini 首行为偏好和优先物种，随后每行是固定配方的客户端物种编号与从零开始的配方序号。更换资料表并调整配方顺序时，需重新核对固定选择。提供端和 IPC 沿用第四版。

## v15 可选容器数据流

见 [treasure.hpp](include/dqm4/treasure.hpp) 和 [模拟源](examples/feed.cpp)。v1 怪物帧布局不变。v16 随包游戏提供端已实现试验性采集，尚未核对实机结果。此接口供能获得授权场景数据的提供端使用，与第三方插件没有自动互通。

在提供端生命周期内保存一个 treasure::Source。每帧先调用 send(snapshot, floor, objects)，随后发布相同 session、sequence、origin 的主帧。floor 为非零楼层代号，切换楼层要更新主帧序号并发送新楼层全量快照，暂无物件时发送空数组。新会话不得复用上次会话号。所有数据以本帧为准，不累计。窗口坐标归一化至 0 到 1，id 是非零且帧内唯一的物件标识。距离以米表示，未知填 -1。上限为 128 个物件。通道忙时跳帧，旧数据不沿用。

只绘制 State::available。Reward::medal 需要场景数据确认。Reward::unknown 仅在启用待调查时显示，Reward::other 永不显示。非原野、主帧不匹配、无效坐标、重复编号和满 300 毫秒的旧帧全部忽略。缺帧不会记作已领取。对象的来源字段不构成可信身份，接口只用于本地显示。

## v16 实验性场景采集

[提供端](provider/scene.inc) 在原有原野物件发现阶段收集罐子、宝箱、接触拾取物和其他可调查物件，每个相机帧核对物件身份、世界、状态和坐标。接触拾取物使用独立的拾取状态。原始[奖励表](provider/placements.hpp)不可用时，按固定和随机分别读取游戏已加载的[运行时奖励表](provider/runtime_placements.hpp)，用地图编号和物件 ID 联合匹配。每帧每份索引至多处理 96 行，完整后才用于判断。[状态查询](provider/field_query.hpp) 需要特定程序头与查询入口一致，读取运行中的游戏状态，不打开存档文件。未确认的随机结果不能产生金星。

新增 Kind::pickup（6）和 Kind::searchable（7），只上报匹配到小徽章奖励或候选奖励的物件。旧版读取器会拒绝含新类型的整帧，请同时更新原野插件和悬浮窗。

本版游戏源的 floor 仅为当前会话内的场景代号，切换世界时变化，不能用来识别同一世界的不同楼层。id 只在当前快照内使用。状态变化直接从下一帧移除物件，不发送永久拾取事件。距离由镜头至标记投影点估算，截取 75 米内、高差 12 米内的候选。重复位置键有歧义时抑制标记。没有射线遮挡检测。

怪物数据和 3632 字节的 Frame 不变。可选的 Reader::read(snapshot, frame, &info) 读取紧随 Frame 的 Diagnostics。info.version 为 1 时，actors 为发现的容器数，layout 表示状态字段校验通过，usable 为当前世界附近状态可用且有位置键的物件数，fixed 和 random 是已建立索引的表项数量。它们与可见金星数不同。旧源或读取失败时诊断归零。不向客户端发送对象地址、位置键、存档内容或物品表。

开发验证先运行 provider/build.cmd，核对新模块的 SHA-256 并更新 provider/TestSession.ps1，再运行 build.cmd。tests/scene.hpp 用合成内存布局验证反射、奖励表和帧输出，不能证明游戏实际内存布局一致。

## 牧场同步与队伍位置

[牧场帧](include/dqm4/ranch_wire.hpp)沿用现有通道、结构大小和个体布局。原先预留的 32 位字段 `positions` 用低 16 位记录出战，高 16 位记录替补。各队按该队成员出现在帧中的次序，每只占 4 位，从低到高分别对应第 1 到 4 格。同一个编号占多格时设置多个位。位置为零表示未提供站位，不能根据个体编号或牧场列表顺序推断槽位。解码时即使物种尚未识别，也要先推进该队的读取位置。不同个体声明同一格的帧会被拒绝。

离线快照在原有 `UNITS` 后可附加 `SLOTS n` 和 n 行 `uid mask`。无此段的旧快照仍可读取。队伍保护单独写入当前档案的 `team-<存档标识>.txt`，不写进共享快照。已同步位置时按八格掩码生效，旧快照的临时选择按编号、物种和出战或替补分组核对。个体保留优先。代练文件可在原有目标行之后附加 `SPLITS1` 段，记录同一只怪的其余技能目标和最低等级。
