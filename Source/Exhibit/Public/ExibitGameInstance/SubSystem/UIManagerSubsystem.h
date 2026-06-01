// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UIManagerSubsystem.generated.h"

class UUI_HUDWidget;
class UUI_ExhibitDetailWidget;
class UUI_SettingsWidget;
class UItemDefinitionDataAsset;
class AInteractableActorBase;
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

	// 设置界面
	void ShowSettings();
	void HideSettings();
	bool IsSettingsOpen() const;

	// ESC 处理（Controller 直接调这一个）
	void HandleEscPressed();

	// Widget 类由 GameInstance 配置后传入
	TSubclassOf<UUI_HUDWidget> HUDWidgetClass;
	TSubclassOf<UUI_ExhibitDetailWidget> ExhibitDetailWidgetClass;
	TSubclassOf<UUI_SettingsWidget> SettingsWidgetClass;

private:
	APlayerController* GetPC() const;

	UPROPERTY()
	TObjectPtr<UUI_HUDWidget> HUDWidget;

	UPROPERTY()
	TObjectPtr<UUI_ExhibitDetailWidget> ExhibitDetailWidget;

	UPROPERTY()
	TObjectPtr<UUI_SettingsWidget> SettingsWidget;
};
