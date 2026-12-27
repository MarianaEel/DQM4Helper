# DQM4 原野手记 v0.22.0 本地测试版

[![Windows 构建与测试](https://github.com/MarianaEel/DQM4Helper/actions/workflows/windows.yml/badge.svg?branch=main)](https://github.com/MarianaEel/DQM4Helper/actions/workflows/windows.yml) · [下载最新版](https://github.com/MarianaEel/DQM4Helper/releases) · [详细说明](原野测试说明.md) · [反馈问题](https://github.com/MarianaEel/DQM4Helper/issues/new/choose)

《勇者斗恶龙 怪物仙境 4》中文配种与原野助手。不开游戏也能当离线图鉴和配种规划器用；进游戏后能在原野直接高亮你要找的怪、小徽章和生命树根/花。

![原野手记启动器](docs/launcher.png)

开发进度和验收标准见 [通往 1.0 的路线图](docs/ROADMAP.md)。

## 功能一览

- **中文图鉴**：580 种怪物，名字下方显示固有技能。点「技能详情」查看每一招需要多少 SP、技能如何进化，以及可能获得的随机技能，支持按名字、编号、技能、特性、地点、昼夜组合搜索。
- **技能图鉴**：查询 318 项技能的招式、进化条件和获取方式。不知道招式名时，可以直接搜「全体回血」「群奶」，或在筛选里选「回血」和「全体」。结果列出招式、所需 SP 和 MP 消耗，还可以按技能来源、愿望单或当前怪物的配招缩小范围。点击技能名锁定详情。鼠标移到招式名或 SP 上可查看作用对象、MP 消耗和具体效果。
- **配招和技能树**：在「技能」页把想学的技能加入愿望单，也可以为每只目标怪物挑选最多 3 项技能。在「路线」页展开前置，优先推荐已有素材，再考虑原野地点和阶级。
- **配种与继承**　路线会给多个目标分配亲代和技能素材，排除主力和保留个体。个体已掌握高阶技能时跳过低阶步骤。点「看技能树」可查哪些素材已确认、哪些还要核对、还缺几份。
- **比较与进度**　在「路线」比较四种方案的步数和缺口。点「培养进度」核对每只目标的配招，直接跳到待补技能。在「技能」按获取难度排序，查看各技能单独需要的素材和合成步数。
- **我的牧场**：离线打开「我的牧场」，游戏内按 F10 进入「附近 → 牧场」。连接游戏后自动识别当前存档，识别中断时暂停同步与快照写入。识别成功后实时同步牧场全部个体的队伍位置、等级、尺寸、加值、已学技能与已投入 SP，并落盘供离线规划使用；支持按物种或单只个体设置「保留」，排除在亲代用料之外。离线也可切换本地档案（档案 1–3）手动确认个体。
- **原野显示**　按 **F10 → 附近 → 原野** 切换模式。智能精简默认隐藏普通怪物和已满足目标，同种只标一只。按住 **F8** 临时展开，松开恢复。打开 **设置 → 分类设置**，可分别调整怪物、树根、花、容器和清单的大小、内容与透明度。
- **小徽章 & 生命树**：内置 36 条小徽章线索；原野实时标记未浇水的**生命树之根（青绿）**和**生命树之花（樱粉）**（浇水后自动消失），以及可调查的徽章容器。
- **地面曲率调节**：在 F10「设置」里可通过滑块自由调整原野地面弯曲程度（0% 平坦 ~ 默认），拖动实时生效、无需重启游戏。

| 原野怪物高亮与常驻愿望清单 | 小徽章容器与生命树根/花标记 |
| :---: | :---: |
| ![原野怪物高亮预览](docs/field-ui.png) | ![原野探索标记预览](docs/containers.png) |

## 怎么用

1. 去 [Releases](https://github.com/MarianaEel/DQM4Helper/releases) 下载 `DQM4Helper-xxx-win-x64.zip`，完整解压到一个普通文件夹。
2. 双击 **原野手记.exe**。
   - 只查资料时，直接点「怪物图鉴」「技能图鉴」「愿望单」「配种路线」「我的牧场」或「小徽章」。已打开的手记窗口会切到对应页面。
   - 想在游戏里看提示，先保存并退出游戏。点「临时启动」试用，或安装插件后点「启动游戏与助手」。游戏已从 Steam 启动时，首页会显示「连接游戏」。
   - 点右上角「设置」，可分别选择启动时最小化、关闭后留在托盘，或从 Steam 启动游戏时自动打开助手。前两项无需安装插件。第三项需要手记保持运行并已安装插件。
3. 进原野后按 **F10** 开关助手菜单。

## 用前须知

- **仅支持 Windows Steam 单机版**（1.0.1.0 / Build 26482399），建议游戏开**无边框窗口**。不改存档、不自动配种。曲率调节会改变本次游戏的地面显示。共斗奖励仅作资料提示，联机前请退出助手并卸载插件。
- **检查更新**：关闭游戏和离线窗口，进入「设置」后点「检查手记更新」。从 v0.19.0 更新到后续版本时，助手会核对同版 SHA-256 和文件清单，替换或启动失败时尝试还原。首次从旧版本升级建议手动校验 ZIP，详见[升级说明](原野测试说明.md#升级和恢复)。
- **换版本或挪文件夹前**，记得先在旧目录的「设置」里点「卸载插件」（直接点「更新插件」也可自动替换旧版）。
- **图片与头像**：封面图会自动读取本机 Steam 缓存（没装 Steam 时显示内置手绘备用图）。下载包本身不含任何怪物头像；首次启动 **原野手记.exe** 时会询问是否将怪物头像下载缓存到你自己的电脑（内置实现，无需 Python），缓存完后离线与游戏内即可秒开，也可把自定义图片放进 `data/portraits/<ID>.png`。
- **当前为预览版**：小徽章容器识别和多层地图过滤还在持续核对中，遇到误报欢迎提 Issue。

## 从源码编译

需要 Git（支持 SHA-256 对象格式）、Python 3.10+ 和 Visual Studio 2022（C++ 桌面工作负载）：

```powershell
git clone https://github.com/MarianaEel/DQM4Helper.git
cd DQM4Helper
.\build.cmd
```

需要一并编译游戏插件 `winhttp.dll` 或打包发布版时，拉取 [Flat World 参考提交](https://github.com/Unnamed-User-01/DQM4-FlatWorld-Overlay/tree/cfd4ae00b140b4892d5d4039313e441e24868509) 到 `build/flat-reference` 后依次运行：

```powershell
$env:DQM4_PUBLIC_BUILD='1'
.\provider\build.cmd
.\build.cmd
.\tests\Artwork.ps1
.\tests\Updater.ps1
python tools/package.py v0.22.0
.\tests\Updater.ps1 -Package .\dist\DQM4Helper-v0.22.0-win-x64.zip
```

更多细节见 [CONTRIBUTING.md](CONTRIBUTING.md) 和 [API.md](API.md)。

## 许可与致谢

- 原创代码采用 [MIT + NO CLAUDE（MITNC-1.0）](LICENSE)。
- Flat World 衍生部分遵循 [MIT](third_party/flat/LICENSE)。
- 怪物资料与小徽章查询参考了 Tashi 社区项目，保留 [PolyForm Noncommercial 1.0.0](data/LICENSE.txt)（详见 [data/SOURCES.md](data/SOURCES.md)，仅限非商业使用）。
- 技能和持有者信息参考 [GameWith 中文技能表](https://gamewith.ai/dragon-quest-monsters-the-withered-world/zh-hans/talents)。牧场数量只表示有该物种，请在配种前核对个体技能与 SP。
- 本项目与游戏官方无任何关联，游戏商标及素材权利归原权利人所有。
