// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFlowSubsystem.h"
#include "UIManagerSubsystem.generated.h"

class UUI_HUDWidget;
class UUI_ExhibitDetailWidget;
class UUI_SettingsWidget;
class UUI_MainMenu;
class UUI_Loading;
class UUI_InventoryWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnWidgetBeforePop, UUserWidget* /*Widget*/);

UCLASS()
class EXHIBIT_API UUIManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// ---- HUD（独立管理，不进栈）----
	void ShowHUD();
	void HideHUD();

	// ---- UI 栈 ----
	UFUNCTION(BlueprintCallable, Category = "UIManager|Stack")
	UUserWidget* PushUI(UClass* WidgetClass);

	UFUNCTION(BlueprintCallable, Category = "UIManager|Stack")
	void PopUI();

	UFUNCTION(BlueprintCallable, Category = "UIManager|Stack")
	int32 PopTo(UClass* WidgetClass);

	UFUNCTION(BlueprintCallable, Category = "UIManager|Stack")
	void PopAll();

	UFUNCTION(BlueprintCallable, Category = "UIManager|Stack")
	bool IsStackEmpty() const;

	UFUNCTION(BlueprintCallable, Category = "UIManager|Stack")
	bool IsTopWidget(UClass* WidgetClass) const;

	// ---- Loading（独立管理，不进栈）----
	UFUNCTION()
	void OnLoadingProgressUpdated(float Percent);

	UFUNCTION()
	void OnGameStateChanged(EGameFlowState NewState);
	void StartListening();

	// ---- Delegates ----
	FOnWidgetBeforePop OnWidgetBeforePop;

	// ---- ESC 处理（Controller 直接调这一个）----
	void HandleEscPressed();

	// ---- Widget 类（由 GameInstance 配置后传入）----
	TSubclassOf<UUI_HUDWidget> HUDWidgetClass;
	TSubclassOf<UUI_ExhibitDetailWidget> ExhibitDetailWidgetClass;
	TSubclassOf<UUI_SettingsWidget> SettingsWidgetClass;
	TSubclassOf<UUI_MainMenu> MainMenuWidgetClass;
	TSubclassOf<UUI_Loading> LoadingWidgetClass;
	TSubclassOf<UUI_InventoryWidget> InventoryWidgetClass;

private:
	APlayerController* GetPC() const;
	void UpdateInputMode();
	UUserWidget* GetOrCreateWidget(UClass* WidgetClass);

	void ShowLoadingUI();
	void HideLoadingUI();

	// ---- 栈（Z-Order + 输入焦点）----
	UPROPERTY()
	TArray<TObjectPtr<UUserWidget>> UIStack;

	// ---- 缓存池（Widget 实例复用）----
	UPROPERTY()
	TMap<TObjectPtr<UClass>, TObjectPtr<UUserWidget>> WidgetCache;

	// ---- HUD ----
	UPROPERTY()
	TObjectPtr<UUI_HUDWidget> HUDWidget;

	// ---- Loading ----
	UPROPERTY()
	TObjectPtr<UUI_Loading> LoadingWidget;
};
