// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_SettingsWidget.generated.h"

class UButton;
class UWidgetSwitcher;
/**
 * 
 */
UCLASS()
class EXHIBIT_API UUI_SettingsWidget : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	
	UFUNCTION()
	void ToggleSound();
	
	UFUNCTION()
	void ToggleControl();
	
	UFUNCTION()
	void ToggleVideo();
	
	UFUNCTION()
	void ToggleQuit();
	
	void PlayClickedSound();
	
	void SetWidgetSwitcher(int32 Index);
	
public:
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ToggleSoundButton;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ToggleControlButton;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ToggleVideoButton;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ToggleQuitButton;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> ToggleWidgetSwitcher;
	
	int32 CurrentIndex;
	
};
