// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ExibitGameInstance/SubSystem/GameFlowSubsystem.h"
#include "UIManagerSubsystem.generated.h"

class UUI_HUDWidget;
class UUI_ExhibitDetailWidget;
class UUI_SettingsWidget;
class UItemDefinitionDataAsset;
class AInteractableActorBase;
class UUI_MainMenu;
class UUI_Loading;
class UUI_InventoryWidget;
/**
 * 
 */
UCLASS()
class EXHIBIT_API UUIManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// HUD
	void ShowHUD();
	void HideHUD();

	// 展品详情
	void ShowExhibitDetail(UItemDefinitionDataAsset* InData, AInteractableActorBase* Target);
	void HideExhibitDetail();
	bool IsDetailOpen() const;
	
	UFUNCTION()
	void OnLoadingProgressUpdated(float Percent);
	
	UFUNCTION()
	void OnGameStateChanged(EGameFlowState NewState);
	void StartListening();
	void ShowMainMenu();
	void HideMainMenu();
	void ShowLoadingUI();
	void HideLoadingUI();
	
	// 设置界面
	void ShowSettings();
	void HideSettings();
	bool IsSettingsOpen() const;

	// 库存 UI
	void ShowInventory();
	void HideInventory();
	bool IsInventoryOpen() const;

	// ESC 处理（Controller 直接调这一个）
	void HandleEscPressed();

	// Widget 类由 GameInstance 配置后传入
	TSubclassOf<UUI_HUDWidget> HUDWidgetClass;
	TSubclassOf<UUI_ExhibitDetailWidget> ExhibitDetailWidgetClass;
	TSubclassOf<UUI_SettingsWidget> SettingsWidgetClass;

	// Widget 类
	TSubclassOf<UUI_MainMenu> MainMenuWidgetClass;
	TSubclassOf<UUI_Loading> LoadingWidgetClass;
	TSubclassOf<UUI_InventoryWidget> InventoryWidgetClass;

private:
	APlayerController* GetPC() const;
	void RestoreInputMode();

	// Widget 实例
	UPROPERTY()
	TObjectPtr<UUI_MainMenu> MainMenuWidget;
	UPROPERTY()
	TObjectPtr<UUI_Loading> LoadingWidget;


	UPROPERTY()
	TObjectPtr<UUI_HUDWidget> HUDWidget;

	UPROPERTY()
	TObjectPtr<UUI_ExhibitDetailWidget> ExhibitDetailWidget;

	UPROPERTY()
	TObjectPtr<UUI_SettingsWidget> SettingsWidget;

	UPROPERTY()
	TObjectPtr<UUI_InventoryWidget> InventoryWidget;
};
