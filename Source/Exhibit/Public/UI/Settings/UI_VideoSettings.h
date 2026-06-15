// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_VideoSettings.generated.h"

class UComboBoxString;
/**
 * 
 */
UCLASS()
class EXHIBIT_API UUI_VideoSettings : public UUserWidget
{
	GENERATED_BODY()
protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> ResolutionComboBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> WindowModeComboBox;

	UFUNCTION()
	void OnResolutionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnWindowModeChanged(FString SelectedItem, ESelectInfo::Type SelectionType);


private:
	
	bool bIsInitializing = false;
	EWindowMode::Type CurrentWindowMode = EWindowMode::WindowedFullscreen;
	void ApplySettings();
	void UpdateResolutionComboBox();
};
