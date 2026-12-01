# Exhibit（UE 5.7）C++ 架构评审报告

> 评审对象：`E:\Project\UEProject\Exhibit`（UE 5.7 交互式展馆项目）
> 评审范围：`Source/Exhibit` 下全部 76 个文件（75 个 `.h/.cpp` + `Exhibit.Build.cs`，合计 **4906 行**），逐文件通读，未抽样。
> 评审方式：全量阅读 + 交叉 `grep` 验证（引用次数、委托绑定/解绑、初始化顺序、资源同步加载点、Config 配置）。
> 对照依据：UE 5.7 官方编程规范（Epic C++ Coding Standard）、Game Framework 生命周期、UMG/Enhanced Input/AssetManager 官方用法。
> 报告日期：2026-11-09
>
> 说明：任务描述为「78 个 .h/.cpp」，实际磁盘上的 C++ 文件为 75 个 `.h/.cpp` + 1 个 `Build.cs`（共 76 个，4906 行），本报告已全部覆盖，无遗漏。

---

## 0. 结论摘要

### 0.1 问题统计

| 严重级别 | 数量 | 含义 |
|---|---|---|
| **P0（本周必修 / 阻塞发布）** | **5** | 发布构建失败、玩家失控、核心玩法/数据缺失 |
| **P1（下个迭代）** | **35** | 结构性风险：分层、生命周期、性能、可扩展性缺口 |
| **P2（可延后）** | **29** | 规范、可维护性、体验增强 |
| 合计 | **69** | 全文共 69 条结论，均含「现象 / 为什么 / 怎么改」 |

按章节分布：

| 章节 | P0 | P1 | P2 | 小计 |
|---|---|---|---|---|
| 1 分层与职责边界 | 0 | 8 | 4 | 12 |
| 2 生命周期与初始化顺序 | 2 | 5 | 3 | 10 |
| 3 内存 / GC / 悬垂风险 | 0 | 5 | 5 | 10 |
| 4 性能 | 0 | 6 | 4 | 10 |
| 5 架构缺口 | 2 | 5 | 5 | 12 |
| 6 UE 规范与构建偏差 | 1 | 6 | 8 | 15 |
| **合计** | **5** | **35** | **29** | **69** |

### 0.2 分项评分（10 分制）

| 维度 | 分数 | 一句话结论 |
|---|---|---|
| 分层与职责边界 | 5 / 10 | Subsystem 拆分方向正确，但「Actor→Controller→Component→UIManager」链条过长，Widget 反向驱动流程 |
| 生命周期与初始化 | 4 / 10 | 启动时序靠日志调试和「重复广播」补丁维持，Loading 无失败出口 |
| 内存 / GC / 悬垂 | 6 / 10 | 弱指针意识不错，但 Widget 永久缓存、每实例复制 DataAsset、流式关卡 Actor 强引用是隐患 |
| 性能 | 5 / 10 | 每帧射线、每帧 SceneCapture、每展品一个 WidgetComponent、9 处同步加载 |
| 可扩展性 | 4 / 10 | 无展品注册表、无线索运行时、无事件总线、无存档数据模型 |
| UE 规范一致性 | 5 / 10 | 存在 Shipping 编译失败、缺显式 include、裸指针/缺 UPROPERTY 等硬伤 |

**总评：架构方向（GameInstanceSubsystem + 状态机 + 数据资产）是对的，但「运行链路」是通的、「数据链路」是断的。**  
当前项目能跑通「主菜单 → 加载 → 进入展馆 → 看展品 → 拾取」，但一旦要接「存档 / 线索 / 收集度 / 多关卡」，现有代码没有可复用的数据契约，会推倒重来。建议本周先止血（构建、软锁、启动竞态、输入穿透），下个迭代补齐「ID 契约 + 展品注册表 + 存档 + 线索」四件事，再谈性能与体验。

### 0.3 最重要的 10 条结论

1. **P0｜发布构建直接编译失败**：`PostEditChangeProperty` 的实现没有包在 `#if WITH_EDITOR` 里（`InteractableActorBase.cpp:78`，声明在 `InteractableActorBase.h:55-57` 才被 `WITH_EDITOR` 保护），Game/Shipping 目标会报「不是成员」。
2. **P0｜详情 UI 创建失败会软锁玩家**：`BeginInspect` 先置 `bIsInspecting = true`、再 `DisableMovement()`，最后才 `PushUI`；一旦 Widget 类未注入 / PC 为空，UI 不会出现，而交互键走「已打开就关闭」分支、`EndInspect` 永远不执行，玩家永久不能移动（`InspectSystemComp.cpp:32-62`、`InteractComponent.cpp:54-65`）。`ToggleInventory` 存在同一个模式（`ExhibitPlayerController.cpp:86-109`）。
3. **P0｜启动时序没有顺序保证**：Widget 类在 `GameInstance::OnStart()` 注入（`ExhibitGameInstance.cpp:72-86`），流程却由 `GameMode::BeginPlay()` 驱动（`ExhibitGameMode.cpp:27-40`）；一旦 BeginPlay 先到，`MainMenuWidgetClass` 为空，`GetOrCreateWidget` 静默返回 `nullptr`，主菜单不出现、ESC 也无效。代码里 `SwitchState(FlowSys->GetCurrentState())` 的「重放广播」正是这个时序问题的补丁。
4. **P0｜存档系统是空壳**：`USaveGameSubsystem` 四个接口全部返回空实现（`SaveGameSubsystem.cpp:11-27`），`UExhibitSaveGame` 只有 `SaveVersion + SaveSlotName`（`ExhibitSaveGame.h:13-17`）；且背包存的是「每个展品 Actor 自己 NewObject 出来的 DataAsset 副本」，没有稳定 ID，无法序列化。
5. **P0｜线索系统零接入**：`ClueDataAsset.h / ClueData.h / FClueCombinationResult` 在整个 `Source` 中没有任何使用点（grep 仅命中自身定义），数据设计完了但没有运行时、没有发现入口、没有组合入口。
6. **P1｜输入穿透**：`UIContext` 在 PC BeginPlay 时以优先级 10 永久加入（`ExhibitPlayerController.cpp:29-35`），从不移除；打开设置界面时没有任何 `SetIgnoreMoveInput/SetIgnoreLookInput`，玩家在设置面板后面还能 WASD 走动、鼠标转视角（`UIManagerSubsystem.cpp:188-205` 只切了鼠标显示）。
7. **P1｜每帧射线 + 每帧 SceneCapture**：`UInteractComponent` 每帧 `LineTraceSingleByChannel`，无 `TickInterval`、无 `bTraceComplex=false`、无状态门控（`InteractComponent.cpp:45-98`）；`UInspectSystemComp` 在详情打开期间 `bCaptureEveryFrame=true`（`InspectSystemComp.cpp:168-170`），而画面只在鼠标拖拽/滚轮时变化。
8. **P1｜每展品一个 WidgetComponent + 每实例 DataAsset 复制**：`AInteractableActorBase` 构造里给每个展品建 `UWidgetComponent`（`InteractableActorBase.cpp:31-45`），`Initialize()` 里 `CreateItemCopy(this)`（`InteractableActorBase.cpp:136`）；展品数量一上百，Slate 绘制、GC 压力、内存与关卡序列化体积会线性上升。
9. **P1｜音量滑条每帧写盘**：滑条 `OnValueChanged` → `AudioMusicSubsystem::SetVolume` → `UExhibitGameUserSettings::ApplyAndSave()`（`AudioMusicSubsystem.cpp:152-160` → `ExhibitGameUserSettings.cpp:29-33`），拖动一次滑条会触发几十次 ini 写入。
10. **P1｜Build.cs 依赖治理**：`Kismet` 在 UE 里是**编辑器模块**（`Engine/Source/Editor/Kismet`），却被加进 Runtime 模块的 `PublicDependencyModuleNames`（`Exhibit.Build.cs:11`），编辑器目标能过、Game/Shipping 目标是打包失败的高危点。

---

## 1. 分层与职责边界

### [P1] 1.1 交互链五段硬耦合：Actor → PlayerController → InspectComp → UIManager

**现象**（`AInteractableActorBase::OnInteract_Implementation`，`Source/Exhibit/Private/Interactables/InteractableActorBase.cpp:179-197`）：

```cpp
if (AExhibitPlayerController* PC = Cast<AExhibitPlayerController>(
        UGameplayStatics::GetPlayerController(GetWorld(), 0)))
{
    PC->ShowExhibitDetail(ReferenceItem, this);   // 展品 Actor 直接找第 0 号 PC
}
```

```cpp
// ExhibitPlayerController.cpp:38-41
void AExhibitPlayerController::ShowExhibitDetail(UItemDefinitionDataAsset* InData, AInteractableActorBase* Target)
{
    if (InspectComp) InspectComp->BeginInspect(Target);   // InData 参数未使用
}
```

再到 `InspectSystemComp.cpp:47-61` 里 `UGameplayStatics::GetGameInstance` → `GetSubsystem<UUIManagerSubsystem>()` → `PushUI`。

**为什么是问题**
- 一个「展品被交互」的事实，被拆成 4 处 `GetPlayerController(World, 0)` / `GetGameInstance` 的全局查找，任一环节为空都静默失败（见 2.2 的软锁）。
- 展品 Actor 依赖控制器类型、控制器依赖检查组件、检查组件依赖 UI 子系统 —— 每一层都不可单测、不可替换。新增「拾取/开门/线索」交互时，每类都要复制一遍这条链。
- `ShowExhibitDetail` 的 `InData` 参数是死参数（实际数据仍从 `Target->ReferenceItem` 取），说明接口设计本身没想清楚「谁拥有展品数据」。

**怎么改**
把「交互动作」变成事件，由单一订阅者编排 UI / 音效 / 存档：

```cpp
// Source/Exhibit/Public/Interaction/ExhibitInteractionTypes.h
UENUM(BlueprintType)
enum class EInteractionKind : uint8 { Inspect, Pickup, Read, Use, Open };

USTRUCT(BlueprintType)
struct FExhibitInteractionContext
{
    GENERATED_BODY()
    UPROPERTY() TWeakObjectPtr<AActor> Instigator = nullptr;   // 角色
    UPROPERTY() TWeakObjectPtr<AActor> Target     = nullptr;   // 展品
    UPROPERTY() FName ExhibitId;
    UPROPERTY() EInteractionKind Kind = EInteractionKind::Inspect;
};

// UExhibitInteractionSubsystem（GameInstanceSubsystem，或 PlayerController 上的组件）
DECLARE_MULTICAST_DELEGATE_OneParam(FOnInteractionRequested, const FExhibitInteractionContext&);
FOnInteractionRequested OnInteractionRequested;      // Actor 只广播，不找 PC
void SubmitInteraction(const FExhibitInteractionContext& Ctx);   // 内部：查注册表 → 派发给 UI/音效/存档
```

`AInteractableActorBase::OnInteract_Implementation` 只保留：

```cpp
if (UExhibitInteractionSubsystem* Sys = UExhibitInteractionSubsystem::Get(this))
{
    Sys->SubmitInteraction({ Interactor, this, ExhibitId, InteractionKind });
}
```

UI、音效、线索、存档都订阅 `OnInteractionRequested`，展品 Actor 对它们零依赖。

---

### [P1] 1.2 InspectSystemComp 一个组件承担三种职责

**现象**（`Source/Exhibit/Private/Core/Component/InspectSystemComp.cpp`）：
- 渲染捕获：`StartCapture/StopCapture/EnsureCaptureActor/UpdateOrbitCamera`（122-241 行）；
- UI 创建：`BeginInspect` 里 `PushUI(ExhibitDetailWidgetClass)` + `OnWidgetBeforePop` 绑定（47-61 行）；
- 玩家控制：`DisableMovement/EnableMovement` + `PC->SetIgnoreLookInput`（38-45、70-77、100-120 行）。

**为什么是问题**
- 捕获相机、详情 UI、玩家输入三者的生命周期不同（相机跟随展品、UI 跟随栈、输入跟随模态），耦合后任何一方提前销毁都会让另外两方状态不一致（2.2 软锁即此）。
- 组件挂在 `PlayerController` 上，却直接操作 `AExhibitCharacter::GetCharacterMovement()`，跨了两层所有权。

**怎么改**
拆成三个对象，用接口连接：

```cpp
// 1) 纯状态/数学：不碰 UI、不碰输入
UCLASS() class UInspectSession : public UObject
{
    GENERATED_BODY()
public:
    void Begin(AInteractableActorBase* Target);
    void End();
    void Rotate(float Yaw, float Pitch);
    void Zoom(float Delta);
    bool IsActive() const;
    UTextureRenderTarget2D* GetRenderTarget() const;
    DECLARE_MULTICAST_DELEGATE_OneParam(FOnInspectEnded, UInspectSession*);
    FOnInspectEnded OnEnded;
};
// 2) UI：订阅 UExhibitInteractionSubsystem，Push/Pop 详情面板，只读 Session 的 RT
// 3) 输入模态：UInputRouterSubsystem::PushModal(TEXT("Inspect")) / PopModal(...)
```

---

### [P1] 1.3 PlayerController 越过「输入转发」职责

**现象**（`Source/Exhibit/Private/Core/ExhibitPlayerController.cpp:78-134`）：

```cpp
if (UIMgr->IsTopWidget(UIMgr->InventoryWidgetClass)) { UIMgr->PopUI(); }
else
{
    if (AExhibitCharacter* Char = Cast<AExhibitCharacter>(GetPawn()))
        Char->GetCharacterMovement()->DisableMovement();
    SetIgnoreLookInput(true);
    UUserWidget* Widget = UIMgr->PushUI(UIMgr->InventoryWidgetClass);   // 先改状态，再创建 UI
    if (UUI_InventoryWidget* InvWidget = Cast<UUI_InventoryWidget>(Widget))
        InvWidget->BindInventoryComp(Char->InventoryComp);              // PC 手工绑定数据
    InventoryPopHandle = UIMgr->OnWidgetBeforePop.AddUObject(...);
}
```

**为什么是问题**
- PC 同时知道：背包 Widget 类型、背包组件类型、移动组件、输入忽略、UI 栈回调 —— 这是 5 个系统的知识。
- 打开背包的副作用（禁移动/禁视角/绑数据/挂回调）分散在 PC，关闭时的恢复逻辑却在 `OnInventoryWidgetBeforePop`（112-134 行），一开一关不对称，任何异常路径都会状态泄漏（2.2）。
- 同类逻辑在 `InspectSystemComp` 里又写了一遍（`DisableMovement`/`SetIgnoreLookInput`），两份实现将来必然分叉。

**怎么改**
PC 只保留一行转发，策略收敛到 UI/输入子系统：

```cpp
void AExhibitPlayerController::ToggleInventory()
{
    if (UUIManagerSubsystem* UIMgr = UUIManagerSubsystem::Get(this))
    {
        UIMgr->ToggleUI(UIMgr->InventoryWidgetClass);   // 内部统一处理输入模态/数据绑定/暂停
    }
}
```

`UUIManagerSubsystem` 内部按栈深度维护输入模态（引用计数），见 5.5 的 `UInputRouterSubsystem`。

---

### [P1] 1.4 Widget 反向驱动 GameFlow / UIManager

**现象**（`Source/Exhibit/Private/UI/MainMenu/UI_MainMenu.cpp:26-45`）：

```cpp
void UUI_MainMenu::OnStartClicked()
{
    UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
    if (UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>())
        FlowSys->SwitchState(EGameFlowState::Loading);   // 视图直接改游戏状态机
}
void UUI_MainMenu::OnSettingsClicked()
{
    if (UUIManagerSubsystem* UIMgr = ...) UIMgr->PushUI(UIMgr->SettingsWidgetClass);
}
```

**为什么是问题**
- 视图层直接调 `SwitchState`，绕过任何「开始游戏」的业务校验（未来要加「存档槽选择 / 二次确认 / 新手引导」时无处插入）。
- Widget 直接拿另一个 Widget 的类并 Push，UI 栈结构写死在视图里，UI 子系统无法统一做过渡动画、埋点、返回栈策略。
- 单元测试/自动化测试无法在不创建完整 GameInstance 的情况下验证主菜单行为。

**怎么改**
定义 UI 意图接口（命令），由 UIManager 或专门的 FlowDirector 执行：

```cpp
// 视图只发意图
DECLARE_MULTICAST_DELEGATE_OneParam(FOnUICommand, FName /*CommandId*/);

// UUI_MainMenu
void UUI_MainMenu::OnStartClicked() { if (UIMgr) UIMgr->ExecuteCommand(TEXT("Flow.StartGame")); }
void UUI_MainMenu::OnSettingsClicked() { if (UIMgr) UIMgr->ExecuteCommand(TEXT("UI.OpenSettings")); }

// UUIManagerSubsystem::ExecuteCommand
if (CommandId == TEXT("Flow.StartGame")) FlowSys->RequestTransition(EGameFlowState::Loading);
```

更彻底的做法：`UUI_MainMenu` 通过 `BlueprintAssignable` 委托把意图抛给拥有者，C++ 侧在 UIManager 里绑定。

---

### [P1] 1.5 Widget 反向访问 Controller 的组件

**现象**（`Source/Exhibit/Private/UI/Exhibit/UI_ExhibitDetailWidget.cpp:72-90、121-137`）：

```cpp
AExhibitPlayerController* PC = Cast<AExhibitPlayerController>(GetOwningPlayer());
if (!PC || !PC->InspectComp) return;
UTextureRenderTarget2D* RT = PC->InspectComp->GetPreviewRenderTarget();
...
PC->InspectComp->RotateCamera(Delta.X * RotationSensitivity, -Delta.Y * RotationSensitivity);
PC->InspectComp->ZoomCamera(InMouseEvent.GetWheelDelta());
```

**为什么是问题**
- 详情 Widget 硬依赖 `AExhibitPlayerController` + `UInspectSystemComp` 的具体类型和公有成员 `InspectComp`（`ExhibitPlayerController.h:49-50` 还是 `public UPROPERTY`），三层类型都被钉死。
- 同一文件 `NativeConstruct` 里还在缓存 `PreviewRenderTarget`（83-89 行），Widget 同时持有一份「数据源」，与 Session 的 RT 形成双源。

**怎么改**
用 ViewModel/接口注入，Widget 不知道 PC 的存在：

```cpp
// 1) 抽象视图数据源
class IExhibitInspectView
{
public:
    virtual UTextureRenderTarget2D* GetPreviewTexture() const = 0;
    virtual void RotatePreview(float Yaw, float Pitch) = 0;
    virtual void ZoomPreview(float Delta) = 0;
};

// 2) UInspectSession 实现它；UIManager 在 PushUI 后把 Session 注入 Widget
void UUI_ExhibitDetailWidget::SetInspectView(TScriptInterface<IExhibitInspectView> InView);
```

或者最省事：把 `OnRotate`/`OnZoom` 定义成 Widget 的 `BlueprintAssignable`，由 C++ 编排层绑定到 Session。

---

### [P1] 1.6 InteractComponent 依赖具体 PlayerController 与 UI 语义

**现象**（`Source/Exhibit/Private/Interactables/InteractComponent.cpp:54-73`）：

```cpp
AExhibitPlayerController* PC = Cast<AExhibitPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));
if (PC->IsDetailOpen()) { PC->HideExhibitDetail(); return; }    // 交互键兼任"关闭详情"
IInteractableInterface::Execute_OnInteract(CurrentInteractable.Get(), GetOwner());
```

**为什么是问题**
- 交互组件承担「UI 关闭」语义，导致以后加「按 F 关闭背包/设置」都要改它，且 `HideExhibitDetail` 只 `PopUI` 不保证状态复位（2.2）。
- 角色组件反向依赖控制器类型，`AExhibitCharacter` 与 `AExhibitPlayerController` 形成编译期耦合。

**怎么改**
交互键只做两件事：若存在「模态 UI」则请求关闭，否则提交交互：

```cpp
void UInteractComponent::TryInteract()
{
    if (UExhibitUIModeService* Mode = UExhibitUIModeService::Get(this); Mode && Mode->IsModalOpen())
    {
        Mode->RequestCloseTop();       // 关闭策略由 UI 层统一决定
        return;
    }
    if (IInteractableInterface* Target = CurrentInteractable.Get())
    {
        IInteractableInterface::Execute_OnInteract(Target, GetOwner());
    }
}
```

---

### [P1] 1.7 音频子系统把「设置持久化」耦合进播放器

**现象**（`AudioMusicSubsystem.cpp:152-171`、`AudioSFXSubsystem.cpp:77-85`）：

```cpp
void UAudioMusicSubsystem::SetVolume(float InVolume)
{
    Volume = FMath::Clamp(InVolume, 0.f, 1.f);
    if (UExhibitGameUserSettings* Settings = UExhibitGameUserSettings::Get())
    {
        Settings->SetMusicVolume(Volume);
        Settings->ApplyAndSave();            // 播放器直接写磁盘
    }
    ...
}
```

**为什么是问题**
- 播放器不该知道「配置存储」；未来加「音量只在应用内临时生效、设置面板点确定才保存」时，必须改音频代码。
- `SetVolume` 与 UI 滑条直接相连，导致每帧写盘（见 4.6）。
- 音频初始化又反过来从 Settings 读（`AudioMusicSubsystem.cpp:15-18`），形成双向依赖。

**怎么改**
引入 `UExhibitSettingsSubsystem`（或 `UExhibitAudioDirectorSubsystem`）持有音量真值并广播：

```cpp
// 设置层：唯一真值 + 广播
UPROPERTY(BlueprintAssignable) FOnAudioSettingsChanged OnAudioSettingsChanged;   // (float Music, float SFX)
void SetMusicVolume(float V, bool bSaveNow);
void SavePendingChanges();      // 面板关闭/滑条 CaptureEnd 时调用

// 音频层：只订阅
void UAudioMusicSubsystem::Initialize(...)
{
    Collection.InitializeDependency<UExhibitSettingsSubsystem>();
    Settings->OnAudioSettingsChanged.AddUObject(this, &UAudioMusicSubsystem::ApplyVolume);
}
```

---

### [P1] 1.8 UIManagerSubsystem 越权做 ESC 业务决策与游戏状态判断

**现象**（`Source/Exhibit/Private/ExhibitGameInstance/SubSystem/UIManagerSubsystem.cpp:289-313`）：

```cpp
void UUIManagerSubsystem::HandleEscPressed()
{
    const bool bInMainMenu = FlowSys && FlowSys->GetCurrentState() == EGameFlowState::MainMenu;
    if (!UIStack.IsEmpty())
    {
        if (bInMainMenu && UIStack.Last()->GetClass() == MainMenuWidgetClass) return;
        PopUI(); return;
    }
    if (FlowSys && FlowSys->GetCurrentState() == EGameFlowState::Playing) PushUI(SettingsWidgetClass);
}
```

**为什么是问题**
- 「ESC 在该状态下代表什么」是输入策略，属于 `UInputRouterSubsystem` / 状态机，不该由 UI 管理器判断。
- `MainMenu` 特判写死为「栈底不可弹出」，等以后有「确认弹窗 / 教程遮罩」时会被绕过。
- UI 管理器因此需要 `#include GameFlowSubsystem.h`（h:7），形成 UI↔流程双向依赖。

**怎么改**
ESC 由输入路由分发给「当前模态栈」：

```cpp
// UInputRouterSubsystem
void UInputRouterSubsystem::HandleBack()
{
    if (ModalStack.Num() > 0 && ModalStack.Last().bCanBack) { Top()->RequestClose(); return; }
    switch (Flow->GetCurrentState())
    {
        case EGameFlowState::Playing: UIMgr->OpenUniqueUI(SettingsWidgetClass); break;   // 或 Pause()
        case EGameFlowState::MainMenu: break;
        default: break;
    }
}
```

---

### [P2] 1.9 GameMode 直接 Spawn/Possess 玩家

**现象**（`Source/Exhibit/Private/Core/ExhibitGameMode.cpp:66-98`）：`OnGameStateChanged` 里手工 `World->SpawnActor<AExhibitCharacter>` + `PC->Possess(NewChar)`，并 `DefaultPawnClass = nullptr`（12 行）。

**为什么是问题**：绕过 `AGameModeBase::RestartPlayer / ChoosePlayerStart / SpawnDefaultPawnFor` 的标准流程，失去玩家出生点选择、碰撞调整、Possess 失败日志等引擎保障；GameMode 变成了「流程监听器」。

**怎么改**：实现 `RestartPlayer` 的标准重载，由 `Playing` 状态触发 `PC->UnPossess(); RestartPlayer(PC);`，在 `SpawnDefaultPawnFor` 里按 `PlayerStart` 生成；或者把「关卡内玩家生命周期」交给 `UPlayerLifecycleSubsystem`，GameMode 不参与。

---

### [P2] 1.10 LevelTransitionSubsystem 硬编码关卡名与状态映射

**现象**（`LevelTransitionSubsystem.h:50-51`、`LevelTransitionSubsystem.cpp:95-112`）：

```cpp
FName MainMenuLevelName = TEXT("L_MainMenu");
FName MuseumLevelName   = TEXT("L_Museum");
...
case EGameFlowState::MainMenu: LoadLevel(MainMenuLevelName); break;
case EGameFlowState::Loading:  LoadLevel(MuseumLevelName); UnloadLevel(MainMenuLevelName); break;
```

**为什么是问题**：展馆项目一定会多展厅（`L_Hall_A/B/C`）或多章节，状态→关卡的映射会长成 switch 地狱；关卡改名/移动目录需要改代码。

**怎么改**：用 `UDataAsset` 描述关流：

```cpp
USTRUCT(BlueprintType)
struct FFlowLevelEntry
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) EGameFlowState State;
    UPROPERTY(EditAnywhere) TSoftObjectPtr<UWorld> Level;
    UPROPERTY(EditAnywhere) bool bUnloadPrevious = true;
};

UCLASS() class ULevelFlowConfig : public UDataAsset
{
    GENERATED_BODY() public:
    UPROPERTY(EditAnywhere) TMap<EGameFlowState, FFlowLevelEntry> Entries;
};
```

---

### [P2] 1.11 UIManager 暴露可写字段与裸 `UClass*` API

**现象**（`UIManagerSubsystem.h:31-69`）：`PushUI(UClass* WidgetClass)` / `PopTo(UClass*)` / `IsTopWidget(UClass*)` 使用裸 `UClass*`，六个 Widget 类是 public 可写字段。

**为什么是问题**：调用方可以传任意类（含非 UUserWidget），`CreateWidget` 失败才暴露；public 字段可被任意系统在运行时改写，UI 配置失去单一来源；`UClass*` 参数也无法在蓝图里做类型约束。

**怎么改**：

```cpp
template<typename TWidget>
TWidget* PushUI(TSubclassOf<UUserWidget> WidgetClass);   // 或统一收口为 UExhibitUIKey（枚举/软类映射）
UUserWidget* PushUIByKey(FGameplayTag UIKey);            // 推荐：UI 用 GameplayTag 标识
```

Widget 类改为 `UPROPERTY(EditDefaultsOnly, Config)` 或统一从 `UExhibitUISettings : UDeveloperSettings` 读取。

---

### [P2] 1.12 PickableItem 依赖具体角色类型

**现象**（`Source/Exhibit/Private/Interactables/PickableItem.cpp:10-27`）：

```cpp
AExhibitCharacter* Character = Cast<AExhibitCharacter>(Interactor);
if (!Character || !Character->InventoryComp) return;
Character->InventoryComp->AddItem(ReferenceItem);
HideWidget_Implementation();   // 直接调 *_Implementation，绕过接口分发
```

**为什么是问题**：交互物知道玩家具体类与组件；而且没有 `Super::OnInteract_Implementation`，基类的交互音效在拾取时丢失（`InteractableActorBase.cpp:184-190`）；`HideWidget_Implementation()` 直接调用绕过了接口/BP 覆盖（见 6.5）。

**怎么改**：通过 `UExhibitInventorySubsystem`（或 `IInventoryProvider` 接口）加物品：

```cpp
if (UExhibitInventorySubsystem* Inv = UExhibitInventorySubsystem::Get(this))
    Inv->AddItem(ItemId, 1);       // ItemId 为 FName，而不是 UObject*
IInteractableInterface::Execute_HideWidget(this);
```

---

## 2. 生命周期与初始化顺序

### [P0] 2.1 启动时序：Widget 类注入与 StartFlow 触发没有顺序保证

**现象**
1. Widget 类在 `UExhibitGameInstance::OnStart()` 才写入 UIManager（`Source/Exhibit/Private/ExhibitGameInstance/ExhibitGameInstance.cpp:72-86`）：

```cpp
UUIManagerSubsystem* UIMgr = GetSubsystem<UUIManagerSubsystem>();
if (UIMgr)
{
    UIMgr->HUDWidgetClass = HUDWidgetClass;
    UIMgr->MainMenuWidgetClass = MainMenuWidgetClass;
    ...
}
```

2. 流程启动却在 `AExhibitGameMode::BeginPlay()`（`Source/Exhibit/Private/Core/ExhibitGameMode.cpp:16-51`）：

```cpp
FlowSys->StartFlow();                             // 内部 SwitchState(MainMenu) → UIManager->PushUI(MainMenuWidgetClass)
FlowSys->SwitchState(FlowSys->GetCurrentState()); // 「重新广播当前状态」补丁
```

3. `GetOrCreateWidget` 在类为空时静默返回（`UIManagerSubsystem.cpp:70-88`）：

```cpp
UUserWidget* Widget = CreateWidget<UUserWidget>(PC, WidgetClass);   // WidgetClass 为空 → CreateWidget 返回 null
if (Widget) { WidgetCache.Add(WidgetClass, Widget); }
return Widget;                                                       // 无任何日志
```

**为什么是问题**
- `UGameInstance::OnStart` 与「首个世界 BeginPlay」的先后在 PIE / Standalone / Game 模式下并不一致；一旦 BeginPlay 先到，主菜单不会创建，且 `PushUI` 返回 `nullptr` 后没有任何错误日志，表现为「黑屏 + ESC 无效」，只能靠启动链路日志排查。代码里 `SwitchState(GetCurrentState())` 这句「重放广播」说明团队已经踩过这个坑，但补丁只对「第二次广播时类已注入」有效，不保证两者顺序。
- 同一次启动里状态被广播两次：`LevelTransitionSubsystem::OnGameStateChanged` 会对同一状态重复 `LoadLevel`（多提交一次 Latent Action）、`UIManager` 重复 `PushUI`、音频重复切歌。
- 依赖关系是隐式的（UIManager 的字段由谁、何时写入），新增一个 Widget 类就要记得改 GameInstance，漏改即静默失败。

**怎么改**
把 UI 配置移进 UIManager 自己的配置源，彻底消除注入时序；流程启动改到「世界与 PC 就绪」的明确时机（`AGameModeBase::StartPlay` 或 `PostLogin`），并做硬校验：

```cpp
// Source/Exhibit/Public/Settings/ExhibitUISettings.h
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Exhibit UI"))
class EXHIBIT_API UExhibitUISettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    UPROPERTY(config, EditAnywhere, meta = (AllowedClasses = "/Script/Exhibit"))
    TSoftClassPtr<UUserWidget> MainMenuWidget;
    UPROPERTY(config, EditAnywhere) TSoftClassPtr<UUserWidget> HUDWidget;
    UPROPERTY(config, EditAnywhere) TSoftClassPtr<UUserWidget> DetailWidget;
    UPROPERTY(config, EditAnywhere) TSoftClassPtr<UUserWidget> SettingsWidget;
    UPROPERTY(config, EditAnywhere) TSoftClassPtr<UUserWidget> LoadingWidget;
    UPROPERTY(config, EditAnywhere) TSoftClassPtr<UUserWidget> InventoryWidget;
    static const UExhibitUISettings* Get() { return GetDefault<UExhibitUISettings>(); }
};
```

```cpp
// AExhibitGameMode：用 StartPlay 代替 BeginPlay 驱动流程（此时 World/PC/PlayerStart 都已就绪）
void AExhibitGameMode::StartPlay()
{
    Super::StartPlay();
    UGameFlowSubsystem* Flow = UGameFlowSubsystem::Get(this);
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    UE_CLOG(!Flow || !PC, LogExhibit, Fatal, TEXT("GameMode::StartPlay 失败：Flow=%p PC=%p"), Flow, PC);
    Flow->StartFlow();                     // StartFlow 内部幂等（见 2.3）
}
```

同时在 `UUIManagerSubsystem::PushUI` 入口加 `ensureMsgf(Widget, ...)` 与 Error 日志，让「静默失败」变成「可观测失败」。

---

### [P0] 2.2 UI 创建失败导致输入/移动状态软锁（两处）

**现象 A：详情 UI**（`Source/Exhibit/Private/Core/Component/InspectSystemComp.cpp:32-62`）

```cpp
void UInspectSystemComp::BeginInspect(AInteractableActorBase* Target)
{
    if (!Target || !Target->ReferenceItem) return;
    bIsInspecting = true;          // ① 先置位
    DisableMovement();             // ② 先禁移动、禁视角
    StartCapture(Target);
    ...
    UUserWidget* Widget = UIMgr->PushUI(UIMgr->ExhibitDetailWidgetClass);   // ③ 可能失败（类为空/PC 为空）
    if (UUI_ExhibitDetailWidget* Detail = Cast<UUI_ExhibitDetailWidget>(Widget)) { ... }
}
```

失败后：`bIsInspecting == true`、移动已禁用，但 UI 栈里没有对应 Widget，因此 `OnWidgetBeforePop` 永远不会触发 → `EndInspect()` 不会被调用。玩家再按交互键时走 `InteractComponent.cpp:61-65` 的 `PC->IsDetailOpen() → PC->HideExhibitDetail() → UIMgr->PopUI()`，而 `PopUI` 在空栈上直接 `return`（`UIManagerSubsystem.cpp:124`），**状态永远卡死**。

**现象 B：背包**（`Source/Exhibit/Private/Core/ExhibitPlayerController.cpp:90-109`）

```cpp
if (AExhibitCharacter* Char = Cast<AExhibitCharacter>(GetPawn()))
    Char->GetCharacterMovement()->DisableMovement();   // 先禁
SetIgnoreLookInput(true);
UUserWidget* Widget = UIMgr->PushUI(UIMgr->InventoryWidgetClass);   // 后建，可能失败
```

`InventoryWidgetClass` 为空（漏配、早期初始化、BP 未设置）时，与现象 A 同样软锁。

**为什么是问题**：这是「玩家完全失控、只能重启」级别的事故，而且触发条件（配置缺失 / 启动竞态）恰恰是当前项目最脆弱的地方；没有 `ensure`、没有日志、没有兜底按键。

**怎么改**
① 原则：**先创建成功，再改状态**；② 所有模态副作用（禁移动/禁视角）统一由一个带引用计数的服务管理，避免多处成对调用：

```cpp
void UInspectSystemComp::BeginInspect(AInteractableActorBase* Target)
{
    if (!IsValid(Target) || !Target->ReferenceItem) return;

    UUserWidget* Widget = UIMgr->PushUI(UIMgr->ExhibitDetailWidgetClass);
    UUI_ExhibitDetailWidget* Detail = Cast<UUI_ExhibitDetailWidget>(Widget);
    if (!Detail)
    {
        UE_LOG(LogExhibit, Error, TEXT("[Inspect] 详情 UI 创建失败，取消查看（DetailClass=%s）"),
               *GetNameSafe(UIMgr->ExhibitDetailWidgetClass));
        return;                                  // 不改任何状态
    }
    bIsInspecting = true;
    UInputRouterSubsystem::Get(this)->PushModal(TEXT("Inspect"));   // 统一禁用移动/视角
    StartCapture(Target);
    Detail->SetExhibitData(Target->ReferenceItem);
    PopDelegateHandle = UIMgr->OnWidgetBeforePop.AddUObject(this, &UInspectSystemComp::OnDetailWidgetBeforePop);
}
```

```cpp
// 兜底：详情键在非 Inspect 状态下应当是"关闭当前 UI"而不是"只 PopUI"
void UExhibitInteractionSubsystem::HandleInspectToggle()
{
    if (Inspect && Inspect->IsInspecting()) { UIMgr->PopTopIf(UExhibitDetailWidget::StaticClass()); return; }
    ...
}
```

`UInputRouterSubsystem` 内部：

```cpp
void UInputRouterSubsystem::PushModal(FName Reason)   // 引用计数，支持嵌套（详情上叠设置）
{
    ModalReasons.Add(Reason);
    if (ModalReasons.Num() == 1)
    {
        PC->SetIgnoreMoveInput(true);
        PC->SetIgnoreLookInput(true);
    }
}
void UInputRouterSubsystem::PopModal(FName Reason)
{
    ModalReasons.Remove(Reason);
    if (ModalReasons.Num() == 0) { PC->SetIgnoreMoveInput(false); PC->SetIgnoreLookInput(false); }
}
```

---

### [P1] 2.3 StartFlow 非幂等：重复调用会重复绑定 + 重复广播

**现象**（`Source/Exhibit/Private/ExhibitGameInstance/SubSystem/GameFlowSubsystem.cpp:22-65`）：

```cpp
void UGameFlowSubsystem::StartFlow()
{
    OnLevelLoaded.AddDynamic(this, &UGameFlowSubsystem::HandleLevelLoaded);   // 每次调用都加
    ...
    UIMgr->StartListening();        // 内部又 AddDynamic(OnStateChanged)
    LevelSys->StartListening();     // 内部又 AddDynamic(OnStateChanged)
    MusicSys->StartListening();     // 内部又 AddDynamic(OnStateChanged)
    SwitchState(EGameFlowState::MainMenu);
}
```

**为什么是问题**：`AddDynamic` 不去重。一旦将来用 `OpenLevel`（而非 streaming）重启世界、或任何系统再次调用 `StartFlow`，`OnStateChanged` 会被同一对象绑两次，状态切换时 `LoadLevel` 被调用两遍、`PushUI` 两遍、音乐切两次；这种 bug 极难复现和定位。

**怎么改**：

```cpp
void UGameFlowSubsystem::StartFlow()
{
    if (bFlowStarted) { UE_LOG(LogExhibit, Warning, TEXT("StartFlow 重复调用，已忽略")); return; }
    bFlowStarted = true;
    OnLevelLoaded.AddUniqueDynamic(this, &UGameFlowSubsystem::HandleLevelLoaded);
    ...
}
```

所有内部 `AddDynamic` 一律换成 `AddUniqueDynamic`，并在 `Deinitialize/EndPlay` 里 `RemoveDynamic`（见 3.3）。

---

### [P1] 2.4 子系统之间靠手动 StartListening 接线，初始化顺序脆弱

**现象**（`GameFlowSubsystem.cpp:29-61`）：由 GameFlow 依次调用 `UIMgr->StartListening()`、`LevelSys->StartListening()`、`MusicSys->StartListening()`；各子系统在 `StartListening` 里再 `GetGameInstance()->GetSubsystem<UGameFlowSubsystem>()`。

**为什么是问题**
- 订阅关系不在各自 Initialize 建立，意味着「谁先被创建」「StartFlow 是否被调用」决定监听是否存在；新加一个订阅者必须回来改 GameFlow。
- 各子系统 Initialize 阶段不能安全拿 World/PC（GameInstanceSubsystem 的正确约束），当前实现都用`lazy GetPC` 规避，但没有文档化，后续很容易写错。

**怎么改**：利用 `FSubsystemCollectionBase::InitializeDependency` 声明依赖，在各自 Initialize 中订阅：

```cpp
void UUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UGameFlowSubsystem>();     // 保证 Flow 先初始化
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UGameFlowSubsystem* Flow = GI->GetSubsystem<UGameFlowSubsystem>())
        {
            Flow->OnStateChanged.AddUniqueDynamic(this, &UUIManagerSubsystem::OnGameStateChanged);
        }
    }
}
```

`StartFlow` 只负责「切换初始状态」，不再负责「接线」。

---

### [P1] 2.5 Loading 状态没有失败/超时出口，进度是假的

**现象**（`Source/Exhibit/Private/ExhibitGameInstance/SubSystem/LevelTransitionSubsystem.cpp`）：

```cpp
// 22-44 LoadLevel
UGameplayStatics::LoadStreamLevel(GetGameInstance()->GetWorld(), LevelName, true, false, LatentInfo);
// 63-83 GetLoadingProgress
if (!StreamingLevel) return 0.f;
if (IsLevelLoaded() && IsLevelVisible()) return 100.f;
if (IsLevelLoaded()) return 90.f;
return 40.f;                                  // 硬编码三段式
// 128-158 OnTick
if (Progress >= 100.f) { bIsLoading = false; ... FlowSys->OnLevelLoaded.Broadcast(); }
```

**为什么是问题**
- `UGameplayStatics::LoadStreamLevel` 只有在 `L_Museum` 已注册为当前 PersistentLevel 的 Streaming Level 时才有效；名称不匹配 / 关卡改名 / 打包丢图 / 加载失败时返回 0，`OnTick` 会永远以 40% 广播，**UI 永远停在 Loading，没有超时、没有错误提示、没有回退**。
- 「进度」不是真实进度：`GetStreamingLevel` 拿不到、加载卡在中间也不会有任何区分；而 `ShowLoadingUI` 的进度条会平滑到 90% 然后无限等待。
- `UnloadLevel(MainMenuLevelName)` 在 `LoadLevel` 之后立刻下发（`OnGameStateChanged:105-108`），若加载失败，玩家会停在只剩 PersistentLevel 的空场景。

**怎么改**
① 建立显式失败/超时状态；② 进度改为真实资产加载进度（可用 `UAssetManager` 或 `FStreamableManager` 的 `RequestAsyncLoad` 进度回调）；③ 顺序改为「新关卡加载完成 → 再卸载旧关卡」。

```cpp
// LevelTransitionSubsystem.h
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLoadingFailed, FName /*LevelName*/);
UPROPERTY() FOnLoadingFailed OnLoadingFailed;

UPROPERTY(EditAnywhere, Category = "Loading") float MaxLoadingSeconds = 20.f;

// OnTick
ElapsedLoading += DeltaTime;
if (ElapsedLoading > MaxLoadingSeconds)
{
    bIsLoading = false;
    UnregisterTick();
    UE_LOG(LogExhibit, Error, TEXT("[Level] 加载超时: %s"), *CurrentLoadingLevel.ToString());
    OnLoadingFailed.Broadcast(CurrentLoadingLevel);
    return false;
}
```

```cpp
// GameFlowSubsystem：失败回退
void UGameFlowSubsystem::HandleLevelLoadFailed(FName LevelName)
{
    bLevelReady = false;
    SwitchState(EGameFlowState::MainMenu);        // 回到主菜单，而不是卡死
}
```

真实进度（推荐）：

```cpp
// 在 Loading 期间统一异步加载：关卡的 Primary Asset + 展品注册表 + 音效配置
FStreamableManager& Streamable = UAssetManager::GetStreamableManager();
Streamable.RequestAsyncLoad(AssetsToLoad, FStreamableDelegate::CreateUObject(this, &ULevelTransitionSubsystem::OnLoadDone),
                            0, true /* bManageActiveHandle */);
```

---

### [P1] 2.6 Widget 缓存复用未重置瞬时状态（拖拽标志残留）

**现象**
- Widget 缓存永久复用：`UIManagerSubsystem.cpp:70-88` + `UIManagerSubsystem.h:85`。
- 详情 Widget 的拖拽状态是裸成员，只在鼠标事件里改（`UI_ExhibitDetailWidget.h:59`、`UI_ExhibitDetailWidget.cpp:92-128`）：

```cpp
bool bIsDragging = false;   // 弹出时不会复位
FReply UUI_ExhibitDetailWidget::NativeOnMouseButtonUp(...) { if (Left) { bIsDragging = false; ... } }
FReply UUI_ExhibitDetailWidget::NativeOnMouseMove(...)
{
    if (!bIsDragging) return FReply::Unhandled();
    PC->InspectComp->RotateCamera(...);
}
```

**为什么是问题**：玩家按住左键拖拽时按 ESC（松手事件被 Pop 吞掉），`bIsDragging` 保持 `true`；下次打开详情时，鼠标只是在 UI 上移动（没有按键），预览相机会跟着鼠标乱转。同理 `CurrentData`（`UI_ExhibitDetailWidget.h:55-56`）也会保留上一件展品的数据。

**怎么改**：
- Widget 在自己的 `NativeConstruct`/`NativeDestruct` 中复位所有瞬时状态；
- 捕获丢失走引擎回调，而不是依赖 MouseButtonUp：

```cpp
virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override
{
    bIsDragging = false;
    Super::NativeOnMouseCaptureLost(CaptureLostEvent);
}
void UUI_ExhibitDetailWidget::NativeDestruct()
{
    bIsDragging = false;
    CurrentData = nullptr;
    Super::NativeDestruct();
}
```

- 对背包 Widget，`NativeDestruct` 里已解绑（`UI_InventoryWidget.cpp:33-43`），但建议同时把 `BoundInventory = nullptr` 之外再重置 `AllSlots.Empty()`，避免缓存中残留已销毁控件的引用。

---

### [P1] 2.7 详情打开期间的状态切换无人收尾（跨关卡/跨世界）

**现象**：`InspectSystemComp` 的收尾完全依赖 `OnWidgetBeforePop` 回调（`InspectSystemComp.cpp:80-98`）：

```cpp
void UInspectSystemComp::OnDetailWidgetBeforePop(UUserWidget* Widget)
{
    if (!Widget || !Widget->GetClass()->IsChildOf(UUI_ExhibitDetailWidget::StaticClass())) return;
    EndInspect();
    UIMgr->OnWidgetBeforePop.Remove(PopDelegateHandle);
}
```

**为什么是问题**：只要 Widget 不是「被 Pop」而是「被直接销毁 / 随世界销毁 / `PopAll` 之外的路径移除」，`EndInspect` 就不会执行，`bIsInspecting` 与移动禁用状态一起残留。另外 `UIManagerSubsystem` 没有 `Deinitialize`，世界切换时不会主动清理 UI 栈。

**怎么改**：
- `UInspectSystemComp::EndPlay` 强制 `EndInspect()` + `UIMgr->OnWidgetBeforePop.Remove(PopDelegateHandle)`；
- `UUIManagerSubsystem::Deinitialize` 中 `PopAll()` 并清 `WidgetCache`；
- 把「UI 是否打开」的唯一真值收敛到 UI 栈/session 状态，而不是检查捕获组件。

```cpp
void UInspectSystemComp::EndPlay(const EEndPlayReason::Type Reason)
{
    if (PopDelegateHandle.IsValid())
    {
        if (UUIManagerSubsystem* UIMgr = UUIManagerSubsystem::Get(this)) UIMgr->OnWidgetBeforePop.Remove(PopDelegateHandle);
    }
    EndInspect();
    Super::EndPlay(Reason);
}
```

---

### [P2] 2.8 ShowHUD / HideHUD 可见性不一致

**现象**（`UIManagerSubsystem.cpp:45-66`）：`ShowHUD` 只在 `!HUDWidget->IsInViewport()` 时 Add；`HideHUD` 只 `SetVisibility(Hidden)`。

**为什么是问题**：`IsInViewport()` 判断的是「是否已加入视口」，不是可见性。一旦有人调用 `HideHUD()`（当前没调用，但 API 已公开），后续 `ShowHUD()` 不会恢复可见性，HUD 永久消失且无日志。

**怎么改**：`ShowHUD` 显式 `SetVisibility(ESlateVisibility::SelfHitTestInvisible)`；`HideHUD` 用 `Hidden`；或用 `AddToPlayerScreen`/`RemoveFromParent` 二态管理，并在 HUD 类变更时 `RemoveFromParent + nullptr`。

---

### [P2] 2.9 GameMode 重复进入 Playing 会重复 Spawn 新 Pawn

**现象**（`ExhibitGameMode.cpp:66-98`）：`OnGameStateChanged(Playing)` 每次都会 `SpawnActor + Possess`，不检查 `PC->GetPawn()`，也不销毁旧 Pawn。

**为什么是问题**：当前流程只进一次 Playing 掩盖了问题；一旦支持「返回主菜单再进入」「读档重开」，每次都会多一个角色（旧角色留在场景、仍接收不到输入但占内存/动画开销），`Possess` 也不会自动销毁旧 Pawn。

**怎么改**：

```cpp
if (APawn* Existing = PC->GetPawn()) { PC->UnPossess(); Existing->Destroy(); }
// 或走标准流程：
PC->UnPossess();
RestartPlayer(PC);
```

---

### [P2] 2.10 Initialize 阶段读取 GEngine 设置；EndPlay/Deinitialize 清理缺失

**现象**
- `AudioMusicSubsystem::Initialize` / `AudioSFXSubsystem::Initialize` 读 `UExhibitGameUserSettings::Get()`（`AudioMusicSubsystem.cpp:11-21`、`AudioSFXSubsystem.cpp:11-21`），而 `Get()` 内部直接解引用 `GEngine`（`ExhibitGameUserSettings.cpp:4-7`）。
- `AExhibitPlayerController` 没有 `EndPlay`：不 `RemoveMappingContext`、不清理 `InventoryPopHandle`、不清 UI 栈。
- `ExhibitGameMode` 没有 `EndPlay` 解绑 `OnStateChanged`。

**为什么是问题**：初始化顺序依赖引擎内部时序（GEngine 是否已创建、GameUserSettings 是否已加载），在不同运行模式（Editor/Standalone/Game）下可能不同；PC 重建时旧绑定残留。

**怎么改**：设置类 `Get()` 加空判断；PC 加 `EndPlay` 清理；GameMode `EndPlay` 解绑（见 3.3）。

---

## 3. 内存 / GC / 悬垂风险

### [P1] 3.1 每个展品实例 NewObject 复制 DataAsset 并序列化进关卡

**现象**
- 复制：`Source/Exhibit/Private/Interactables/InteractableActorBase.cpp:100-103、136`：

```cpp
ReferenceItem = TempItemDataAsset->CreateItemCopy(this);
```

- 复制实现：`Source/Exhibit/Private/Data/ItemDefinitionDataAsset.cpp:5-19`，手写逐字段拷贝（新增字段忘拷即静默丢数据）。
- `ReferenceItem` 是 `UPROPERTY() TObjectPtr`（`InteractableActorBase.h:45-46`），Outer 是 Actor，因此会随关卡一起被序列化。

**为什么是问题**
- **同一件展品的数据被复制 N 份**（N=关卡里该 DataAsset 的展品实例数），违背 DataAsset「只读单一真源」的定位；改 DataAsset 后编辑器里的旧副本仍在（直到 PIE 时 `Initialize` 重新复制），排查数据不一致极痛苦。
- 背包存的是这些副本的指针（`InventoryComp::Items`），**没有稳定 ID**，无法存档、无法去重（两个相同展品是两个不同 UObject，`Contains` 永远 false）、无法做「已收集」判断。
- 手工拷贝字段的 `CreateItemCopy` 是维护炸弹（目前已经完整拷贝了 8 个字段，但没有任何编译期保证）。

**怎么改**
- 直接引用原始 DataAsset（不需要副本，因为展品数据是只读的）：

```cpp
ReferenceItem = TempItemDis;    // UPROPERTY 强引用，DataAsset 常驻
```
- 如果确实需要「每个展品的运行时状态」（已查看/已拾取），另开结构体，不要复制资产：

```cpp
USTRUCT() struct FExhibitRuntimeState
{
    GENERATED_BODY()
    UPROPERTY() bool bVisited = false;
    UPROPERTY() bool bCollected = false;
};
UPROPERTY(VisibleAnywhere) FExhibitRuntimeState RuntimeState;
```
- 背包/线索/存档统一用 `FName ExhibitId`（来自注册表，见 5.3）而不是 `UItemDefinitionDataAsset*`。

---

### [P1] 3.2 `CaptureActor` 用硬 UPROPERTY 持有流式关卡 Actor，未判 IsValid

**现象**（`InspectSystemComp.h:55-56`、`InspectSystemComp.cpp:22-30、185-205、207-241`）：

```cpp
UPROPERTY() TObjectPtr<ASceneCapture2D> CaptureActor;    // 指向关卡里预摆放的 Actor

void UInspectSystemComp::RotateCamera(float DeltaYaw, float DeltaPitch)
{
    if (!bIsInspecting || !CaptureActor) return;          // 只判空，不判 IsValid
    ...
    CaptureActor->SetActorLocationAndRotation(...);        // 关卡卸载后此处解引用 pending-kill 对象
}
```

**为什么是问题**
- `GetAllActorsOfClass` 找到的是**关卡里的 Actor**。本项目正是用 `LoadStreamLevel/UnloadStreamLevel` 切关（`LevelTransitionSubsystem.cpp:34-60`）；主菜单关卡被卸载后，该 Actor 进入 pending-kill，`TObjectPtr` 仍非 null，`if (!CaptureActor)` 拦不住，`SetActorLocationAndRotation` 直接访问已销毁对象 → 崩溃/断言。
- 反过来，`UPROPERTY` 对 Actor 的强引用在流式加载语义下也不能阻止关卡卸载（Actor 会被标记销毁），所以它既没用又有害。

**怎么改**
① 不要从关卡里找捕获相机，由 `InspectSystemComp` 自己持有组件（或 Spawn 专用 Actor，Outer 归 PlayerController/World），生命周期可控；② 任何跨帧 Actor 引用一律 `IsValid(CaptureActor)`；③ 订阅关卡卸载事件清理：

```cpp
// 方案 A：自己创建，不依赖关卡
void UInspectSystemComp::EnsureCaptureActor()
{
    if (IsValid(CaptureActor)) return;
    FActorSpawnParameters P; P.Owner = GetOwner(); P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    CaptureActor = GetWorld()->SpawnActor<ASceneCapture2D>(ASceneCapture2D::StaticClass(), FTransform::Identity, P);
}

// 方案 B：若必须引用关卡 Actor，则订阅卸载
FDelegateHandle LevelRemovedHandle = FWorldDelegates::LevelRemovedFromWorld.AddUObject(
    this, &UInspectSystemComp::OnLevelRemovedFromWorld);
```

---

### [P1] 3.3 动态委托只 AddDynamic 不 RemoveDynamic（重复绑定风险）

**现象**（全项目 `RemoveDynamic` 仅出现在 `UI_InventoryWidget.cpp:16-17、37-38`）：

| 位置 | 绑定 |
|---|---|
| `ExhibitGameMode.cpp:61` | `OnStateChanged.AddDynamic(this, ...)` |
| `UIManagerSubsystem.cpp:275-284` | `OnStateChanged` + `OnLoadingProgressUpdated` |
| `LevelTransitionSubsystem.cpp:90` | `OnStateChanged` |
| `AudioMusicSubsystem.cpp:80` | `OnStateChanged` |
| `GameFlowSubsystem.cpp:27` | `OnLevelLoaded`（自己绑自己，每次 StartFlow 都加） |

**为什么是问题**
- UObject 接收者的动态委托在对象销毁后会被安全跳过，所以**不会**立刻崩溃；但 `AddDynamic` 允许同一对象重复绑定，`StartFlow`/世界重建/系统重初始化时会出现「一次状态变化触发两次」的问题（与 2.1 的重复广播叠加更明显）。
- 排查「为什么进入 Playing 时 Spawn 了两个角色 / 音乐切了两遍」会非常昂贵。

**怎么改**：绑定一律 `AddUniqueDynamic`；动态绑定不需要强解绑（引擎自动失效），但 GameMode/PC 这类会随世界重建的对象在 `EndPlay` 里显式解绑；对于纯 C++ 的 `FOnWidgetBeforePop`（非动态）继续用 `FDelegateHandle` + Remove（现有写法是对的）。

```cpp
Flow->OnStateChanged.AddUniqueDynamic(this, &AExhibitGameMode::OnGameStateChanged);
void AExhibitGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
    if (UGameFlowSubsystem* Flow = UGameFlowSubsystem::Get(this))
        Flow->OnStateChanged.RemoveDynamic(this, &AExhibitGameMode::OnGameStateChanged);
    Super::EndPlay(Reason);
}
```

---

### [P1] 3.4 UIManager 的 TSubclassOf 字段没有 UPROPERTY

**现象**（`UIManagerSubsystem.h:64-69`）：

```cpp
TSubclassOf<UUI_HUDWidget> HUDWidgetClass;      // 无 UPROPERTY
TSubclassOf<UUI_ExhibitDetailWidget> ExhibitDetailWidgetClass;
...
```

**为什么是问题**：`TSubclassOf` 内部是 `UClass*`，不标 `UPROPERTY` 则不被 GC 视为引用。当前靠 `UExhibitGameInstance` 上的同名 `UPROPERTY` 保活（`ExhibitGameInstance.h:31-47`），属于「隐式保活」；一旦有人改成从 DataAsset/Settings 读取且不留强引用，Widget 类可能在 GC 后变成悬空指针（`CreateWidget` 崩溃）。此外这些字段是 public，谁都可以写。

**怎么改**：`UPROPERTY(EditDefaultsOnly, Category="UI|Classes")` + `private` + 只读 getter；更好的做法见 2.1 的 `UExhibitUISettings`（`TSoftClassPtr` + 加载期解析，天然有引用）。

---

### [P1] 3.5 WidgetCache 永久缓存 + 强引用运行时数据

**现象**（`UIManagerSubsystem.h:83-85`、`UIManagerSubsystem.cpp:70-88`）：

```cpp
UPROPERTY() TMap<TObjectPtr<UClass>, TObjectPtr<UUserWidget>> WidgetCache;
```

Widget 被 `AddToViewport` 又 `RemoveFromParent`，但实例一直留在缓存里；`UUI_ExhibitDetailWidget` 持有 `CurrentData`（`UI_ExhibitDetailWidget.h:55-56`），`UUI_InventoryWidget` 持有 `BoundInventory` 与 `AllSlots`。

**为什么是问题**
- 详情 Widget 缓存着上一件展品的 DataAsset 副本（新版是 DataAsset 本身），使本应随关卡释放的资产无法 GC；
- 跨关卡后缓存里的 Widget 仍指向旧 `PlayerController`（`GetOwningPlayer()` 返回已销毁 PC），详情/背包会静默不工作；
- 缓存没有失效接口，也没有按状态清理策略（`Playing` 时 MainMenu Widget 仍常驻）。

**怎么改**：给缓存加生命周期与失效 API：

```cpp
void UUIManagerSubsystem::InvalidateWidget(UClass* Class);       // 单个
void UUIManagerSubsystem::ReleaseAllWidgets();                   // 切关/回主菜单
virtual void Deinitialize() override { ReleaseAllWidgets(); Super::Deinitialize(); }
```

并在 `OnGameStateChanged` 的 `MainMenu` 分支只保留 MainMenu Widget，`Playing` 分支释放 MainMenu/Settings 缓存；或用 `UPanelWidget`/`UCommonActivatableWidgetStack`（Common UI）替代自研栈，天然处理生命周期。

---

### [P2] 3.6 InventoryComp 用裸指针数组并返回内部引用

**现象**（`InventoryComp.h:33、51-52`）：

```cpp
const TArray<UItemDefinitionDataAsset*>& GetItems() const { return Items; }
UPROPERTY() TArray<UItemDefinitionDataAsset*> Items;
```

**为什么是问题**：UE5 规范推荐 `TArray<TObjectPtr<>>`；返回内部数组 const 引用会让调用方（如 `UI_InventoryWidget.cpp:84`）在遍历期间回调修改容器（`OnItemAdded` 触发 UI 重建）造成迭代器失效风险。

**怎么改**：

```cpp
UPROPERTY() TArray<TObjectPtr<UItemDefinitionDataAsset>> Items;
void GetItems(TArray<UItemDefinitionDataAsset*>& Out) const;    // 拷贝出去
int32 Num() const; bool GetItemAt(int32 Index, UItemDefinitionDataAsset*& Out) const;
```

---

### [P2] 3.7 FItemText 缺 UPROPERTY，FItemDataDefinitionTable 字段语义重复

**现象**（`Source/Exhibit/Public/Data/ItemData.h:22-45`）：

```cpp
USTRUCT()
struct FItemText
{
    GENERATED_BODY()
    FText Name;          // 缺 UPROPERTY
    FText Description;   // 缺 UPROPERTY
};

USTRUCT()
struct FItemDataDefinitionTable : public FTableRowBase
{
    UPROPERTY(EditAnywhere) FName ID;                                 // 与行名重复
    UPROPERTY(EditAnywhere) FText Name;                               // 与 DataAsset.Name 重复
    UPROPERTY(EditAnywhere) TSoftObjectPtr<UItemDefinitionDataAsset> ItemDataAsset;
};
```

**为什么是问题**：没有 `UPROPERTY` 的成员不参与反射/序列化/细节面板，DataTable 里存不住，等于死结构；`ID` 与行名、`Name` 与 DataAsset 的 `Name` 都是双份数据源，改一处忘另一处就出现「表格名和展品名不一致」。

**怎么改**：`FItemText` 要么删掉（`ItemDefinitionDataAsset` 已有 `Name/Description`），要么补 `UPROPERTY(EditAnywhere, BlueprintReadOnly)`；表格只保留 `ItemDataAsset`（行名即 ID），删除 `ID/Name` 字段。

---

### [P2] 3.8 AudioComponent 每次换曲新建且不销毁，播放列表不会自动续播

**现象**（`AudioMusicSubsystem.cpp:184-210`）：

```cpp
if (AudioComponent) { AudioComponent->Stop(); }
AudioComponent = UGameplayStatics::SpawnSound2D(GetGameInstance(), Sound, Volume);
if (AudioComponent) { AudioComponent->bAutoDestroy = false; AudioComponent->Play(); }
```

**为什么是问题**：每次切歌/切列表都新建一个 AudioComponent，旧组件只 Stop 不 Destroy（依赖 GC 兜底）；同时没有绑定 `OnAudioFinished`，**音乐播完就静音，不会自动下一首**，只能手动点下一首。

**怎么改**：复用单一 AudioComponent + 绑定结束回调：

```cpp
void UAudioMusicSubsystem::Initialize(...)
{
    AudioComponent = UGameplayStatics::CreateSound2D(this, nullptr);
    if (AudioComponent) AudioComponent->OnAudioFinished.AddDynamic(this, &UAudioMusicSubsystem::HandleTrackFinished);
}
void UAudioMusicSubsystem::PlayCurrentTrack()
{
    USoundBase* Sound = ...;                     // 异步加载后再播放
    AudioComponent->SetSound(Sound);
    AudioComponent->SetVolumeMultiplier(Volume);
    AudioComponent->Play();
}
void UAudioMusicSubsystem::HandleTrackFinished() { NextTrack(); }
```

---

### [P2] 3.9 `OnWidgetBeforePop` 的语义与清理顺序脆弱

**现象**（`UIManagerSubsystem.cpp:122-140`、`165-175`、`142-163`）：所有弹出路径都是「先 Broadcast，再 Pop，再 RemoveFromParent」；回调里在做 `EndInspect`、恢复移动、Remove 自己的 delegate。

**为什么是问题**：回调命名是「BeforePop」，但实际承担的是「清理」；一旦未来改成「先 Pop 再广播」或有人加 `PopAllImmediate`，清理逻辑全部失效。同时回调里调用 `UIMgr->OnWidgetBeforePop.Remove(...)` 是在广播迭代中修改 delegate，虽然 UE 允许，但容易写出重入问题。

**怎么改**：提供明确的两阶段 API，并让订阅者只处理状态：

```cpp
DECLARE_MULTICAST_DELEGATE_OneParam(FOnWidgetPopped, TWeakObjectPtr<UUserWidget>);
FOnWidgetPopped OnWidgetPopped;      // 已在 RemoveFromParent 之后广播
```

---

### [P2] 3.10 缓存 Widget 的 `GetOwningPlayer()` 在 PC 重建后失效

**现象**：`UI_ExhibitDetailWidget.cpp:77、121、132`、`UI_InventoryWidget.cpp:65` 都用 `GetOwningPlayer()` 取 PC；Widget 由 `CreateWidget<UUserWidget>(PC, Class)` 创建并永久缓存（`UIManagerSubsystem.cpp:82`）。

**为什么是问题**：Widget 的 `OwningPlayer` 在创建时绑定；一旦未来用 `OpenLevel`/无缝切换导致 PC 重建，缓存 Widget 仍指向旧 PC，取 RT / 绑定背包全部静默失败。

**怎么改**：UI 不直接取 PC，统一通过 UIManager 的 `GetLocalPC()`（每次实时查询）获取；或在 PC 重建时调用 `ReleaseAllWidgets()`（见 3.5）。

---

## 4. 性能

### [P1] 4.1 InteractComponent 每帧射线，无间隔、无状态门控、开启复杂碰撞

**现象**（`Source/Exhibit/Private/Interactables/InteractComponent.cpp`）：

```cpp
UInteractComponent::UInteractComponent()
{
    PrimaryComponentTick.bCanEverTick = true;      // 没有 TickInterval
}
void UInteractComponent::TickComponent(...) { Super::TickComponent(...); TraceForInteractable(); }

bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_GameTraceChannel1, Params);
// Params 只 AddIgnoredActor(GetOwner())；bTraceComplex 默认 true（对静态网格使用复杂碰撞）
```

**为什么是问题**
- 展馆场景通常有大量高面数静态网格；`FCollisionQueryParams` 默认 `bTraceComplex = true`，命中检测会走复杂碰撞数据，比简单碰撞贵一个量级。
- 每帧一次射线在 60fps 下毫无必要：交互目标的变化频率是「人走动的频率」，10-20Hz 足够；且 UI 打开、主菜单、未 Possess 时完全不需要。
- 每帧还在做两次 `Cast<IInteractableInterface>`（`InteractComponent.cpp:127、133`），即使目标没变。

**怎么改**

```cpp
UInteractComponent::UInteractComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.05f;          // 20Hz
}

void UInteractComponent::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt, Type, Fn);
    if (!CanTrace()) return;
    TraceForInteractable();
}

bool UInteractComponent::CanTrace() const
{
    return OwnerCamera.IsValid() && IsValid(GetOwner()) && !IsModalUIOpen() && IsGamePlaying();
}

void UInteractComponent::TraceForInteractable()
{
    FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractTrace), /*bTraceComplex=*/false, GetOwner());
    Params.bReturnPhysicalMaterial = false;
    ...
}
```

进一步可选：用 `UWorld::AsyncLineTraceByChannel` 或「玩家移动超过阈值才重扫」进一步降频。

---

### [P1] 4.2 SceneCapture2D 在详情打开期间每帧渲染

**现象**（`InspectSystemComp.cpp:165-181、185-191`）：

```cpp
Comp->bAlwaysPersistRenderingState = true;
Comp->bCaptureEveryFrame = true;          // 详情打开期间每帧一次 SceneCapture
Comp->FOVAngle = 30.f;
...
void UInspectSystemComp::StopCapture() { if (Comp) Comp->bCaptureEveryFrame = false; }
```

**为什么是问题**：捕获画面只在「拖拽/滚轮」时变化，静止观看时每帧多一次完整场景渲染（含光照/后处理，即使 `ShowOnlyActors` 只画一个物体，仍有相机设置、视图状态切换、RT 写入成本）。这是详情界面的主要 GPU 开销。

**怎么改**：改为「按需捕获」：

```cpp
// StartCapture
Comp->bCaptureEveryFrame = false;
Comp->bCaptureOnMovement  = false;
Comp->TextureTarget = PreviewRenderTarget;      // 512x512, RTF_RGBA8
Comp->CaptureScene();                            // 首帧

// RotateCamera / ZoomCamera / UpdateOrbitCamera 末尾
Comp->CaptureScene();                            // 只在相机变化时
```

RT 创建建议：

```cpp
PreviewRenderTarget = NewObject<UTextureRenderTarget2D>(this);
PreviewRenderTarget->RenderTargetFormat = RTF_RGBA8;
PreviewRenderTarget->ClearColor = FLinearColor::Transparent;
PreviewRenderTarget->InitAutoFormat(512, 512);
PreviewRenderTarget->UpdateResourceImmediate(true);
```

另外 `PPS.IndirectLightingIntensity = 5.0f`（180-181 行）与 `FOVAngle = 30`（170 行）是硬编码魔法数，建议提到 `UInspectCaptureSettings`（DataAsset）里。

---

### [P1] 4.3 每个展品一个 WidgetComponent（Screen 空间）

**现象**（`Source/Exhibit/Private/Interactables/InteractableActorBase.cpp:31-45`）：

```cpp
InteractableWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractableWidget"));
InteractableWidget->SetWidgetSpace(EWidgetSpace::Screen);
InteractableWidget->SetDrawSize(FVector2D(500.f, 100.f));
InteractableWidget->SetRelativeScale3D(FVector(0.3f, 0.3f, 0.3f));
InteractableWidget->SetVisibility(false);
```

**为什么是问题**
- 每个展品在关卡里都有一个 `UWidgetComponent` + 一个 UUserWidget 实例，Screen 空间的 Widget 会进 Slate 绘制树（即使 Hidden 也有 Tick/属性同步开销）；展品上百时内存与渲染线程负担明显。
- 每个提示 Widget 通过 `GetWidget()` 懒创建（`InteractableActorBase.cpp:156`），第一次靠近才创建，产生首次交互卡顿。
- 提示内容（名称/类型）只有当前准星目标需要显示，绝大多数 Widget 常驻纯属浪费。

**怎么改**：改为**单实例 HUD 提示**，由交互系统驱动：

```cpp
// HUD 里一个 UUI_InteractPromptWidget，由 UI 子系统持有
void UUIManagerSubsystem::ShowInteractPrompt(const FText& ExhibitName, const FText& Verb);

// InteractComponent 在焦点变化时广播
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnInteractFocusChanged, AActor* /*New*/, AActor* /*Old*/);
FOnInteractFocusChanged OnFocusChanged;
```

展品上只保留 `USphereComponent` 或干脆用网格本身作为交互碰撞（省掉 WidgetComponent 与额外 DrawCall）。若一定要 3D 空间提示（某些展品需要「头顶浮字」），用对象池只给「视野内最近 N 个」分配 WidgetComponent。

---

### [P1] 4.4 背包每次打开重建 16 个槽位并同步加载图标

**现象**
- `ExhibitPlayerController.cpp:98-104` 每次打开背包都 `PushUI` + `BindInventoryComp`。
- `UI_InventoryWidget.cpp:12-30` → `RefreshAllSlots()`：`ItemContainer->ClearChildren()` + 循环 `CreateWidget` 16 次（58-96 行）。
- `UI_InventorySlot.cpp:24` 每个槽位 `ItemData->ItemIcon.LoadSynchronous()`。

**为什么是问题**：打开背包是高频操作；每次重建 16 个 UUserWidget（含 Slate 控件树构建）+ 每位物品同步加载贴图，是明显的卡顿来源；`ClearChildren` 会销毁上一批控件，产生 GC 垃圾。

**怎么改**：槽位只创建一次，刷新只改数据：

```cpp
void UUI_InventoryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (AllSlots.Num() == 0) BuildSlots();      // 只建一次（或首次 Bind）
}
void UUI_InventoryWidget::RefreshFromInventory()
{
    for (int32 i = 0; i < AllSlots.Num(); ++i)
        AllSlots[i]->SetItemData(BoundInventory && i < BoundInventory->Num() ? BoundInventory->GetItemAt(i) : nullptr);
}
```

图标改为异步加载 + 缓存：

```cpp
FStreamableManager& Mgr = UAssetManager::GetStreamableManager();
Mgr.RequestAsyncLoad(ItemData->ItemIcon.ToSoftObjectPath(),
    FStreamableDelegate::CreateUObject(this, &UUI_InventorySlot::OnIconLoaded), 0, false, false);
```

---

### [P1] 4.5 9 处 `LoadSynchronous` 分散在运行时高频路径

**现象**（grep 结果）：

| 位置 | 调用 |
|---|---|
| `InteractableActorBase.cpp:95、105、129、143` | DataAsset / StaticMesh 同步加载（每展品 BeginPlay） |
| `AudioMusicSubsystem.cpp:188` | 切歌时同步加载 |
| `AudioSFXSubsystem.cpp:31、63、72` | 交互音效/脚步/UI 点击每次同步加载 |
| `UI_InventorySlot.cpp:24` | 每个槽位同步加载图标 |

**为什么是问题**：同步加载会阻塞 GameThread，最坏情况是「首次交互卡 100ms+」「展馆加载时每件展品一次磁盘 IO」「打开背包一次加载 16 张贴图」。展馆项目展品多、音频多，这会在低配机/机械硬盘放大成明显卡顿。

**怎么改**：音频在 Loading 阶段统一预载，运行时只取已加载对象：

```cpp
void UAudioSFXSubsystem::Preload(const USoundConfigDataAsset* Config)
{
    TArray<FSoftObjectPath> Paths = { Config->FootstepSound.ToSoftObjectPath(),
                                      Config->InteractSound.ToSoftObjectPath(),
                                      Config->UIClickSound.ToSoftObjectPath() };
    UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths,
        FStreamableDelegate::CreateUObject(this, &UAudioSFXSubsystem::OnPreloadDone));
}
```

展品数据由注册表（见 5.3）在 Loading 阶段批量异步加载；图标改为异步加载 + 占位图，或做成小图集。

---

### [P1] 4.6 音量滑条每帧写 ini

**现象**（`UI_AudioSettings.cpp:99-112` → `AudioMusicSubsystem.cpp:152-160` → `ExhibitGameUserSettings.cpp:29-33`）：

```cpp
void UUI_AudioSettings::OnMusicVolumeChanged(float Value)
{
    if (MusicSubsystem) MusicSubsystem->SetVolume(Value);     // 内部 ApplyAndSave()
    ...
}
void UExhibitGameUserSettings::ApplyAndSave() { ApplySettings(false); SaveSettings(); }
```

**为什么是问题**：UMG `Slider::OnValueChanged` 在拖动时每帧触发，等于每帧 `ApplySettings + SaveSettings`（写 `GameUserSettings.ini`、可能触发分辨率/画质应用），造成磁盘 IO 与卡顿；SSD 上不明显，机械硬盘/主机上会掉帧。

**怎么改**：区分「应用」与「保存」，只在交互结束时保存：

```cpp
MusicVolumeSlider->OnValueChanged.AddUniqueDynamic(this, &UUI_AudioSettings::OnMusicVolumeChanged);
MusicVolumeSlider->OnMouseCaptureEnd.AddUniqueDynamic(this, &UUI_AudioSettings::OnMusicVolumeCommitted);

void UUI_AudioSettings::OnMusicVolumeChanged(float V) { Settings->SetMusicVolume(V, /*bSave=*/false); }
void UUI_AudioSettings::OnMusicVolumeCommitted()      { Settings->SaveAudioSettings(); }
```

---

### [P2] 4.7 Loading Widget 每帧 `SetText` + `SetPercent`

**现象**（`UI_Loading.cpp:25-45`）：`NativeTick` 里 `SetPercent` + `FString::Printf` + `FText::FromString` + `SetText`。

**为什么是问题**：加载期本身就是性能敏感期（后台在流送），每帧构造 FText/重排文本仍有开销；百分比整数变化才需要更新。

**怎么改**：缓存上次整数百分比，只有变化才 `SetText`。

---

### [P2] 4.8 `GetAllActorsOfClass` 遍历整个关卡找 SceneCapture

**现象**（`InspectSystemComp.cpp:22-30、193-205`）：`BeginPlay` 与首次 `BeginInspect` 都调用 `UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASceneCapture2D::StaticClass(), FoundActors)`。

**为什么是问题**：遍历是 O(关卡 Actor 数)，且取 `[0]` 语义不确定（关卡里可能不止一个 SceneCapture2D）。

**怎么改**：见 3.2，由组件自建捕获 Actor，或用 `TActorIterator` 精确匹配 Tag。

---

### [P2] 4.9 空 Tick / 空回调仍在编译与注册

**现象**：`AExhibitCharacter::Tick`（`ExhibitCharacter.cpp:65-68`）空实现但 `bCanEverTick=false`；`AInteractableActorBase::Tick`（`InteractableActorBase.cpp:73-76`）空实现；`OnSphereBeginOverlap/OnSphereEndOverlap`（199-214 行）空实现但仍绑定（`BeginPlay:64-65`）；`UInventoryComp::BeginPlay`（`InventoryComp.cpp:14-17`）空实现。

**为什么是问题**：死代码增加阅读成本，空委托绑定每次 Overlap 仍有调用开销，也误导后来者以为这里有逻辑。

**怎么改**：删除空 Tick override 与空回调；若为将来扩展保留，用注释说明并保持 `bCanEverTick=false`。

---

### [P2] 4.10 背包 `HandleItemAdded` 线性查找，且不做堆叠

**现象**（`UI_InventoryWidget.cpp:115-171`）：`FindEmptySlot` 遍历 16 个槽；`FindSlotWithItem` 按 UObject 指针比较；重复拾取同一物品会产生多个槽位。

**为什么是问题**：规模小时不明显，但「同物品不堆叠」是数据模型问题：后期做「收集数量/展品图鉴」时没有 `Count` 概念。

**怎么改**：数据层用 `TMap<FName /*ItemId*/, int32 /*Count*/>` 或 `TArray<FExhibitInventoryEntry>`，UI 只负责渲染；`HandleItemAdded` 只更新受影响的槽。

---

## 5. 架构缺口

### [P0] 5.1 存档/读档是空壳，且与背包、展品状态完全无联动

**现象**
- `Source/Exhibit/Private/SaveGame/SaveGameSubsystem.cpp:11-27`：

```cpp
bool USaveGameSubsystem::SaveGame(int32 SlotIndex) { return false; }
UExhibitSaveGame* USaveGameSubsystem::LoadGame(int32 SlotIndex) { return nullptr; }
void USaveGameSubsystem::DeleteSlot(int32 SlotIndex) {}
TArray<int32> USaveGameSubsystem::GetAllSlots() const { return {}; }
```

- `Source/Exhibit/Public/SaveGame/ExhibitSaveGame.h:13-17` 只有 `SaveVersion` 和 `SaveSlotName`，没有任何玩法数据。
- 全项目**没有任何地方调用** `SaveGameSubsystem`（grep 仅命中自身）。
- 背包 `UInventoryComp` 没有序列化接口，存的是 `UItemDefinitionDataAsset*` 运行时指针（见 3.1），本质不可存。

**为什么是问题**：展馆体验的核心是「看了多少、发现了什么、收集了什么」，这些全部依赖存档；现在即使接上存档，也没有可存的数据模型（没有 ID、没有槽位元数据、没有版本迁移）。

**怎么改**（先做模型再做实现）
1) 定义存档数据模型（所有引用用 `FName` 稳定 ID）：

```cpp
USTRUCT()
struct FExhibitInventoryEntry
{
    GENERATED_BODY()
    UPROPERTY() FName ItemId;          // 来自注册表
    UPROPERTY() int32 Count = 0;
};

UCLASS()
class UExhibitSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 SaveVersion = 2;
    UPROPERTY() FDateTime SaveTimeUtc;
    UPROPERTY() FString MapName;
    UPROPERTY() FTransform PlayerTransform;
    UPROPERTY() FName CurrentHallId;
    UPROPERTY() TArray<FName> VisitedExhibitIds;
    UPROPERTY() TArray<FName> DiscoveredClueIds;
    UPROPERTY() TArray<FExhibitInventoryEntry> Inventory;
    UPROPERTY() TArray<FName> UnlockedDoorIds;
    UPROPERTY() double PlaySeconds = 0.0;
};
```

2) 子系统 API（异步 + 拷贝快照，避免把活对象交给存档线程）：

```cpp
UCLASS()
class USaveSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    bool  SaveToSlot(int32 SlotIndex, const UExhibitSaveGame* Snapshot);   // 内部 AsyncSaveGameToSlot
    bool  DoesSlotExist(int32 SlotIndex) const;
    void  AsyncLoadSlot(int32 SlotIndex, TFunction<void(UExhibitSaveGame*)> OnDone);
    bool  DeleteSlot(int32 SlotIndex);
    TArray<FExhibitSlotInfo> ListSlots() const;      // 存档时间、进度、缩略图
    UPROPERTY(BlueprintAssignable) FOnSaveCompleted OnSaveCompleted;
};
```

3) 版本迁移与校验：

```cpp
if (Save->SaveVersion < CurrentVersion) { MigrateSave(*Save); }
if (!ValidateSave(*Save, OutError)) { UE_LOG(LogExhibit, Error, TEXT("存档损坏: %s"), *OutError); }
```

同时给 `UInventoryComp` 增加 `CaptureState/RestoreState`，展品用 `VisitedExhibitIds` 驱动「已看过」标记。

---

### [P0] 5.2 线索系统数据设计完成但运行时为零接入

**现象**
- `Source/Exhibit/Public/Data/ClueDataAsset.h`（`ClueID/DisplayName/ClueType/Usage/ClueContent/CombineWithClues/CombinationResult`）与 `ClueData.h`（`EClueType/EClueUsage/FClueCombinationResult`）定义完整；
- 全项目 `grep` 结果：除自身文件外**零引用**；没有任何 Actor、UI、Subsystem 或 DataTable 使用 `UClueDataAsset`；
- `FClueCombinationResult::TriggerTag`（`ClueData.h:39-41`）设计为「关卡蓝图/Actor 通过它判断是否触发」，但没有任何监听方。

**为什么是问题**：这是展馆解谜玩法的核心，当前处于「有数据、无系统」状态；即使美术在编辑器里配好线索资产，玩家也永远发现不了/组合不了。越晚接入，越容易和存档、UI、交互三处设计打架。

**怎么改**：新增 `UClueSubsystem`（GameInstanceSubsystem）+ 注册表 + 事件：

```cpp
USTRUCT(BlueprintType)
struct FClueRegistryRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) FName ClueId;
    UPROPERTY(EditAnywhere) TSoftObjectPtr<UClueDataAsset> ClueAsset;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnClueDiscovered, FName, ClueId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnClueCombined, FName, A, FName, B, FClueCombinationResult, Result);

UCLASS()
class UClueSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;   // 加载 DT_Clues + 校验
    UPROPERTY(BlueprintAssignable) FOnClueDiscovered OnClueDiscovered;
    UPROPERTY(BlueprintAssignable) FOnClueCombined   OnClueCombined;

    UFUNCTION(BlueprintCallable) bool DiscoverClue(FName ClueId, UObject* Source);
    UFUNCTION(BlueprintCallable) bool CombineClues(FName ClueIdA, FName ClueIdB, FClueCombinationResult& OutResult);
    UFUNCTION(BlueprintPure) bool IsDiscovered(FName ClueId) const;
    UFUNCTION(BlueprintPure) const TArray<FName>& GetDiscoveredClues() const;

private:
    UPROPERTY() TMap<FName, TObjectPtr<UClueDataAsset>> Registry;
    UPROPERTY() TSet<FName> Discovered;
};
```

接线点：展品数据增加 `TArray<TSoftObjectPtr<UClueDataAsset>> GrantsClues`，交互后 `DiscoverClue`；`UUI_ClueJournalWidget` 订阅刷新；`TriggerTag` 改为 `FGameplayTag`，通过事件总线广播，门/机关 Actor 订阅（见 5.4）。

---

### [P1] 5.3 没有数据表驱动的展品注册表

**现象**：展品是「关卡里手动摆放的 `AInteractableActorBase` 蓝图实例」，每个实例自己持有 `UDataTable* InteractableDataTable` + `FName ID`（`InteractableActorBase.h:36-40`），运行时自己 `FindRow` + 同步加载 + 复制资产（`InteractableActorBase.cpp:118-147`）。

**为什么是问题**
- 数据分散在每个 Actor 实例上：漏配 `InteractableDataTable` 就静默失效（只有 Warning，没有编辑器校验）；同一展品在不同关卡各配一份，必然漂移；
- 无法做「展品清单/完成度/搜索/导览路线」，因为系统不知道项目里到底有多少件展品；
- 无法在 Loading 阶段统一预加载（每件展品自己懒加载）。

**怎么改**：单一 `DT_Exhibits` + 注册子系统：

```cpp
USTRUCT(BlueprintType)
struct FExhibitDefinitionRow : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) FName ExhibitId;
    UPROPERTY(EditAnywhere) TSoftObjectPtr<UItemDefinitionDataAsset> Item;
    UPROPERTY(EditAnywhere) TSoftObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(EditAnywhere) TSoftObjectPtr<UClueDataAsset> GrantsClue;
    UPROPERTY(EditAnywhere) FGameplayTag HallTag;
    UPROPERTY(EditAnywhere) FText CuratorNote;
};

UCLASS()
class UExhibitRegistrySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    bool LoadRegistry();                                    // Loading 阶段异步加载 + 校验
    const FExhibitDefinitionRow* FindExhibit(FName ExhibitId) const;
    UFUNCTION(BlueprintPure) TArray<FName> GetAllExhibitIds() const;
};
```

`AInteractableActorBase` 只保留 `FName ExhibitId`（EditInstanceOnly）+ 在 `BeginPlay` 里向注册表取数据；编辑器用 `PostEditChangeProperty` 校验 ID 是否存在（放进 `#if WITH_EDITOR`，见 6.1），并在 `IsDataValid` 中报错。

---

### [P1] 5.4 没有 GameplayTag / 事件总线，子系统靠 hard include 互相调用

**现象**：`UIManagerSubsystem.h:7`、`AudioMusicSubsystem.h:7`、`LevelTransitionSubsystem.cpp:5` 都 `#include "GameFlowSubsystem.h"`；`InteractableActorBase.cpp:8-11` 同时 include PC、SFX、UI、Data；`InspectSystemComp.cpp:9-11` 同时 include UIManager、DataAsset、DetailWidget。

**为什么是问题**：每加一个「响应某事件」的系统（成就、统计、导览、线索），就要在事件源加一个 include + 一次 `GetSubsystem`；模块边界逐渐消失，编译时间与耦合同时增长。

**怎么改**：引入 GameplayTags + 轻量事件总线（不一定要上 GAS）：

```cpp
// ExhibitGameplayTags.h
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Exhibit_State_Playing);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Exhibit_Interact_Inspect);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Exhibit_Clue_Discovered);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Exhibit_Exhibit_Visited);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_UI_Stack_Changed);

// UExhibitEventBus（GameInstanceSubsystem）
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnExhibitEvent, FGameplayTag, EventTag, UObject*, Source, FExhibitEventPayload, Payload);
UPROPERTY(BlueprintAssignable) FOnExhibitEvent OnEvent;
void Broadcast(FGameplayTag Tag, UObject* Source, const FExhibitEventPayload& Payload);
```

Build.cs 增加 `"GameplayTags"`；状态机、交互、线索、存档都通过 Tag 通信，彼此不再 include。蓝图也能直接监听，方便策划做「发现线索→开门」。

---

### [P1] 5.5 Enhanced Input 的 UI 上下文未切换（输入穿透）

**现象**
- `ExhibitPlayerController.cpp:29-35`：BeginPlay 时 `Subsystem->AddMappingContext(UIContext, 10)`，**从不移除**；`AExhibitCharacter::BeginPlay` 也永久加入角色 `DefaultContext`（priority 0，`ExhibitCharacter.cpp:53-60`）。
- `UIManagerSubsystem::UpdateInputMode`（`UIManagerSubsystem.cpp:188-205`）只切 `bShowMouseCursor` 与 `FInputModeGameAndUI`，没有 `SetIgnoreMoveInput/SetIgnoreLookInput`，也没有 `SetWidgetToFocus`。
- 只有详情/背包主动禁了移动与视角（`InspectSystemComp.cpp:38-45`、`ExhibitPlayerController.cpp:94-96`），**设置界面没有**：ESC 打开设置后角色仍能走动、鼠标仍能转视角。

**为什么是问题**：这是玩家能直接感知的 bug，也是输入系统设计缺位的表现：没有「输入模态」概念，每个 UI 各自记得禁/恢复，必然漏。

**怎么改**：上下文按模态切换 + 输入路由统一管理：

```cpp
void UInputRouterSubsystem::ApplyMode(EInputMode Mode)
{
    UEnhancedInputLocalPlayerSubsystem* Input = ...;
    Input->RemoveMappingContext(IMC_Gameplay);
    Input->RemoveMappingContext(IMC_UI);
    switch (Mode)
    {
    case EInputMode::Gameplay:
        Input->AddMappingContext(IMC_Gameplay, 0);
        PC->SetInputMode(FInputModeGameOnly());
        PC->SetIgnoreMoveInput(false); PC->SetIgnoreLookInput(false);
        PC->bShowMouseCursor = false;
        break;
    case EInputMode::UI:
        Input->AddMappingContext(IMC_UI, 10);
        FInputModeUIOnly UiMode;
        UiMode.SetWidgetToFocus(FocusWidget->TakeWidget());
        PC->SetInputMode(UiMode);
        PC->SetIgnoreMoveInput(true); PC->SetIgnoreLookInput(true);
        PC->bShowMouseCursor = true;
        break;
    }
}
```

关键点：`IMC_Gameplay` 只在 Playing 且无模态时存在；这样即使忘记禁输入，移动/视角也不会触发（比事后 `SetIgnore*` 更可靠）。

---

### [P1] 5.6 设置系统分散：自定义 UserSettings 与引擎 UserSettings 两套入口

**现象**
- 音频走 `UExhibitGameUserSettings`（`config = GameUserSettings`，Config/DefaultEngine.ini:91 已配 `GameUserSettingsClassName`），直接 `ApplyAndSave`；
- 视频走 `GEngine->GetGameUserSettings()` 基类（`UI_VideoSettings.cpp:13、63、81、89、96`），手写分辨率列表，并在每次变更后 `ApplySettings(false)+SaveSettings()`（94-99 行）；
- 两套代码各自读写同一份 ini，但互不知情。

**为什么是问题**：视频设置里 `SetFullscreenMode` 与 `SetScreenResolution` 的顺序、`CurrentWindowMode` 缓存（`UI_VideoSettings.h:36`）与引擎状态可能不一致；两套设置类将来必然分叉，也无法做「恢复默认/一键应用/画质档位」。

**怎么改**：统一到 `UExhibitGameUserSettings` + `UExhibitSettingsSubsystem`：所有设置项都在自定义类里，提供 Apply/Save 分离；`UI_VideoSettings` 只读下拉框 → 调 SettingsSubsystem，不再直接碰 `GEngine`。

---

### [P1] 5.7 错误处理与可观测性缺失

**现象**
- 全项目 `UE_LOG(LogTemp, ...)`（grep 数十处），没有自定义日志分类；
- 关键失败点静默 return：`UIManagerSubsystem.cpp:72、84`；`ExhibitGameMode.cpp:74、77`；`InspectSystemComp.cpp:125`；
- `GEngine->GetGameUserSettings()`、`GetGameInstance()->GetWorld()` 直接解引用（`UI_VideoSettings.cpp:13`、`LevelTransitionSubsystem.cpp:35`）；
- 界面启动时打印 `AddOnScreenDebugMessage`（`ExhibitCharacter.cpp:51`、`InteractComponent.cpp:29`）。

**为什么是问题**：出问题时无法按系统过滤日志；打包版本里屏幕调试信息直接暴露给玩家；空指针解引用在真机上表现为无堆栈崩溃。

**怎么改**

```cpp
DECLARE_LOG_CATEGORY_EXTERN(LogExhibit,      Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogExhibitFlow,  Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogExhibitUI,    Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogExhibitAudio, Log, All);
```

对所有「获取不到 → 后面会静默失效」的路径用 `UE_LOG(LogExhibit, Error/Warning)` + `ensureMsgf`；玩家可感知的失败（如 Loading 失败）给 UI 提示；屏幕调试信息包 `#if !UE_BUILD_SHIPPING`。

---

### [P2] 5.8 没有暂停/返回主菜单/重开流程，`Paused` 是死枚举

**现象**：`EGameFlowState::Paused`（`GameFlowSubsystem.h:16`）只在 `CanSwitchTo`（`GameFlowSubsystem.cpp:103`）出现；没有任何 `SwitchState(Paused)` 调用；ESC 打开设置不暂停游戏；没有 `MainMenu` 的返回入口。

**为什么是问题**：展馆项目通常需要「暂停/继续/回主菜单/退出」；`Paused` 形同虚设，且设置界面不暂停会让玩家在菜单后继续走动（5.5）。

**怎么改**：把「设置」与「暂停」拆开：`Paused` 状态由 `UInputRouterSubsystem` 请求，`GameFlowSubsystem` 负责 `SetGamePaused` + 暂停菜单；主菜单增加「继续/返回主菜单」路径并清理运行时状态。

---

### [P2] 5.9 文本没有走本地化管线

**现象**：硬编码中文字符串遍布：`UI_Loading.h:37-41`（三条提示）、`UI_ExhibitDetailWidget.cpp:41-47、60`（`类型:物品/文物`、`ESC退出`）、`UI_InventorySlot.cpp:41-47`（`工具/文物/未知`，与详情 Widget 重复）、`InteractableActorBase.cpp:176`、`PickableItem.cpp:32`（`可观看/可拾取`）。

**为什么是问题**：展馆面向公众，多语言是常见需求；`FText::FromString` 绕开本地化收集，后期要全项目搜字符串。

**怎么改**：UI 文本用 `FText` 资产属性或 StringTable：`FText::FromStringTable("/Game/Localization/ST_Exhibit", "Loading.Hint.01")`；枚举→文本用 `UEnum::GetDisplayNameTextByValue`（`EClueType` 已有 DisplayName 元数据，`EItemType` 应补 `BlueprintType`）。

---

### [P2] 5.10 没有自动化测试 / CI 门禁

**现象**：项目无 `Tests` 目录、无 `IMPLEMENT_SIMPLE_AUTOMATION_TEST`、无冒烟脚本；唯一构建目标是 `ExhibitEditor`（AGENTS.md 只写 Editor 编译）。

**为什么是问题**：本报告的 P0（Shipping 编译失败、软锁、启动竞态）都可以用「自动化冒烟 + 一次 Shipping 构建」提前拦住。

**怎么改**：最小测试集：`FExhibitFlowSmoke`（状态迁移）、`FExhibitSaveTest`（Save→Load 字段一致）、`FExhibitClueTest`（发现/组合幂等）；CI 增加 `Build.bat Exhibit Win64 Shipping`。

---

### [P2] 5.11 没有展品完成度 / 统计 / 收集反馈

**现象**：`UItemDefinitionDataAsset` 与 `AInteractableActorBase` 都没有「已查看」标记；`UUI_HUDWidget` 只有准星（`UI_HUDWidget.h:21-24`）。

**为什么是问题**：展馆体验的长期驱动是收集与完成度；这层数据与线索、存档同源，越晚做越难补。

**怎么改**：`UExhibitProgressSubsystem` 基于注册表统计 `VisitedExhibitIds / DiscoveredClueIds` 并广播进度；HUD 显示完成度；存档直接序列化这两个集合（5.1）。

---

### [P2] 5.12 线索组合规则没有导入期校验

**现象**：`ClueDataAsset.h:47-49` 的 `CombineWithClues` 是裸 `TArray<FName>`，没有唯一性/存在性校验；组合结果是单向声明（A 声明和 B 组合，B 未声明和 A 组合时行为未定义）。

**为什么是问题**：数据量上来后（几十条线索），悬空 ID、单向组合、重复组合结果会变成难查的玩法 bug。

**怎么改**：`UClueDataAsset::IsDataValid` 校验 `CombineWithClues` 中的 ID 均存在；`Usage == Combination` 时必须有 `CombinationResult`；注册表加载时构建「无序对」`TPair<FName,FName>` 并检查冲突/重复，冲突 `UE_LOG(Error)`。建议把组合规则集中到 `DT_ClueCombinations`，便于策划批量维护。

---

## 6. UE 规范与构建偏差

### [P0] 6.1 `PostEditChangeProperty` 实现未包 `#if WITH_EDITOR` → Game/Shipping 编译失败

**现象**
- 声明被保护（`Source/Exhibit/Public/Interactables/InteractableActorBase.h:55-57`）：

```cpp
#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
```

- 实现却没有（`Source/Exhibit/Private/Interactables/InteractableActorBase.cpp:78-116`）：

```cpp
void AInteractableActorBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);   // 基类成员在非编辑器构建中不存在
    ...
}
```

**为什么是问题**：`AActor::PostEditChangeProperty` 本身也在 `WITH_EDITOR` 里声明。Game/Shipping 目标（`WITH_EDITOR=0`）编译时成员函数未声明 → 编译错误。当前团队只构建 `ExhibitEditor`，问题被掩盖，**任何一次打包都会失败**。

**怎么改**：

```cpp
#if WITH_EDITOR
void AInteractableActorBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);
    if (!PropertyChangedEvent.Property) return;
    if (PropertyChangedEvent.Property->GetFName() != GET_MEMBER_NAME_CHECKED(AInteractableActorBase, ExhibitId)) return;
    ValidateAndRefreshFromRegistry();     // 编辑器下刷新预览
}
#endif
```

并把「打包 Shipping」加入 CI/每日构建（见 5.10）。

---

### [P1] 6.2 缺显式 include / 前置声明，依赖 unity 构建与传递包含

**现象**
- `Source/Exhibit/Public/Data/SoundConfigDataAsset.h:18-25` 使用 `TSoftObjectPtr<USoundBase>`，但文件内**没有** `class USoundBase;`（对比 `ExhibitGameInstance.h:12` 是有的）。
- `GameFlowSubsystem.h:60`、`LevelTransitionSubsystem.h:56` 使用 `FTSTicker::FDelegateHandle`，但两个头文件都**没有** `#include "Containers/Ticker.h"`（grep 全项目 0 次 `Ticker.h`）。

**为什么是问题**：这两处目前能编译，靠的是 unity 构建里其他 .cpp 的 include 顺序 / 引擎 PCH 的传递包含。关闭 unity（`bUseUnityBuild=false`）、做 IWYU 清理或升级引擎时会出现「没改动却编译失败」。

**怎么改**：

```cpp
// SoundConfigDataAsset.h
class USoundBase;                      // 补前置声明
// GameFlowSubsystem.h / LevelTransitionSubsystem.h
#include "Containers/Ticker.h"         // 补显式包含
```

并建议每周跑一次 `-NoUnity` 构建，作为「头文件自洽性」体检。

---

### [P1] 6.3 头文件依赖过重 / 方向不合理

**现象**

| 文件 | 问题 include | 说明 |
|---|---|---|
| `ExhibitGameInstance.h:7-8` | `UI_HUDWidget.h`、`UI_ExhibitDetailWidget.h`、`UI_SettingsWidget.h` | 只需要 `TSubclassOf<>`，前置声明即可 |
| `ExhibitGameMode.h:6-8` | `Core/ExhibitCharacter.h`、`GameFlowSubsystem.h` | Character 只需前置声明；Flow 头是为了 `EGameFlowState`（可下沉枚举） |
| `UI_ExhibitDetailWidget.h:7` | `Engine/TextureRenderTarget2D.h` | Widget 头不需要 RT 完整类型 |
| `ExhibitCharacter.h:8` | `EnhancedInputSubsystems.h` | 只在 .cpp 用到，头里只需 `InputActionValue.h` |

**为什么是问题**：`ExhibitGameInstance.h` 被多个子系统 .cpp 间接包含，它拖着三个 Widget 头 → 改任一 Widget 头会触发大规模重编译。此外 `ExhibitGameMode.h` 里先 include `ExhibitCharacter.h` 又前置声明 `class AExhibitCharacter;`（11 行），自相矛盾。

**怎么改**：头文件只放前置声明，include 下沉到 .cpp：

```cpp
// ExhibitGameInstance.h
class UUI_HUDWidget; class UUI_ExhibitDetailWidget; class UUI_SettingsWidget;
class UUI_MainMenu;   class UUI_Loading;           class UUI_InventoryWidget;

// ExhibitCharacter.h
#include "InputActionValue.h"
// EnhancedInputSubsystems.h 移到 .cpp
```

---

### [P1] 6.4 Build.cs 依赖治理问题

**现象**（`Source/Exhibit/Exhibit.Build.cs:11-13`）：

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore",
    "EnhancedInput", "Slate", "SlateCore", "UMG", "Kismet" });
PrivateDependencyModuleNames.AddRange(new string[] { "AnimGraphRuntime", "ApplicationCore" });
```

**为什么是问题**
- `Kismet` 在 UE 里是 **Editor 模块**（`Engine/Source/Editor/Kismet`）；放进 Runtime 模块的 Public 依赖，编辑器目标能解析，但 Game/Shipping 目标会因「依赖编辑器模块」或找不到模块而失败。项目代码不需要它：`UGameplayStatics/UKismetSystemLibrary` 在 `Engine`，`UKismetAnimationLibrary` 在 `AnimGraphRuntime`。
- `Slate/SlateCore/UMG` 是 UI 实现细节，按 IWYU 应进 Private。
- `ApplicationCore` 在代码里没有任何使用。
- 缺少将来必用的 `GameplayTags`（见 5.4）、`DeveloperSettings`（见 2.1）。

**怎么改**：

```csharp
PublicDependencyModuleNames.AddRange(new [] {
    "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
    "UMG", "GameplayTags", "DeveloperSettings"
});
PrivateDependencyModuleNames.AddRange(new [] {
    "Slate", "SlateCore", "AnimGraphRuntime"
});
```

（`Kismet` 删除；`ApplicationCore` 删除。）

---

### [P1] 6.5 BlueprintNativeEvent 调用方式不统一 + 接口函数冗余

**现象**
- 直接调 `*_Implementation`（`PickableItem.cpp:20`）：`HideWidget_Implementation();` —— 绕过接口分发，蓝图/子类对 `HideWidget` 的覆盖不会执行。
- 接口同时定义了 `ShowWidget/HideWidget` 与 `OnShowWidget/OnHideWidget`（`InteractableInterface.h:26-39`），后两个**全项目零调用**。
- `ShowWidget/HideWidget` 语义上是「内部表现」，却做成了 `BlueprintNativeEvent` 公共接口。

**为什么是问题**：接口有 5 个函数、真正使用的只有 3 个；`OnShowWidget/OnHideWidget` 是死 API；直接调 `_Implementation` 让「接口 = 契约」失效。

**怎么改**：C++ 侧调用统一走 `IInteractableInterface::Execute_HideWidget(this)`（`InteractComponent.cpp:141/148` 是正确写法，`PickableItem` 要对齐）；删除 `OnShowWidget/OnHideWidget`；若只有 C++ 调用方，可改为纯 C++ 虚接口 + BlueprintImplementableEvent 钩子：

```cpp
class IInteractable
{
public:
    virtual void OnInteract(AActor* Interactor) = 0;
    virtual void OnFocusBegin() = 0;
    virtual void OnFocusEnd() = 0;
};
```

---

### [P1] 6.6 Actor 未显式设置 RootComponent，组件层级倒置

**现象**（`InteractableActorBase.cpp:16-56`）：

```cpp
ExhibitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExhibitMesh"));
SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
SphereComponent->SetupAttachment(RootComponent);   // RootComponent 此时为 nullptr
ExhibitMesh->SetupAttachment(SphereComponent);      // 网格挂在碰撞球下
InteractableWidget->SetupAttachment(SphereComponent);
```

**为什么是问题**：`AActor::RootComponent` 在构造函数里默认是 `nullptr`，项目从未赋值。`SetupAttachment(nullptr)` 不会建立层级，三个组件是否成为根/是否随 Actor 变换移动取决于引擎注册顺序，属于未定义行为；「静态网格是碰撞球的子节点」也是层级倒置。这会导致编辑器里移动 Actor 时组件行为不一致、`GetActorLocation` 与组件世界位置关系错乱。

**怎么改**：

```cpp
AInteractableActorBase::AInteractableActorBase()
{
    ExhibitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExhibitMesh"));
    RootComponent = ExhibitMesh;                    // 显式根

    SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
    SphereComponent->SetupAttachment(RootComponent); // 碰撞球作为子节点

    InteractableWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractableWidget"));
    InteractableWidget->SetupAttachment(RootComponent);
}
```

---

### [P1] 6.7 把 Trace Channel 当 Object Type 使用，且硬编码 `ECC_GameTraceChannel1`

**现象**（`InteractableActorBase.cpp:48-54`、`InteractComponent.cpp:92-98`）：

```cpp
SphereComponent->SetCollisionObjectType(ECC_GameTraceChannel1);     // 这是 Trace Channel，不是 Object Channel
SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
SphereComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
...
LineTraceSingleByChannel(..., ECC_GameTraceChannel1, Params);
```

（`Config/DefaultEngine.ini:148` 把该通道定义为 `bTraceType=True, bStaticObject=False, Name="Interact"`）

**为什么是问题**：`SetCollisionObjectType` 要求 Object Channel（WorldStatic/Pawn/WorldDynamic 或自定义 Object 通道），传 Trace 通道属于语义错误；同时 `ECC_GameTraceChannel1` 是魔法数字，项目设置里增删通道顺序就会错位。

**怎么改**：新增专用 Object 通道（`ECC_GameTraceChannel2`，`bTraceType=False, bStaticObject=True, Name="Interactable"`）；统一常量：

```cpp
namespace ExhibitCollision
{
    constexpr ECollisionChannel InteractObject = ECC_GameTraceChannel2;   // Object
    constexpr ECollisionChannel InteractTrace  = ECC_GameTraceChannel1;   // Trace
}
```

球体设为 `InteractObject`，射线仍用 `InteractTrace`（或直接 Trace `InteractObject`），启动时校验通道名匹配。

---

### [P2] 6.8 `SetIsPlay(bool&)` 输出参数式 API 与 `Pause` 逻辑错误

**现象**（`AudioMusicSubsystem.h:49`、`AudioMusicSubsystem.cpp:121-127、178-182`）：

```cpp
bool SetIsPlay(bool& bInPlay);          // 非 const 引用做出参，且返回同一值
void UAudioMusicSubsystem::Pause()
{
    if (AudioComponent) AudioComponent->SetPaused(SetIsPlay(bIsPlaying));   // 若未播放，会把 bIsPlaying 翻成 true 再"暂停"
}
```

**为什么是问题**：`bIsPlaying` 只在 `Pause()` 里被改，播放时从不置 `true`，暂停/恢复语义错乱（连按两次 Pause 状态不可预期）；出参式 API 违反 UE 命名/const 规范。

**怎么改**：

```cpp
bool IsPlaying() const { return bIsPlaying; }
void SetPaused(bool bPause) { bIsPlaying = !bPause; if (AudioComponent) AudioComponent->SetPaused(bPause); }
void TogglePause() { SetPaused(IsPlaying()); }
```

---

### [P2] 6.9 命名规范问题

| 位置 | 现状 | 建议 |
|---|---|---|
| `ExhibitCharacter.h:57` | `playCamera` | `CameraComponent`（成员 PascalCase） |
| `UI_QuitPanel.h:25、28` | `QUIT_Clicked`、`QUIT` | `OnQuitClicked`、`QuitButton` |
| `UI_AudioSettings.h:41-56` | `Next`、`Previous`、`Pause` | `NextTrackButton`、`PrevTrackButton`、`PauseButton` |
| `ItemData.h:47-52` | 非 UObject 的 `class ItemData` | 删除（死代码） |
| `InteractableActorBase.h:37` | `FName ID` | `ExhibitId`（与注册表对齐） |
| 全项目 | `UUI_*` Widget 前缀 | 统一为 `UExhibit*Widget`（Epic 风格） |

**为什么是问题**：命名不一致破坏可搜索性（`ID` 全项目几十处，无法 grep 定位）、蓝图变量名混乱、Review 成本升高。

**怎么改**：逐步重命名（Rename 可安全全项目替换），先做 `playCamera → CameraComponent`、`ID → ExhibitId`、`QUIT → QuitButton`。

---

### [P2] 6.10 UPROPERTY Category 命名不一致

**现象**：`Category = "debug"`（`InteractComponent.h:35`）、`"InteractableData | ID "`（`InteractableActorBase.h:36`，含尾空格）、`"UISubSystem | UI"`（`ExhibitGameInstance.h:31-38`）与 `"UI"`（40-47 行）并存、`"MusicSubSystem | Music"` / `"AudioSubsystem | Audio"` 两种拼写。

**为什么是问题**：Category 是编辑器属性面板的分组路径，尾空格/拼写不一致会生成重复分组（细节面板出现两个「ID」组），也影响蓝图节点分类。

**怎么改**：统一为 `Exhibit|<Domain>|<Sub>`，如 `Exhibit|Input`、`Exhibit|Interactable`、`Exhibit|UI|Widgets`、`Exhibit|Audio|Music`；一次性 grep 修正。

---

### [P2] 6.11 全项目 LogTemp 与打包版屏幕调试输出

**现象**：`grep "UE_LOG" Source` 结果全部是 `LogTemp`；`GEngine->AddOnScreenDebugMessage` 在 `ExhibitCharacter.cpp:51`、`InteractComponent.cpp:29`。

**为什么是问题**：`LogTemp` 无法按系统过滤/关闭，正式构建日志噪音大；屏幕消息在玩家机器上可见（展馆对外展示时是事故）。

**怎么改**：见 5.7 的 `LogExhibit*` 分类；屏幕调试统一包 `#if !UE_BUILD_SHIPPING` 或改 `UE_LOGFMT`。

---

### [P2] 6.12 `GEngine` 直接解引用

**现象**：`ExhibitGameUserSettings.cpp:4-7`、`UI_VideoSettings.cpp:13、63、81、89、96`：

```cpp
UExhibitGameUserSettings* UExhibitGameUserSettings::Get()
{
    return Cast<UExhibitGameUserSettings>(GEngine->GetGameUserSettings());   // GEngine 可能为空
}
```

**为什么是问题**：`GEngine` 在极早期可能为空；`Cast` 失败返回 null 后调用方多数没判空（`UI_VideoSettings.cpp:14` 直接 `UserSettings->GetFullscreenMode()`）。

**怎么改**：

```cpp
if (!GEngine) return nullptr;
UGameUserSettings* Base = GEngine->GetGameUserSettings();
UE_CLOG(!Base, LogExhibit, Error, TEXT("GameUserSettings 未创建（检查 DefaultEngine.ini: GameUserSettingsClassName）"));
return Cast<UExhibitGameUserSettings>(Base);
```

---

### [P2] 6.13 委托声明位置与 `UPROPERTY` 暴露运行时字段

**现象**：动态委托声明在 UCLASS 内部（`InventoryComp.h:39-46`）；详情 Widget 把运行时 RT 暴露成 `EditAnywhere`（`UI_ExhibitDetailWidget.h:49-50`）：

```cpp
UPROPERTY(EditAnywhere, Category = "Preview") TObjectPtr<UTextureRenderTarget2D> PreviewRenderTarget;
```

**为什么是问题**：委托宏在类内虽可编译，但不利于其他文件引用；`PreviewRenderTarget` 既接受蓝图配置又被代码覆盖（`UI_ExhibitDetailWidget.cpp:89`），形成双数据源（代码注释 63-65 行也承认「蓝图引用的旧资产已不适用」）。

**怎么改**：委托宏移到类外/独立头；`PreviewRenderTarget` 改为 `UPROPERTY(Transient, VisibleAnywhere)` 或删除，由 View 接口提供 getter。

---

### [P2] 6.14 枚举/结构体反射缺失

**现象**：`EItemType` 是 `UENUM()` 而非 `UENUM(BlueprintType)`（`ItemData.h:15`）；`FItemText` 是 `USTRUCT()` 无 `BlueprintType`，成员也无 `UPROPERTY`。

**为什么是问题**：蓝图无法读取 `Type`（C++ 里 switch，蓝图做不了）；无反射的结构体在反射系统里是空壳。

**怎么改**：

```cpp
UENUM(BlueprintType)
enum class EItemType : uint8
{
    Item          UMETA(DisplayName = "工具"),
    CulturalRelic UMETA(DisplayName = "文物")
};
```

类型→显示名统一用 `StaticEnum<EItemType>()->GetDisplayNameTextByValue((int64)Type)`，消除详情 Widget（`UI_ExhibitDetailWidget.cpp:38-50`）与背包槽（`UI_InventorySlot.cpp:38-50`）里的两份重复 switch。

---

### [P2] 6.15 `check()` / `CastChecked` 使用不当

**现象**：`ExhibitCharacter.cpp:21、36`：`check(playCamera != nullptr);`；`ExhibitCharacter.cpp:73`：`CastChecked<UEnhancedInputComponent>(PlayerInputComponent)`。

**为什么是问题**：`CreateDefaultSubobject` 失败在启动阶段就会崩溃，`check` 冗余；`CastChecked` 在输入组件不是 EnhancedInput 时直接 crash，而这时更合理的是 Error 日志 + return。配置错误应可诊断，而不是崩溃。

**怎么改**：删除冗余 check；关键 Cast 用 `Cast` + `ensureMsgf`：

```cpp
UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
if (!ensureMsgf(EIC, TEXT("PlayerInputComponent 不是 EnhancedInputComponent，检查 DefaultInput.ini"))) return;
```

---

## 7. 优先级路线图

### 7.1 本周必修（阻塞发布 / 可造成玩家失控）

| 序号 | 事项 | 关联条目 | 预估 |
|---|---|---|---|
| 1 | 修复 `PostEditChangeProperty` 条件编译，并跑通一次 `Exhibit Win64 Shipping` 构建 | 6.1 | 0.5 人日 |
| 2 | 修复详情/背包「先改状态后建 UI」的软锁：UI 创建失败不改状态；新增输入模态引用计数服务 | 2.2、1.3 | 1.5 人日 |
| 3 | 启动时序：Widget 类迁移到 `UExhibitUISettings`（UDeveloperSettings），流程在 `StartPlay` 启动并做 Fatal 校验；删除「重放广播」补丁 | 2.1、2.3 | 1 人日 |
| 4 | 输入模态统一：Playing 才挂 IMC_Gameplay，UI 打开切 UIOnly + SetIgnoreMove/Look；修掉设置界面的输入穿透 | 5.5、1.8 | 1.5 人日 |
| 5 | 建立 `FName ExhibitId` 数据契约 + `DT_Exhibits` 注册表骨架（先只做 ID 与查找） | 5.3、3.1 | 1.5 人日 |
| 6 | 存档 Schema（`UExhibitSaveGame v2`）+ `USaveSubsystem` 接口签名 + 跑通一次 Save/Load | 5.1 | 1 人日 |
| 7 | 线索系统 `UClueSubsystem` + `DT_Clues` 注册表 + `DiscoverClue` 最小闭环 | 5.2 | 1.5 人日 |
| 8 | 补 `SoundConfigDataAsset.h` 前置声明、`Ticker.h` 显式 include、Build.cs 移除 `Kismet` | 6.2、6.4 | 0.5 人日 |
| 9 | `InteractableActorBase` 根组件与碰撞通道修正 | 6.6、6.7 | 0.5 人日 |

> 说明：第 5/6/7 项本周只要求「契约 + 最小闭环」，完整功能放下个迭代。这三项是后续所有玩法的前置，越早定 ID/Schema 越省返工。

### 7.2 下个迭代（结构性改善）

| 事项 | 关联条目 |
|---|---|
| 交互链路改为事件总线（GameplayTags）驱动，移除 Actor→PC→Comp→UI 链 | 1.1、1.6、5.4 |
| InspectSystemComp 拆分：Session / 捕获相机 / 输入模态三分离 | 1.2、3.2、4.2 |
| Widget 缓存生命周期治理（失效 API / 状态复位 / PC 重建） | 3.5、2.6、3.10 |
| 存档完整实现（异步、版本迁移、槽位元数据）+ 背包/线索/已看展品接入 | 5.1、3.1、5.11 |
| Loading 失败/超时/真实进度 + 统一预加载 | 2.5、4.5 |
| 音频系统重构：单 AudioComponent、播完自动下一首、音量与设置解耦 | 3.8、1.7、4.6 |
| 设置系统统一到 `UExhibitGameUserSettings` + `UExhibitSettingsSubsystem`，视频设置迁移 | 5.6 |
| 单一 HUD 交互提示替代每展品 WidgetComponent；背包槽位复用 | 4.3、4.4 |
| 展品注册表驱动加载与编辑器校验（`IsDataValid`） | 5.3、5.12 |
| 日志分类 + 错误上报 + Shipping 调试输出清理 | 5.7、6.11 |

### 7.3 可延后（体验 / 健壮性增强）

| 事项 | 关联条目 |
|---|---|
| 暂停/返回主菜单/重开流程（`Paused` 状态落地） | 5.8 |
| 本地化（StringTable，替换硬编码中文） | 5.9 |
| 展品完成度/统计/图鉴 | 5.11 |
| 自动化冒烟测试 + Shipping 构建门禁 | 5.10、6.1 |
| 命名/Category/日志分类的批量规范化 | 6.9、6.10、6.11 |
| 接口重构（纯 C++ 虚接口 + BIE 钩子）、死代码清理 | 6.5、4.9、3.7 |
| 背包堆叠与排序、键盘导航 | 4.10 |

---

## 8. 建议新增的系统与落地顺序

### 8.1 目标架构（建议）

```
GameInstance
├── UExhibitSettingsSubsystem      // 唯一设置真值（音频/视频/画质），Apply/Save 分离
├── UExhibitUISubsystem            // 原 UIManager：UI 栈 + HUD + 加载页 + Widget 缓存 + 输入模态
├── UExhibitFlowSubsystem          // 原 GameFlow：状态机（MainMenu/Loading/Playing/Paused）
├── ULevelFlowSubsystem            // 原 LevelTransition：状态→关卡映射 + 失败/超时/真实进度
├── UExhibitEventBus               // GameplayTag 事件总线（替代跨子系统硬调用）
├── UExhibitRegistrySubsystem      // DT_Exhibits：展品/展厅/线索统一注册，Loading 期异步加载
├── UClueSubsystem                 // 线索发现/组合/触发
├── USaveSubsystem                 // 存档快照/槽位/版本迁移
├── UExhibitProgressSubsystem      // 已看展品/完成度/统计（存档的同源数据）
├── UAudioDirectorSubsystem        // 音乐/SFX/环境音统一调度（订阅设置与事件）
└── UInputRouterSubsystem          // 输入模态与 Enhanced Input 上下文切换

PlayerController
├── UInspectSession（UObject）      // 查看状态/轨道相机数学/RT（不碰 UI 与输入）
└── UInteractComponent             // 聚焦检测（20Hz）+ 事件广播（不知道 UI/背包存在）
```

### 8.2 落地顺序（依赖驱动）

1. **`FExhibitId` / `FClueId` 数据契约**（`FName` + 注册表行结构）：所有系统都依赖它，必须第一。
2. **`UExhibitRegistrySubsystem` + `DT_Exhibits`**：展品从「关卡摆放的 Actor 各自持有表格」变成「统一注册表 + Actor 只持 ID」。
3. **`UExhibitEventBus`（GameplayTags）**：把交互/线索/进度/UI 串起来，后续系统只订阅、不互相 include。
4. **`UClueSubsystem` + `DT_Clues`**：依赖注册表与事件总线；先做「发现」再做「组合」。
5. **`USaveSubsystem` + `UExhibitSaveGame v2`**：依赖第 1/2/4 步的 ID 与集合；完成后进度、线索、背包一次接通。
6. **`UExhibitUISubsystem` 输入模态 + `UInputRouterSubsystem`**：集中收口所有「禁移动/禁视角/切上下文」，删除散落在 PC 与 InspectComp 的成对调用。
7. **`UInspectSession` 拆分 + `UAudioDirectorSubsystem` + `UExhibitSettingsSubsystem`**：性能与体验层，最后做，因为它们依赖前面的边界已经清楚。
8. **`UExhibitProgressSubsystem`**：建立在（2）（4）（5）之上，几乎是纯展示层。

### 8.3 迁移策略（避免大爆炸重构）

- 每一步都保持「旧接口转发到新系统」，例如 `UUIManagerSubsystem::PushUI` 暂时保留，内部转到新 UISubsystem；
- 每完成一步，对增量跑一次冒烟（MainMenu→Loading→Playing→看展品→捡东西→存档→读档）；
- 优先级上「先止血（7.1）→ 再换数据契约（8.2 的第 1-3 步）→ 最后换 UI/输入/渲染实现」，避免同时动数据层与表现层。

---

## 附录 A：源码覆盖清单（全部 76 个文件 / 4906 行）

> 以下文件均已逐行通读；行数为当前磁盘版本统计。

```
   23  Source/Exhibit/Exhibit.Build.cs
    6  Source/Exhibit/Exhibit.h
    6  Source/Exhibit/Exhibit.cpp
   77  Source/Exhibit/Public/Core/ExhibitCharacter.h
  113  Source/Exhibit/Private/Core/ExhibitCharacter.cpp
   65  Source/Exhibit/Public/Core/ExhibitPlayerController.h
  135  Source/Exhibit/Private/Core/ExhibitPlayerController.cpp
   38  Source/Exhibit/Public/Core/ExhibitGameMode.h
   99  Source/Exhibit/Private/Core/ExhibitGameMode.cpp
   77  Source/Exhibit/Public/Core/Component/InspectSystemComp.h
  241  Source/Exhibit/Private/Core/Component/InspectSystemComp.cpp
   60  Source/Exhibit/Public/ExhibitGameInstance/ExhibitGameInstance.h
   87  Source/Exhibit/Private/ExhibitGameInstance/ExhibitGameInstance.cpp
   63  Source/Exhibit/Public/ExhibitGameInstance/SubSystem/GameFlowSubsystem.h
  139  Source/Exhibit/Private/ExhibitGameInstance/SubSystem/GameFlowSubsystem.cpp
   94  Source/Exhibit/Public/ExhibitGameInstance/SubSystem/UIManagerSubsystem.h
  313  Source/Exhibit/Private/ExhibitGameInstance/SubSystem/UIManagerSubsystem.cpp
   58  Source/Exhibit/Public/ExhibitGameInstance/SubSystem/LevelTransitionSubsystem.h
  158  Source/Exhibit/Private/ExhibitGameInstance/SubSystem/LevelTransitionSubsystem.cpp
   77  Source/Exhibit/Public/ExhibitGameInstance/SubSystem/AudioMusicSubsystem.h
  210  Source/Exhibit/Private/ExhibitGameInstance/SubSystem/AudioMusicSubsystem.cpp
   37  Source/Exhibit/Public/ExhibitGameInstance/SubSystem/AudioSFXSubsystem.h
   86  Source/Exhibit/Private/ExhibitGameInstance/SubSystem/AudioSFXSubsystem.cpp
   18  Source/Exhibit/Public/SaveGame/ExhibitSaveGame.h
    1  Source/Exhibit/Private/SaveGame/ExhibitSaveGame.cpp
   28  Source/Exhibit/Public/SaveGame/SaveGameSubsystem.h
   28  Source/Exhibit/Private/SaveGame/SaveGameSubsystem.cpp
   52  Source/Exhibit/Public/Data/ItemData.h
   12  Source/Exhibit/Private/Data/ItemData.cpp
   48  Source/Exhibit/Public/Data/ItemDefinitionDataAsset.h
   19  Source/Exhibit/Private/Data/ItemDefinitionDataAsset.cpp
   46  Source/Exhibit/Public/Data/ClueData.h
   55  Source/Exhibit/Public/Data/ClueDataAsset.h
    4  Source/Exhibit/Private/Data/ClueDataAsset.cpp
   26  Source/Exhibit/Public/Data/SoundConfigDataAsset.h
    4  Source/Exhibit/Private/Data/SoundConfigDataAsset.cpp
   53  Source/Exhibit/Public/Inventory/InventoryComp.h
   52  Source/Exhibit/Private/Inventory/InventoryComp.cpp
   41  Source/Exhibit/Public/Interactables/InteractableInterface.h
    7  Source/Exhibit/Private/Interactables/InteractableInterface.cpp
   52  Source/Exhibit/Public/Interactables/InteractComponent.h
  157  Source/Exhibit/Private/Interactables/InteractComponent.cpp
   79  Source/Exhibit/Public/Interactables/InteractableActorBase.h
  215  Source/Exhibit/Private/Interactables/InteractableActorBase.cpp
   24  Source/Exhibit/Public/Interactables/PickableItem.h
   33  Source/Exhibit/Private/Interactables/PickableItem.cpp
   34  Source/Exhibit/Public/Anim/CharAnim.h
   31  Source/Exhibit/Private/Anim/CharAnim.cpp
   20  Source/Exhibit/Public/AnimNotify/AnimNotify_Footstep.h
   34  Source/Exhibit/Private/AnimNotify/AnimNotify_Footstep.cpp
   37  Source/Exhibit/Public/Settings/ExhibitGameUserSettings.h
   33  Source/Exhibit/Private/Settings/ExhibitGameUserSettings.cpp
   26  Source/Exhibit/Public/UI/HUD/UI_HUDWidget.h
    5  Source/Exhibit/Private/UI/HUD/UI_HUDWidget.cpp
   41  Source/Exhibit/Public/UI/MainMenu/UI_MainMenu.h
   58  Source/Exhibit/Private/UI/MainMenu/UI_MainMenu.cpp
   42  Source/Exhibit/Public/UI/Loading/UI_Loading.h
   72  Source/Exhibit/Private/UI/Loading/UI_Loading.cpp
   65  Source/Exhibit/Public/UI/Exhibit/UI_ExhibitDetailWidget.h
  138  Source/Exhibit/Private/UI/Exhibit/UI_ExhibitDetailWidget.cpp
   34  Source/Exhibit/Public/UI/Exhibit/UI_ExhibitNameWidget.h
   21  Source/Exhibit/Private/UI/Exhibit/UI_ExhibitNameWidget.cpp
   66  Source/Exhibit/Public/UI/Inventory/UI_InventoryWidget.h
  171  Source/Exhibit/Private/UI/Inventory/UI_InventoryWidget.cpp
   47  Source/Exhibit/Public/UI/Inventory/UI_InventorySlot.h
   76  Source/Exhibit/Private/UI/Inventory/UI_InventorySlot.cpp
   57  Source/Exhibit/Public/UI/Settings/UI_SettingsWidget.h
   62  Source/Exhibit/Private/UI/Settings/UI_SettingsWidget.cpp
   72  Source/Exhibit/Public/UI/Settings/UI_AudioSettings.h
  112  Source/Exhibit/Private/UI/Settings/UI_AudioSettings.cpp
   39  Source/Exhibit/Public/UI/Settings/UI_VideoSettings.h
  119  Source/Exhibit/Private/UI/Settings/UI_VideoSettings.cpp
   16  Source/Exhibit/Public/UI/Settings/UI_ControlSettings.h
    4  Source/Exhibit/Private/UI/Settings/UI_ControlSettings.cpp
   30  Source/Exhibit/Public/UI/Settings/UI_QuitPanel.h
   28  Source/Exhibit/Private/UI/Settings/UI_QuitPanel.cpp

```

## 附录 B：高优先级问题速查表

| 级别 | 编号 | 一句话 | 文件:行 |
|---|---|---|---|
| P0 | 6.1 | Shipping 编译失败（PostEditChangeProperty） | InteractableActorBase.cpp:78 |
| P0 | 2.1 | 启动时序竞态导致主菜单可能不出现 | ExhibitGameMode.cpp:27-40 |
| P0 | 2.2 | UI 创建失败导致移动/输入软锁 | InspectSystemComp.cpp:32-62 / ExhibitPlayerController.cpp:90-109 |
| P0 | 5.1 | 存档空壳且无数据模型 | SaveGameSubsystem.cpp:11-27 |
| P0 | 5.2 | 线索系统零接入 | ClueDataAsset.h（全项目无引用） |
| P1 | 1.1 | 交互链五段硬耦合 | InteractableActorBase.cpp:179-197 |
| P1 | 2.5 | Loading 无失败/超时/真实进度 | LevelTransitionSubsystem.cpp:63-158 |
| P1 | 3.1 | 每展品实例复制 DataAsset 并序列化 | InteractableActorBase.cpp:102、136 |
| P1 | 3.2 | SceneCapture 关卡 Actor 悬垂 | InspectSystemComp.cpp:207-241 |
| P1 | 4.1 | 每帧射线检测 | InteractComponent.cpp:45-98 |
| P1 | 4.2 | SceneCapture 每帧渲染 | InspectSystemComp.cpp:168-170 |
| P1 | 5.5 | Enhanced Input 输入穿透 | ExhibitPlayerController.cpp:29-35 / UIManagerSubsystem.cpp:188-205 |
| P1 | 6.4 | Build.cs 依赖编辑器模块 Kismet | Exhibit.Build.cs:11 |
| P1 | 6.6 | 未设置 RootComponent | InteractableActorBase.cpp:24-28 |

