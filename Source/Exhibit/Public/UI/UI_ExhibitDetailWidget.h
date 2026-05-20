// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TextureRenderTarget2D.h"
#include "UI_ExhibitDetailWidget.generated.h"


class UItemDefinitionDataAsset;
class UTextBlock;
class UImage;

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
	
	// 和 UMG 里控件名字必须完全一致
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ExhibitNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ExhibitTypeText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ExhibitDescriptionText;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ExhibitPreviewImage;
	UPROPERTY(EditAnywhere, Category = "Preview")
	TObjectPtr<UTextureRenderTarget2D> PreviewRenderTarget;

	// 关闭提示文字，比如"按 F 或 ESC 关闭"
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CloseHintText;
	
	// 缓存当前展品数据
	UPROPERTY()
	TObjectPtr<UItemDefinitionDataAsset> CurrentData;
};
