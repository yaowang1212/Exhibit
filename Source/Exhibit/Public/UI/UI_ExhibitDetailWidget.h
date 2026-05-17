// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_ExhibitDetailWidget.generated.h"

class UItemDefinitionDataAsset;

/**
 * 
 */
UCLASS()
class EXHIBIT_API UUI_ExhibitDetailWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	// 传入数据，后面细化 UI 时再填充内容
	void SetExhibitData(UItemDefinitionDataAsset* InData);

protected:
	// 缓存当前展品数据
	UPROPERTY()
	TObjectPtr<UItemDefinitionDataAsset> CurrentData;
};
