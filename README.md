# DQM4 原野手记

[![Windows 构建与测试](https://github.com/MarianaEel/DQM4Helper/actions/workflows/windows.yml/badge.svg?branch=main)](https://github.com/MarianaEel/DQM4Helper/actions/workflows/windows.yml) · [下载最新版](https://github.com/MarianaEel/DQM4Helper/releases) · [详细说明](原野测试说明.md) · [反馈问题](https://github.com/MarianaEel/DQM4Helper/issues/new/choose)

《勇者斗恶龙 怪物仙境 4》中文配种与原野助手。不开游戏也能当离线图鉴和配种规划器用；进游戏后能在原野直接高亮你要找的怪、小徽章和生命树根/花。

![原野手记启动器](docs/launcher.png)

## 功能一览

- **中文图鉴**：580 种怪物，支持按名字、编号、特性、地点、昼夜组合搜索。
- **愿望单 & 配种路线**：把想合的怪加进愿望单，自动算亲本缺口、固定配方和四祖路线。
- **原野高亮**：进游戏按 **F10** 打开菜单。原野上直接标出**缺的材料（金）**、**未收集的怪（紫）**、**已够数量（绿）**，省得反复切图鉴。
- **小徽章 & 生命树**：内置 36 条小徽章线索；原野实时标记未浇水的**生命树之根（青绿）**和**生命树之花（樱粉）**（浇水后自动消失），以及可调查的徽章容器。
- **地面曲率调节**：在 F10「设置」里可通过滑块自由调整原野地面弯曲程度（0% 平坦 ~ 默认），拖动实时生效、无需重启游戏。

| 原野怪物高亮与常驻愿望清单 | 小徽章容器与生命树根/花标记 |
| :---: | :---: |
| ![原野怪物高亮预览](docs/field-ui.png) | ![原野探索标记预览](docs/containers.png) |

## 怎么用

1. 去 [Releases](https://github.com/MarianaEel/DQM4Helper/releases) 下载 `DQM4Helper-xxx-win-x64.zip`，完整解压到一个普通文件夹。
2. 双击 **原野手记.exe**。
   - **只查图鉴/配种**：直接点下面几个入口就行，不用开游戏也不用装 Mod。
   - **游戏内原野高亮**：先保存并退出游戏，点「临时启动」试用；习惯了可以在「插件管理」点「安装插件」，以后直接从 Steam 启动游戏再点「连接游戏」或开启自动连接。
3. 进原野后按 **F10** 开关助手菜单。

## 用前须知

- **仅支持 Windows Steam 单机版**（1.0.1.0 / Build 26482399），建议游戏开**无边框窗口**。只读数据，不改存档、不自动配种。
- **换版本或挪文件夹前**，记得先在旧目录的「插件管理」里点「卸载插件」（直接点「更新插件」也可自动替换旧版）。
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
python tools/package.py v0.16.0
```

更多细节见 [CONTRIBUTING.md](CONTRIBUTING.md) 和 [API.md](API.md)。

## 许可与致谢

- 原创代码采用 [MIT + NO CLAUDE（MITNC-1.0）](LICENSE)。
- Flat World 衍生部分遵循 [MIT](third_party/flat/LICENSE)。
- 怪物资料与小徽章查询参考了 Tashi 社区项目，保留 [PolyForm Noncommercial 1.0.0](data/LICENSE.txt)（详见 [data/SOURCES.md](data/SOURCES.md)，仅限非商业使用）。
- 本项目与游戏官方无任何关联，游戏商标及素材权利归原权利人所有。
