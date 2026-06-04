// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/TextureRenderTarget2D.h"
#include "UI_ExhibitDetailWidget.generated.h"

class UItemDefinitionDataAsset;
class UTextBlock;
class UImage;

UCLASS()
class EXHIBIT_API UUI_ExhibitDetailWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetExhibitData(UItemDefinitionDataAsset* InData);

protected:
	virtual void NativeConstruct() override;

	// 鼠标事件 — 用于拖拽旋转预览
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// 鼠标滚轮 — 缩放预览
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// 将 RenderTarget 绑定到 Image
	void UpdatePreviewImage();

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

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CloseHintText;

	UPROPERTY()
	TObjectPtr<UItemDefinitionDataAsset> CurrentData;

	// 拖拽旋转状态
	bool bIsDragging = false;
	FVector2D LastMousePosition;

	// 旋转灵敏度（度/像素）
	UPROPERTY(EditAnywhere, Category = "Preview")
	float RotationSensitivity = 0.25f;
};
