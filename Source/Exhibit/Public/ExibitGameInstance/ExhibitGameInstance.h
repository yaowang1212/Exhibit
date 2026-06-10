// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "UI/HUD/UI_HUDWidget.h"
#include "UI/UI_ExhibitDetailWidget.h"
#include "UI/SettingsInterface/UI_SettingsWidget.h"
#include "ExhibitGameInstance.generated.h"

class USoundBase;
class USoundConfigDataAsset;
class UUI_MainMenu;
class UUI_Loading;
class UUI_InventoryWidget;

/**
 * 
 */
UCLASS()
class EXHIBIT_API UExhibitGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	virtual void Init() override;
	
	virtual void OnStart() override;
	
	// 记录当前窗口模式
	UPROPERTY()
	TEnumAsByte<EWindowMode::Type> SavedWindowMode = EWindowMode::Windowed;
	
	UPROPERTY(EditDefaultsOnly, Category = "UISubSystem | UI")
	TSubclassOf<UUI_HUDWidget> HUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UISubSystem | UI")
	TSubclassOf<UUI_ExhibitDetailWidget> ExhibitDetailWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UISubSystem | UI")
	TSubclassOf<UUI_SettingsWidget> SettingsWidgetClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUI_MainMenu> MainMenuWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUI_Loading> LoadingWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUI_InventoryWidget> InventoryWidgetClass;
	
protected:

	UPROPERTY(EditDefaultsOnly, Category = "MusicSubSystem | Music")
	TArray<TSoftObjectPtr<USoundBase>> MusicPlaylist;

	UPROPERTY(EditDefaultsOnly, Category = "MusicSubSystem | Music")
	TArray<TSoftObjectPtr<USoundBase>> MainMenuMusicPlaylist;

	UPROPERTY(EditDefaultsOnly, Category = "AudioSubsystem | Audio")
	TObjectPtr<USoundConfigDataAsset> SoundConfig;

};
