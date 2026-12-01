# Exhibit · UE 5.7 交互式展馆

> 一个基于 **Unreal Engine 5.7 + C++** 的交互式展馆 / 博物馆体验原型。
> 第一人称漫游 · 展品交互与近距检视 · 背包收集 · 线索与存档 · 音乐与音效系统。

![Engine](https://img.shields.io/badge/Unreal%20Engine-5.7-0E1128?logo=unrealengine&logoColor=white)
![Language](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?logo=windows&logoColor=white)
![Status](https://img.shields.io/badge/Status-WIP-orange)

---

## 目录

- [项目简介](#项目简介)
- [功能特性](#功能特性)
- [环境要求](#环境要求)
- [快速开始](#快速开始)
- [项目架构](#项目架构)
- [目录结构](#目录结构)
- [关键设计说明](#关键设计说明)
- [版本历史](#版本历史)
- [已知问题](#已知问题)
- [参与贡献](#参与贡献)
- [许可](#许可)

---

## 项目简介

**Exhibit** 是一个单机第一人称的展馆体验原型。玩家在展馆场景中自由行走，靠近展品时按交互键即可调出展品详情面板，并通过 `SceneCapture2D` 实时渲染的近景视图观察展品细节；部分展品可拾取进入背包，与线索系统、存档系统联动。

项目刻意做成 **C++ 为主、蓝图只做配置与美术装配** 的形态：所有玩法流程、UI 生命周期、音频调度都由 C++ 子系统驱动，蓝图侧只负责挂载资源与调参。这样做的目的是把「状态」收敛到少数几个权威对象上，避免蓝图之间互相拉扯导致的状态不一致。

> 当前处于 **v0.8.x 开发中** 阶段，功能已能跑通完整流程，但仍有架构层面的待办项，详见 [Docs/ArchitectureReview.md](Docs/ArchitectureReview.md)。

## 功能特性

| 模块 | 说明 |
|---|---|
| **游戏流程** | `GameFlowSubsystem` 状态机：主菜单 → 加载 → 游戏 → 暂停，全流程单一数据源 |
| **UI 管理** | `UIManagerSubsystem` 以**栈**管理所有 Widget（Push/Pop、`OnWidgetBeforePop` 钩子），集中处理 ESC 层级回退 |
| **关卡流转** | `LevelTransitionSubsystem` 异步加载 + 进度广播，配合 Loading 界面 |
| **交互系统** | `InteractableInterface`（接口）+ `InteractComponent`（射线检测组件），调用方只依赖接口 |
| **展品检视** | `InspectSystemComp` 用 `SceneCapture2D` 渲染近景，**仅在详情 UI 打开时激活**，不做每帧常驻 |
| **背包系统** | `InventoryComp` + `UI_InventoryWidget`，可拾取物品 `PickableItem` |
| **数据驱动** | `UItemDefinitionDataAsset` / `USoundConfigDataAsset` / `UClueDataAsset` + 数据表 `DT_DefaultItemTable` |
| **音频** | `AudioMusicSubsystem`（BGM 播放列表、音量、随机播放、随场景切换）与 `AudioSFXSubsystem`（`AnimNotify_Footstep` 驱动的脚步音） |
| **存档** | `SaveGameSubsystem` + `UExhibitSaveGame`（骨架已通） |
| **输入** | Enhanced Input（`UInputMappingContext` / `UInputAction`） |
| **设置持久化** | `UExhibitGameUserSettings` 自定义音频 / 画面设置持久化 |

## 环境要求

| 项 | 版本 |
|---|---|
| Unreal Engine | **5.7** |
| Visual Studio | 2022（含「使用 C++ 的游戏开发」工作负载） |
| Windows SDK | 10.0.22621 |
| 平台 | Windows 64-bit |

仓库自带 [.vsconfig](.vsconfig)，用 VS Installer 的「导入配置」可以直接装齐所需组件。

## 快速开始

### 1. 获取源码

```bash
git clone https://github.com/yaowang1212/Exhibit.git
cd Exhibit
```

> **注意**：仓库使用 Git LFS 管理 `.uasset` / `.umap` 等二进制资产，克隆前请先执行 `git lfs install`。若克隆后资产显示为几行文本（LFS 指针），执行 `git lfs pull` 拉取实际内容。

### 2. 生成工程文件

**方式 A（推荐）**：右键 `Exhibit.uproject` → **Generate Visual Studio project files**。

**方式 B**：命令行（把路径换成你自己的引擎安装目录）

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" ^
    -projectfiles -project="<你的路径>\Exhibit\Exhibit.uproject" -game -engine
```

### 3. 编译

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" ^
    ExhibitEditor Win64 Development -Project="<你的路径>\Exhibit\Exhibit.uproject"
```

也可以打开 `Exhibit.sln`，以 **Development Editor / Win64** 编译 `Exhibit` 项目。

### 4. 运行

双击 `Exhibit.uproject` 打开编辑器，默认启动地图为 `/Game/Exhibit/Map/L_PersistentLevel`，直接 **Play** 即可。

| 操作 | 默认按键 |
|---|---|
| 移动 / 视角 | `W A S D` / 鼠标 |
| 交互 | `E` |
| 背包 | `Tab` |
| 返回 / 关闭 UI | `Esc` |

> 具体按键绑定以 `Content/Exhibit/Blueprints/Input/` 下的输入资源为准。

## 项目架构

### 全局结构

```text
UExhibitGameInstance
 ├── UGameFlowSubsystem         状态机（MainMenu → Loading → Playing → Paused）
 ├── UUIManagerSubsystem        Widget 栈管理、ESC 层级回退
 ├── ULevelTransitionSubsystem  异步关卡加载 + 进度广播
 ├── UAudioMusicSubsystem       BGM 播放列表 / 音量 / 随机播放
 ├── UAudioSFXSubsystem         音效播放（脚步、UI、交互）
 └── USaveGameSubsystem         存档读写
```

```mermaid
flowchart TD
    GI[UExhibitGameInstance] --> GF[GameFlowSubsystem]
    GI --> UI[UIManagerSubsystem]
    GI --> LT[LevelTransitionSubsystem]
    GI --> AM[AudioMusicSubsystem]
    GI --> AS[AudioSFXSubsystem]
    GI --> SG[SaveGameSubsystem]

    PC[ExhibitPlayerController] --> UI
    PC --> INSP[InspectSystemComp]
    CH[ExhibitCharacter] --> IC[InteractComponent]
    IC -->|raycast + interface| IA[InteractableActorBase / PickableItem]
    IC -->|OnInteract| PC
    PC -->|ShowExhibitDetail| UI
    UI -->|打开详情| INSP
    INSP -->|SceneCapture2D| RT[RenderTarget]
    RT --> DW[UI_ExhibitDetailWidget]
```

### 交互 → 详情展示 数据流

1. `InteractComponent::TraceForInteractable()` —— 每帧射线检测，用弱指针缓存当前可交互目标
2. 玩家按键 → `ExhibitCharacter::Interact()` → `InteractComponent::TryInteract()` → `IInteractableInterface::OnInteract`
3. 控制器 → `UIManagerSubsystem::ShowExhibitDetail()` + `InspectSystemComp::BeginInspect()`（激活 SceneCapture2D）
4. `Esc` → `UIManagerSubsystem::HandleEscPressed()`：先关详情 → 再关设置 → 最后才退到菜单

### 子系统职责表

| 子系统 | 职责 | 对外接口 |
|---|---|---|
| `GameFlowSubsystem` | 游戏状态唯一真相源，广播 `OnStateChanged` | 状态查询 / 切换 |
| `UIManagerSubsystem` | Widget 创建销毁、栈式层级、ESC 路由 | Push / Pop 系列 |
| `LevelTransitionSubsystem` | 异步加载、进度广播 | 加载请求 / 进度委托 |
| `AudioMusicSubsystem` | BGM 曲目、音量、随场景切换 | 播放控制 |
| `AudioSFXSubsystem` | 一次性音效 | `PlaySFX` |
| `SaveGameSubsystem` | 存档槽读写 | Save / Load / Delete |

## 目录结构

```text
Exhibit/
├── Config/                     DefaultEngine / DefaultGame / DefaultInput / DefaultEditor
├── Content/Exhibit/
│   ├── Animation/maaep/        角色动画集（Unarmed / Pistol / Rifle / Death）
│   ├── Audio/                  BGM 与脚步音效
│   ├── Blueprints/             Core / Input / Interactables / GameInstance / CameraShake
│   ├── Data/DataAsset/         物品、音效、线索数据资产
│   ├── Map/                    L_PersistentLevel（默认）、L_Museum
│   └── UI/                     主菜单 / HUD / 设置 / 背包 / 加载 / 展品详情
├── Docs/                       架构评审与技术调研文档
├── Source/Exhibit/
│   ├── Public/ 与 Private/（目录镜像）
│   │   ├── Anim/ AnimNotify/               动画实例、脚步通知
│   │   ├── Core/ Core/Component/           Character / Controller / GameMode / InspectSystemComp
│   │   ├── Data/                           DataAsset 与 DataTable 结构
│   │   ├── ExhibitGameInstance/SubSystem/  6 个 GameInstance 子系统
│   │   ├── Interactables/                  接口、交互组件、可拾取物
│   │   ├── Inventory/                      背包组件
│   │   ├── SaveGame/                       存档对象与子系统
│   │   └── UI/                             HUD / Exhibit / Inventory / Loading / MainMenu / Settings
│   ├── Exhibit.Build.cs
│   ├── Exhibit.Target.cs
│   └── ExhibitEditor.Target.cs
├── Exhibit.uproject
└── .vsconfig
```

### 模块依赖

公开依赖：`Core` · `CoreUObject` · `Engine` · `InputCore` · `EnhancedInput` · `Slate` · `SlateCore` · `UMG` · `Kismet`
私有依赖：`AnimGraphRuntime` · `ApplicationCore`

## 关键设计说明

### 为什么全部收敛到 `UGameInstanceSubsystem`

子系统由引擎托管，生命周期跨越关卡切换，且可以被任意对象通过 `GetGameInstance()->GetSubsystem<T>()` 获取，不需要再传指针、也不需要自己写单例。

**收益**：玩家控制器被销毁重建时，音乐不会断、流程状态不会丢、UI 栈不会失效。早期版本把 UI 权限直接放在 `PlayerController` 里，关卡一切换就全丢，这也是 v0.5 重构的直接原因。

**代价**：子系统之间如果互相持有引用，容易形成环。目前通过「方向单一」来规避——`GameFlowSubsystem` 不引用 UI，UI 单向订阅 `GameFlowSubsystem` 的委托。

### 为什么 UI 用栈而不是一堆 bool 标志

早期用 `bDetailOpen / bSettingsOpen / bPaused` 这类标志，ESC 的处理逻辑很快就退化成嵌套 if。改成栈之后，「当前最上层是谁」变成一次 `Top()` 查询，ESC 只需弹栈；`OnWidgetBeforePop` 让 Widget 在出栈前有机会做清理（例如停止 SceneCapture）。

### 为什么交互用「接口 + 组件」而不是 Cast

`InteractComponent` 只认 `IInteractableInterface`，不认具体类型。新增一类可交互物时，只要实现接口即可，射线检测和准星提示的代码一行都不用改。

### 为什么 SceneCapture 不是每帧跑

`SceneCapture2D` 每帧渲染相当于多渲染一整个视角，而玩家绝大多数时间并不在看详情面板。因此在 `BeginInspect` 时才激活、`EndInspect` 时关闭（`bCaptureEveryFrame = false` + 手动 `CaptureScene()`）。

## 版本历史

> 完整变更记录见 [CHANGELOG.md](CHANGELOG.md)。仓库已按版本打好 Git 标签（`v0.1` ~ `v0.8.3`），可在 GitHub 的 **Tags / Releases** 页面按版本切换浏览。
>
> 后续新版本可运行 `scripts\create-releases.ps1` 一键批量创建 GitHub Release（正文自动从 CHANGELOG 抽取）。

| 版本 | 内容 |
|---|---|
| v0.5 | 引入子系统架构，UI 权限从 `PlayerController` 迁移到 `UIManagerSubsystem` |
| v0.6 | 修复完整游戏流程的多个 bug，优化加载体验 |
| v0.7 | 展品预览轨道相机、音乐随场景切换、加载进度与视频设置 |
| v0.7.1 | 修复 UI 多处空指针崩溃隐患 |
| v0.8 | 背包系统与可拾取物品，优化 ESC 关闭逻辑 |
| v0.8.1 | 源码目录结构重构，修复拼写与弃用 API |
| v0.8.2 | UI 管理器重构为栈架构，新增 `OnWidgetBeforePop` 委托 |
| v0.8.3 | 存档系统骨架、自定义游戏设置持久化、音量管理重构 |

## 已知问题

详见 [Docs/ArchitectureReview.md](Docs/ArchitectureReview.md)（全量阅读 76 个 C++ 文件后的评审报告，共 69 条结论：P0 × 5 / P1 × 35 / P2 × 29）。

主要方向：

- **分层**：`Actor → Controller → Component → UIManager` 调用链偏长，部分 Widget 会反向驱动流程
- **生命周期**：子系统初始化顺序与委托解绑仍需加强
- **资源**：`Content` 下为二进制资产，已用 Git LFS 管理（`.gitattributes`）；历史对象仍为普通 blob，仓库体积不会因此缩小
- **测试**：目前尚无自动化测试与 CI

## 参与贡献

1. Fork 本仓库并新建分支：`git checkout -b feature/your-feature`
2. 遵循 **Epic C++ Coding Standard**，新增玩法逻辑优先写 C++，蓝图只做配置
3. 提交前确认能在 Editor 中编译通过，且关键流程（主菜单 → 加载 → 交互 → 背包 → 退出）可走通
4. 提交信息建议使用 `vX.Y 简要说明` 或 Conventional Commits 风格
5. 发起 Pull Request 并说明改动动机

## 许可

本仓库暂未附加开源许可证。如需公开复用，请先补充 `LICENSE` 文件。

---

<sub>Built with Unreal Engine 5.7 · 文档随代码同步更新</sub>
