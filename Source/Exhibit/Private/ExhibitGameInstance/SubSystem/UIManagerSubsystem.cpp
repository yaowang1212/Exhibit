// Fill out your copyright notice in the Description page of Project Settings.


#include "ExhibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "ExhibitGameInstance/SubSystem/LevelTransitionSubsystem.h"
#include "UI/HUD/UI_HUDWidget.h"
#include "UI/Loading/UI_Loading.h"
#include "UI/MainMenu/UI_MainMenu.h"
#include "UI/Settings/UI_SettingsWidget.h"
#include "UI/Exhibit/UI_ExhibitDetailWidget.h"
#include "UI/Inventory/UI_InventoryWidget.h"
#include "Blueprint/UserWidget.h"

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

// ========== HUD（独立管理）==========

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

	PC->bShowMouseCursor = false;
	PC->SetInputMode(FInputModeGameOnly());
}

void UUIManagerSubsystem::HideHUD()
{
	if (HUDWidget) HUDWidget->SetVisibility(ESlateVisibility::Hidden);
}

// ========== UI 栈 ==========

UUserWidget* UUIManagerSubsystem::GetOrCreateWidget(UClass* WidgetClass)
{
	if (!WidgetClass) return nullptr;

	if (TObjectPtr<UUserWidget>* Cached = WidgetCache.Find(WidgetClass))
	{
		if (*Cached) return *Cached;
	}

	APlayerController* PC = GetPC();
	if (!PC) return nullptr;

	UUserWidget* Widget = CreateWidget<UUserWidget>(PC, WidgetClass);
	if (Widget)
	{
		WidgetCache.Add(WidgetClass, Widget);
	}
	return Widget;
}

UUserWidget* UUIManagerSubsystem::PushUI(UClass* WidgetClass)
{
	if (!WidgetClass) return nullptr;

	// 已在栈中 → PopTo 提到栈顶
	for (int32 i = 0; i < UIStack.Num(); ++i)
	{
		if (UIStack[i] && UIStack[i]->GetClass() == WidgetClass)
		{
			PopTo(WidgetClass);
			UIStack.Last()->SetIsEnabled(true);
			UpdateInputMode();
			return UIStack.Last();
		}
	}

	// 不在栈中 → 取/建实例，压入栈顶
	UUserWidget* Widget = GetOrCreateWidget(WidgetClass);
	if (!Widget) return nullptr;

	if (UIStack.Num() > 0)
	{
		UIStack.Last()->SetIsEnabled(false);
	}

	UIStack.Add(Widget);
	Widget->AddToViewport(10 + UIStack.Num());
	UpdateInputMode();

	return Widget;
}

void UUIManagerSubsystem::PopUI()
{
	if (UIStack.IsEmpty()) return;

	UUserWidget* Top = UIStack.Last();
	OnWidgetBeforePop.Broadcast(Top);
	UIStack.Pop();
	if (Top)
	{
		Top->RemoveFromParent();
	}

	if (UIStack.Num() > 0)
	{
		UIStack.Last()->SetIsEnabled(true);
	}

	UpdateInputMode();
}

int32 UUIManagerSubsystem::PopTo(UClass* WidgetClass)
{
	if (!WidgetClass) return 0;

	int32 PoppedCount = 0;
	while (!UIStack.IsEmpty() && UIStack.Last()->GetClass() != WidgetClass)
	{
		UUserWidget* Top = UIStack.Last();
		OnWidgetBeforePop.Broadcast(Top);
		UIStack.Pop();
		if (Top) Top->RemoveFromParent();
		++PoppedCount;
	}

	if (UIStack.Num() > 0)
	{
		UIStack.Last()->SetIsEnabled(true);
	}

	UpdateInputMode();
	return PoppedCount;
}

void UUIManagerSubsystem::PopAll()
{
	while (!UIStack.IsEmpty())
	{
		UUserWidget* Top = UIStack.Last();
		OnWidgetBeforePop.Broadcast(Top);
		UIStack.Pop();
		if (Top) Top->RemoveFromParent();
	}
	UpdateInputMode();
}

bool UUIManagerSubsystem::IsStackEmpty() const
{
	return UIStack.IsEmpty();
}

bool UUIManagerSubsystem::IsTopWidget(UClass* WidgetClass) const
{
	if (UIStack.IsEmpty() || !WidgetClass) return false;
	return UIStack.Last() && UIStack.Last()->GetClass() == WidgetClass;
}

void UUIManagerSubsystem::UpdateInputMode()
{
	APlayerController* PC = GetPC();
	if (!PC) return;

	if (UIStack.IsEmpty())
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}
	else
	{
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
	}
}

// ========== Loading（独立管理）==========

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

void UUIManagerSubsystem::OnLoadingProgressUpdated(float Percent)
{
	if (LoadingWidget)
	{
		LoadingWidget->UpdateProgress(Percent);
	}
}

// ========== 游戏状态 ==========

void UUIManagerSubsystem::OnGameStateChanged(EGameFlowState NewState)
{
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] UIManager::OnGameStateChanged: 状态=%d"), (int32)NewState);

	switch (NewState)
	{
	case EGameFlowState::MainMenu:
		PushUI(MainMenuWidgetClass);
		break;
	case EGameFlowState::Loading:
		PopAll();
		ShowLoadingUI();
		break;
	case EGameFlowState::Playing:
		HideLoadingUI();
		PopAll();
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

	UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
	if (FlowSys)
	{
		FlowSys->OnStateChanged.AddDynamic(
			this, &UUIManagerSubsystem::OnGameStateChanged);
	}

	ULevelTransitionSubsystem* LevelSys = GI->GetSubsystem<ULevelTransitionSubsystem>();
	if (LevelSys)
	{
		LevelSys->OnLoadingProgressUpdated.AddDynamic(
			this, &UUIManagerSubsystem::OnLoadingProgressUpdated);
	}
}

// ========== ESC 处理 ==========

void UUIManagerSubsystem::HandleEscPressed()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
	const bool bInMainMenu = FlowSys && FlowSys->GetCurrentState() == EGameFlowState::MainMenu;

	if (!UIStack.IsEmpty())
	{
		// 主菜单是根 UI，不允许通过 ESC 关闭
		if (bInMainMenu && UIStack.Last()->GetClass() == MainMenuWidgetClass)
		{
			return;
		}
		PopUI();
		return;
	}

	// 栈空 + Playing → 打开设置
	if (FlowSys && FlowSys->GetCurrentState() == EGameFlowState::Playing)
	{
		PushUI(SettingsWidgetClass);
	}
}
