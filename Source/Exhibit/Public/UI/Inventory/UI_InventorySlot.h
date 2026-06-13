// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_InventorySlot.generated.h"

class UItemDefinitionDataAsset;
class UTextBlock;
class UImage;

UCLASS()
class EXHIBIT_API UUI_InventorySlot : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	UItemDefinitionDataAsset* GetItemData() const { return ItemData; }

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool IsEmpty() const { return ItemData == nullptr; }

	// 设置物品数据（传入 nullptr 等同清空）
	void SetItemData(UItemDefinitionDataAsset* InData);

	// 清空槽位回到空状态
	void ClearItemData();

	// BP 可重写：槽位状态变化时刷新视觉效果（空/满 切换）
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void BP_OnSlotUpdated();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemTypeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIcon;

protected:
	UPROPERTY()
	TObjectPtr<UItemDefinitionDataAsset> ItemData;
};
