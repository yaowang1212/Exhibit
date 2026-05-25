// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_AudioSettings.generated.h"

class USlider;
class UTextBlock;
class UButton;
class UAudioMusicSubsystem;

/**
 * 
 */
UCLASS()
class EXHIBIT_API UUI_AudioSettings : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	
	UFUNCTION()
	void OnClickNext();
	
	UFUNCTION()
	void OnClickPrevious();
	
	UFUNCTION()
	void OnClickPause();
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Next;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Previous;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Pause;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MusicVolumeText;
	// 和 UMG 里滑条名字必须一致
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> MusicVolumeSlider;

	// 滑条值改变时触发
	UFUNCTION()
	void OnMusicVolumeChanged(float Value);

private:
	// 缓存子系统引用
	UPROPERTY()
	TObjectPtr<UAudioMusicSubsystem> MusicSubsystem;
};
