// Fill out your copyright notice in the Description page of Project Settings.


#include "ExhibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "Core/ExhibitCharacter.h"
#include "Core/ExhibitPlayerController.h"
#include "Inventory/InventoryComp.h"
#include "Kismet/GameplayStatics.h"
#include "ExhibitGameInstance/SubSystem/LevelTransitionSubsystem.h"
#include "UI/HUD/UI_HUDWidget.h"
#include "UI/Loading/UI_Loading.h"
#include "UI/MainMenu/UI_MainMenu.h"
#include "UI/Settings/UI_SettingsWidget.h"
#include "UI/Exhibit/UI_ExhibitDetailWidget.h"
#include "UI/Inventory/UI_InventoryWidget.h"

void UUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] UIManagerSubsystem::Initialize()"));
}

APlayerController* UUIManagerSubsystem::GetPC() const
{
    UGameInstance* GI = GetGameInstance();
    if (!GI)
    {
        UE_LOG(LogTemp, Warning, TEXT("[=== 启动链路 ===] GetPC: GameInstance 为 NULL"));
        return nullptr;
    }

    UWorld* World = GI->GetWorld();
    if (!World)
    {
        UE_LOG(LogTemp, Warning, TEXT("[=== 启动链路 ===] GetPC: World 为 NULL"));
        return nullptr;
    }

    APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
    if (!PC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[=== 启动链路 ===] GetPC: PlayerController(0) 为 NULL"));
    }
    return PC;
}

void UUIManagerSubsystem::ShowHUD()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (!HUDWidget && HUDWidgetClass)
    {
        HUDWidget = CreateWidget<UUI_HUDWidget>(PC, HUDWidgetClass);
    }
    if (HUDWidget && !HUDWidget->IsInViewport())
    {
        HUDWidget->AddToViewport();
    }

    // 切回游戏输入模式，让角色可以接收输入
    PC->bShowMouseCursor = false;
    PC->SetInputMode(FInputModeGameOnly());
}

void UUIManagerSubsystem::HideHUD()
{
    if (HUDWidget) HUDWidget->SetVisibility(ESlateVisibility::Hidden);
}

void UUIManagerSubsystem::ShowExhibitDetail(
    UItemDefinitionDataAsset* InData, AInteractableActorBase* Target)
{
    
    UE_LOG(LogTemp, Warning, TEXT("UIManager::ShowExhibitDetail 被调用"));
    
    APlayerController* PC = GetPC();
    if (!PC)
    {
        UE_LOG(LogTemp, Warning, TEXT("PC 为空"));
        return;
    }

    if (!ExhibitDetailWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("ExhibitDetailWidgetClass 为空，检查GameInstance配置"));
        return;
    }

    if (!ExhibitDetailWidget)
    {
        ExhibitDetailWidget = CreateWidget<UUI_ExhibitDetailWidget>(
            PC, ExhibitDetailWidgetClass);
        UE_LOG(LogTemp, Warning, TEXT("创建了 ExhibitDetailWidget"));
    }

    if (ExhibitDetailWidget)
    {
        ExhibitDetailWidget->SetExhibitData(InData);
        ExhibitDetailWidget->AddToViewport();
        UE_LOG(LogTemp, Warning, TEXT("ExhibitDetailWidget 已添加到视口"));

        PC->bShowMouseCursor = true;
        FInputModeGameAndUI InputMode;
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    }
    
}

void UUIManagerSubsystem::HideExhibitDetail()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (ExhibitDetailWidget)
    {
        ExhibitDetailWidget->RemoveFromParent();
        RestoreInputMode();
    }
}

bool UUIManagerSubsystem::IsDetailOpen() const
{
    return ExhibitDetailWidget && ExhibitDetailWidget->IsInViewport();
}

void UUIManagerSubsystem::ShowInventory()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (!InventoryWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("UIManager: InventoryWidgetClass 为空，检查 GameInstance 配置"));
        return;
    }

    if (!InventoryWidget)
    {
        InventoryWidget = CreateWidget<UUI_InventoryWidget>(PC, InventoryWidgetClass);
    }

    if (InventoryWidget)
    {
        // 自动从角色身上查找 InventoryComp 并绑定
        if (AExhibitCharacter* Char = Cast<AExhibitCharacter>(PC->GetPawn()))
        {
            InventoryWidget->BindInventoryComp(Char->InventoryComp);
        }

        InventoryWidget->AddToViewport();

        PC->bShowMouseCursor = true;
        FInputModeGameAndUI InputMode;
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    }
}

void UUIManagerSubsystem::HideInventory()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (InventoryWidget)
    {
        InventoryWidget->RemoveFromParent();
        RestoreInputMode();
    }
}

bool UUIManagerSubsystem::IsInventoryOpen() const
{
    return InventoryWidget && InventoryWidget->IsInViewport();
}

void UUIManagerSubsystem::OnLoadingProgressUpdated(float Percent)
{
    if (LoadingWidget)
    {
        LoadingWidget->UpdateProgress(Percent);
    }
}

void UUIManagerSubsystem::OnGameStateChanged(EGameFlowState NewState)
{
    UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] UIManager::OnGameStateChanged: 状态=%d"), (int32)NewState);

    switch (NewState)
    {
    case EGameFlowState::MainMenu:
        UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] UIManager: 状态 → MainMenu, 准备显示主菜单"));
        ShowMainMenu();
        break;
    case EGameFlowState::Loading:
        HideMainMenu();
        ShowLoadingUI();
        break;
    case EGameFlowState::Playing:
        HideLoadingUI();
        ShowHUD();
        break;
    default:
        break;
    }
}

void UUIManagerSubsystem::StartListening()
{
    UGameInstance* GI = GetGameInstance();
    if (!GI) return;

    // 监听状态变化
    UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
    if (FlowSys)
    {
        FlowSys->OnStateChanged.AddDynamic(
            this, &UUIManagerSubsystem::OnGameStateChanged);
    }

    // 监听加载进度
    ULevelTransitionSubsystem* LevelSys = GI->GetSubsystem<ULevelTransitionSubsystem>();
    if (LevelSys)
    {
        LevelSys->OnLoadingProgressUpdated.AddDynamic(
            this, &UUIManagerSubsystem::OnLoadingProgressUpdated);
    }
}

void UUIManagerSubsystem::ShowMainMenu()
{
    UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] ShowMainMenu() 被调用"));

    APlayerController* PC = GetPC();
    if (!PC)
    {
        UE_LOG(LogTemp, Error, TEXT("[=== 启动链路 ===] ShowMainMenu: PC 为 NULL，无法创建UI"));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] ShowMainMenu: MainMenuWidgetClass=%s, 当前Widget=%s"),
        MainMenuWidgetClass ? *MainMenuWidgetClass->GetName() : TEXT("NULL"),
        MainMenuWidget ? TEXT("已存在") : TEXT("未创建"));

    if (!MainMenuWidget && MainMenuWidgetClass)
    {
        MainMenuWidget = CreateWidget<UUI_MainMenu>(PC, MainMenuWidgetClass);
        UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] ShowMainMenu: CreateWidget 结果=%s"),
            MainMenuWidget ? TEXT("成功") : TEXT("失败"));
    }

    if (MainMenuWidget)
    {
        MainMenuWidget->AddToViewport();
        PC->bShowMouseCursor = true;
        PC->SetInputMode(FInputModeUIOnly());
        UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] ShowMainMenu: 主菜单已添加到视口"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("[=== 启动链路 ===] ShowMainMenu: 无法创建主菜单Widget"));
    }
}

void UUIManagerSubsystem::HideMainMenu()
{
    if (MainMenuWidget)
    {
        MainMenuWidget->SetVisibility(ESlateVisibility::Hidden);
    }
}

void UUIManagerSubsystem::ShowLoadingUI()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (!LoadingWidget && LoadingWidgetClass)
    {
        LoadingWidget = CreateWidget<UUI_Loading>(PC, LoadingWidgetClass);
    }
    if (LoadingWidget)
    {
        LoadingWidget->AddToViewport(10);
        LoadingWidget->UpdateProgress(0.f);
    }
}

void UUIManagerSubsystem::HideLoadingUI()
{
    if (LoadingWidget)
    {
        LoadingWidget->RemoveFromParent();
        LoadingWidget = nullptr;
    }
}

void UUIManagerSubsystem::ShowSettings()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (!SettingsWidget && SettingsWidgetClass)
    {
        SettingsWidget = CreateWidget<UUI_SettingsWidget>(PC, SettingsWidgetClass);
    }
    if (SettingsWidget)
    {
        SettingsWidget->AddToViewport();
        PC->bShowMouseCursor = true;
        FInputModeGameAndUI InputMode;
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    }
}

void UUIManagerSubsystem::HideSettings()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (SettingsWidget)
    {
        SettingsWidget->RemoveFromParent();
        RestoreInputMode();
    }
}

void UUIManagerSubsystem::RestoreInputMode()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    UGameInstance* GI = GetGameInstance();
    if (!GI)
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
        return;
    }

    UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
    if (!FlowSys)
    {
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
        return;
    }

    switch (FlowSys->GetCurrentState())
    {
    case EGameFlowState::MainMenu:
        PC->bShowMouseCursor = true;
        PC->SetInputMode(FInputModeUIOnly());
        break;
    default:
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
        break;
    }
}

bool UUIManagerSubsystem::IsSettingsOpen() const
{
    return SettingsWidget && SettingsWidget->IsInViewport();
}

void UUIManagerSubsystem::HandleEscPressed()
{
    // 优先处理关闭逻辑：任何界面打开时，ESC 都应能关闭（不受游戏状态限制）
    if (IsDetailOpen())
    {
        APlayerController* PC = GetPC();
        if (AExhibitPlayerController* ExhibitPC = Cast<AExhibitPlayerController>(PC))
        {
            ExhibitPC->HideExhibitDetail();
        }
        return;
    }
    if (IsInventoryOpen())
    {
        HideInventory();
        return;
    }
    if (IsSettingsOpen())
    {
        HideSettings();
        return;
    }

    // 以下为"无界面时打开设置"的逻辑，主菜单状态下不允许
    UGameInstance* GI = GetGameInstance();
    if (GI)
    {
        UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
        if (FlowSys && FlowSys->GetCurrentState() == EGameFlowState::MainMenu)
        {
            return;
        }
    }

    ShowSettings();

}