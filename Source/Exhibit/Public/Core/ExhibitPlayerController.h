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
class UInspectSystemComp;
class UInputMappingContext;
class UInputAction;
class UUserWidget;

/**
 * 
 */
UCLASS()
class EXHIBIT_API AExhibitPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	
	AExhibitPlayerController();
	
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

	UFUNCTION()
	void ToggleInventory();

	void OnInventoryWidgetBeforePop(UUserWidget* Widget);

	UPROPERTY()
	TObjectPtr<UInspectSystemComp> InspectComp;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> UIContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> EscAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InventoryAction;

	FDelegateHandle InventoryPopHandle;
};


