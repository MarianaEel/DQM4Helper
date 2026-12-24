# DQM4 原野手记

[![Windows 构建与测试](https://github.com/MarianaEel/DQM4Helper/actions/workflows/windows.yml/badge.svg?branch=main)](https://github.com/MarianaEel/DQM4Helper/actions/workflows/windows.yml) · [下载 Windows x64 预览版](https://github.com/MarianaEel/DQM4Helper/releases) · [使用说明](原野测试说明.md) · [报告问题](https://github.com/MarianaEel/DQM4Helper/issues/new/choose)

DQM4 非官方中文助手。先选一只想配出的怪物，加入愿望清单，再从「路线」查看还缺哪些亲本。进入原野后，助手可高亮缺少的材料和未收集的怪物。**只查图鉴和配种，无需启动游戏或安装 Mod。**

## 第一次使用

1. 在 [Releases](https://github.com/MarianaEel/DQM4Helper/releases) 下载文件名以 `-win-x64.zip` 结尾的附件。GitHub 自动生成的 Source code 是源码，不包含可执行程序。
2. 完整解压到可写目录，保留 `build`、`data` 和 `provider`。双击 **原野手记.exe**。
3. 点「图鉴」，搜索「杀戮机器」，点「＋ 愿望」，打开「路线」查看材料。按 F10 关闭手记。
4. 需要游戏内提示时，先保存并完全退出游戏，再选「临时启动」。进入原野后按 **F10** 打开菜单，再按一次回到游戏。

| 想做什么 | 从这里开始 |
| --- | --- |
| 查怪物 | 图鉴收录 580 种怪物，支持中文名、编号、特性、地点和昼夜组合搜索 |
| 规划配种 | 愿望清单可设数量和优先目标，路线支持固定配方、四祖配种和亲本缺口 |
| 找材料 | 原野金色表示材料缺口或徽章机会，淡紫色表示未收集，薄荷绿表示愿望数量已满足 |
| 找小徽章与生命树 | 「小徽章」有 36 条线索。原野自动高亮未浇水的生命树之根与生命树之花（浇水后自动消失），容器金星代表识别到徽章，蓝色问号代表奖励未知 |
| 以后从 Steam 启动 | 在「插件管理」安装常驻 Mod，随后使用「连接游戏」或托盘自动连接 |

## 兼容性和数据

- **Windows x64，Steam 单机，游戏 1.0.1.0 / 构建 26482399。** 建议使用简体中文和无边框窗口。助手会查找本机 Steam 游戏库，也可用环境变量 `DQM4_STEAMAPPS` 指定包含 `appmanifest_3681610.acf` 的 steamapps 目录。
- **v0.16.0 为预发布版。** 容器识别、拾取后隐藏、楼层区分尚待实机核对。已加载的物件可能受视角、遮挡和相邻楼层影响。[查看实测步骤](小徽章调研.md)。
- 游戏内模式在 Win64 目录放置 `winhttp.dll`，使用游戏进程内的相机回调。存在冲突或崩溃风险。只用于单机，不写存档，不自动配种。遇到其他同名文件会拒绝覆盖。**更新、移动目录或换版本前，先在旧目录卸载常驻模块。**
- 愿望、路线、偏好和最近的牧场快照保存在本机 `build`，不同存档共用。库存未核实时显示未知。启动器与原野菜单会自动读取本机 Steam 库缓存中的游戏横幅和 Logo，未找到或图片损坏时回退到内置原创手绘横幅（`data/meadow.png`）与矢量图标。公开构建仅使用本地头像（可在 `data/portraits` 放入自己有权使用的 `<资料ID>.png`），不联网请求第三方 Wiki；从源码本地构建时默认也为「仅本地」，可在设置中手动开启按需从 GameWith 加载，或运行 `缓存全部头像.cmd` / 点击设置页「预缓存头像」提前缓存到本地 `build/wiki-icons`（需 Python 3 和支持 WebP 的 Pillow）。
- Windows 附件未签名。可在下载目录用 PowerShell 执行 `Get-FileHash .\DQM4Helper-v0.16.0-win-x64.zip -Algorithm SHA256`，与同名 `.sha256` 文件比对。

## 构建与发布

安装 Git、Python 3.10+ 和 Visual Studio 2022 桌面 C++ 工作负载。仓库使用 Git SHA-256 对象格式，请使用支持该格式的新版 Git。运行以下命令可编译桌面版并运行离线测试。

```powershell
git clone https://github.com/MarianaEel/DQM4Helper.git
cd DQM4Helper
.\build.cmd
```

要生成包含原野插件的完整包，在**没有本机图片的全新检出**中运行以下命令。构建会使用 [Flat World 的固定提交](https://github.com/Unnamed-User-01/DQM4-FlatWorld-Overlay/tree/cfd4ae00b140b4892d5d4039313e441e24868509)。

```powershell
git clone https://github.com/Unnamed-User-01/DQM4-FlatWorld-Overlay.git build/flat-reference
git -C build/flat-reference checkout --detach cfd4ae00b140b4892d5d4039313e441e24868509
$env:DQM4_PUBLIC_BUILD='1'
.\provider\build.cmd
.\build.cmd
.\tests\Artwork.ps1
python tools/package.py v0.16.0
```

使用 `dist` 下的 ZIP 测试。打包脚本会把本次 DLL 的校验值写入包内的启动脚本，在临时目录验证安装、修复和卸载。它不会改写源码中的校验值。游戏图片、Wiki 缓存、日志、个人配置和存档不进入发布包。

[GitHub Actions](https://github.com/MarianaEel/DQM4Helper/actions/workflows/windows.yml) 在 main 推送、面向 main 的 PR 和手动运行时生成测试包。推送 `vX.Y.Z` 标签后，只有通过构建和测试的包才会发布。所有 `v0.*` 和带预发布后缀的版本标为 Pre-release。详见[维护说明](CONTRIBUTING.md)和[数据接口](API.md)。

## 许可与致谢

项目原创部分采用 [MIT + NO CLAUDE（MITNC-1.0）](LICENSE)，模板来自 [The Shop](https://github.com/the-shop/mitnc)。这是带使用限制的源码可用许可。第三方内容保留各自许可。

- Flat World 衍生部分遵循 [MIT](third_party/flat/LICENSE)。
- Tashi 社区资料和小徽章查询适配部分保留 [PolyForm Noncommercial 1.0.0](data/LICENSE.txt)。请先阅读[来源、适用范围与署名](data/SOURCES.md)，完整包按非商业用途提供。
- 本项目与游戏厂商无隶属关系。游戏、商标和图片的权利归原权利人。仓库及公开附件不包含 Steam 横幅、游戏 Logo 或 Wiki 头像，内置的 `data/meadow.png` 为原创手绘备用图。
