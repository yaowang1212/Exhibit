// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_ExhibitNameWidget.generated.h"

class UTextBlock;
/**
 * 
 */
UCLASS()
class EXHIBIT_API UUI_ExhibitNameWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	// 设置显示的名称
	void SetExhibitName(const FText& InName);

	// 设置交互类型文本（可观看/可拾取）
	void SetInteractType(const FText& InType);

protected:
	// BindWidget 让这个变量和 UMG 里同名的控件自动绑定
	// UMG 里必须有一个叫 ExhibitNameText 的 Text 控件
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ExhibitNameText;

	// UMG 里必须有一个叫 InteractTypeText 的 Text 控件
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> InteractTypeText;
};
