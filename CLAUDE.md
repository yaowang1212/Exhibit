# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Run

```powershell
# Generate project files
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" -projectfiles -project="E:\Project\UEProject\Exhibit\Exhibit.uproject" -game -engine

# Compile (from engine directory)
& "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" ExhibitDevelopment Win64 -Project="E:\Project\UEProject\Exhibit\Exhibit.uproject"

# Build and run from Editor
# Open Exhibit.uproject in UE 5.7 Editor, then Tools > Build (or Ctrl+Shift+F5)
```

## Project Architecture

UE 5.7 project for an interactive exhibit/museum experience. Uses `UGameInstanceSubsystem`-based architecture for modularity.

### Core Flow

```
GameInstance (UExhibitGameInstance)
  ├── GameFlowSubsystem         — State machine (None → MainMenu → Loading → Playing → Paused)
  ├── UIManagerSubsystem        — Centralized UI lifecycle (HUD, details, settings, menus, loading)
  ├── LevelTransitionSubsystem  — Async level loading with progress broadcast
  ├── AudioMusicSubsystem       — BGM playlist playback (volume, shuffle, track control)
  └── AudioSFXSubsystem         — SFX playback (footsteps, UI clicks, interactions)
```

### Key Patterns

- **State-driven flow**: `GameFlowSubsystem` is the single source of truth for game state. All systems subscribe to its `OnStateChanged` delegate.
- **UI managed by subsystem**: `UIManagerSubsystem` owns all widget creation/destruction, replacing the previous pattern where `PlayerController` handled UI directly.
- **Interaction via interface + component**: `InteractableInterface` (C++ interface) + `InteractComponent` (actor component with raycast). Callers use the interface, not concrete types.
- **Inspect system**: `InspectSystemComp` on PlayerController uses `SceneCapture2D` for rendering exhibit close-ups. Capture is only active when the detail UI is open (not every frame).
- **Enhanced Input**: Character uses `UInputMappingContext` / `UInputAction` for movement, look, and interaction.
- **Data-driven**: Item definitions stored as `UItemDefinitionDataAsset`, sound config as `USoundConfigDataAsset`.

### Data Flow: Interaction → Detail Display

1. `InteractComponent.TraceForInteractable()` — raycast per tick, caches target via weak pointer
2. Player presses Interact → `Character.Interact()` → `InteractComponent.TryInteract()` → calls `InteractableInterface::OnInteract`
3. Controller → `UIManagerSubsystem.ShowExhibitDetail()` + `InspectSystemComp.BeginInspect()` (activates SceneCapture2D)
4. ESC → `UIManagerSubsystem.HandleEscPressed()` (closes detail first, then settings, then exits)

### Source Structure

```
Source/Exhibit/
├── Public/
│   ├── Anim/
│   ├── AnimNotify/
│   ├── Core/Component/
│   ├── Data/
│   ├── ExhibitGameInstance/SubSystem/  — All 5 subsystems
│   ├── Interactables/
│   ├── Inventory/
│   └── UI/
│       ├── Exhibit/      — Detail + Name widgets
│       ├── HUD/
│       ├── Inventory/    — InventorySlot + InventoryWidget
│       ├── Loading/
│       ├── MainMenu/
│       └── Settings/     — Audio, Control, QuitPanel, Video settings
└── Private/  — mirrors Public/ structure
```

### Content Structure

```
Content/Exhibit/
  Animation/maaep/    — Character animation sets (Death, Pistol, Rifle, Unarmed)
  Audio/              — BGM + SFX (footstep sounds)
  Blueprints/         — Core/Input/Interactables/GameInstance/CameraShake
  Data/DataAsset/     — Data assets for items and sound configs
  UI/                 — Widget blueprints (MainMenu, HUD, Settings, etc.)
  Map/                — Level files
```

### Module Dependencies

`Exhibit.Build.cs`: Core, CoreUObject, Engine, InputCore, EnhancedInput, Slate, SlateCore, UMG, Kismet, AnimGraphRuntime, ApplicationCore.
## User Preferences

请始终使用简体中文与我交流。

执行任何命令前，请先说明：
- 命令作用
- 是否会修改文件
- 是否存在风险

代码修改要求：
- 优先使用 C++
- 优先遵循 Unreal Engine 官方开发规范
- 优先解释设计思路
- 修改代码时说明原因

项目背景：
- Unreal Engine 5.7
- 交互式展馆/博物馆项目
- 使用 UGameInstanceSubsystem 架构
- UIManagerSubsystem 负责 UI 生命周期管理
- GameFlowSubsystem 负责状态流转

回答风格：
- 中文
- 详细解释
- 注重架构设计
- 指出潜在问题和优化建议