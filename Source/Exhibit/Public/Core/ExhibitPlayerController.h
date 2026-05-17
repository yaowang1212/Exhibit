// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ExhibitPlayerController.generated.h"

class UUI_ExhibitDetailWidget;
class UItemDefinitionDataAsset;

/**
 * 
 */
UCLASS()
class EXHIBIT_API AExhibitPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	// 打开展品详细信息 UI
	void ShowExhibitDetail(UItemDefinitionDataAsset* InData);
    
	// 关闭 UI
	void HideExhibitDetail();
    
	// 判断 UI 当前是否打开
	bool IsDetailOpen() const;

protected:
	// 在编辑器里指定 WBP 蓝图类
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUI_ExhibitDetailWidget> ExhibitDetailWidgetClass;

	UPROPERTY()
	TObjectPtr<UUI_ExhibitDetailWidget> ExhibitDetailWidget;
};
