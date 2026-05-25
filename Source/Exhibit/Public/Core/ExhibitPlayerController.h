// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ExhibitPlayerController.generated.h"

class AInteractableActorBase;
class UUI_ExhibitDetailWidget;
class UItemDefinitionDataAsset;
class ASceneCapture2D;
class UTextureRenderTarget2D;
class UUI_HUDWidget;
class UUI_SettingsWidget;

/**
 * 
 */
UCLASS()
class EXHIBIT_API AExhibitPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	// 打开展品详细信息 UI
	void ShowExhibitDetail(UItemDefinitionDataAsset* InData,AInteractableActorBase* Target);
	
	virtual void BeginPlay() override;
    
	// 关闭 UI
	void HideExhibitDetail();
    
	// 判断 UI 当前是否打开
	bool IsDetailOpen() const;
	
	virtual void SetupInputComponent() override;

	UFUNCTION()
	void OnEscPressed();
	
	// 函数
	void ShowSettings();
	void HideSettings();
	bool IsSettingsOpen() const;
	
	// 函数
	void MoveCaptureTo(AInteractableActorBase* Target);
	
	// 变量
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUI_SettingsWidget> SettingsWidgetClass;

	UPROPERTY()
	TObjectPtr<UUI_SettingsWidget> SettingsWidget;
	
	// 变量
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ASceneCapture2D> ExhibitCaptureActor;

	UPROPERTY(EditAnywhere, Category = "SceneCapture")
	TObjectPtr<UTextureRenderTarget2D> CaptureRenderTarget;
	
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUI_HUDWidget> HUDWidgetClass;
	
	UPROPERTY()
	TObjectPtr<UUI_HUDWidget> HUDWidget;

protected:
	// 在编辑器里指定 WBP 蓝图类
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUI_ExhibitDetailWidget> ExhibitDetailWidgetClass;

	UPROPERTY()
	TObjectPtr<UUI_ExhibitDetailWidget> ExhibitDetailWidget;
};
