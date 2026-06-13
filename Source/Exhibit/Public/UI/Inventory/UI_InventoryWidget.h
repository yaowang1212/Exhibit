// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_InventoryWidget.generated.h"

class UInventoryComp;
class UItemDefinitionDataAsset;
class UUI_InventorySlot;
class UPanelWidget;
class UUniformGridPanel;

UCLASS()
class EXHIBIT_API UUI_InventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void BindInventoryComp(UInventoryComp* InComp);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	const TArray<UItemDefinitionDataAsset*>& GetInventoryItems() const;

protected:
	virtual void NativeDestruct() override;

	UFUNCTION()
	void HandleItemAdded(UItemDefinitionDataAsset* Item);

	UFUNCTION()
	void HandleItemRemoved(UItemDefinitionDataAsset* Item);

	// 重建所有槽位（先清空再创建 SlotCount 个空槽位，然后从库存填充）
	void RefreshAllSlots();

	UUI_InventorySlot* FindEmptySlot() const;
	UUI_InventorySlot* FindSlotWithItem(UItemDefinitionDataAsset* Item) const;

	// 库存物品的容器（WrapBox / UniformGridPanel 等），在蓝图中绑定
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> ItemContainer;

	// 单个物品槽位的 Widget 类，在蓝图中配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TSubclassOf<UUI_InventorySlot> SlotClass;

	// 预创建的槽位数量（即背包格子数），在蓝图中配置
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 SlotCount = 16;

	// 网格列数（仅当 ItemContainer 为 UniformGridPanel 时生效）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 GridColumns = 4;

	// 将槽位添加到容器（自动适配 UniformGridPanel 和普通 Panel）
	void AddSlotToContainer(UUI_InventorySlot* InSlot, int32 Index);

	// 所有槽位（包括空的和已填充的）
	UPROPERTY()
	TArray<TObjectPtr<UUI_InventorySlot>> AllSlots;

	UPROPERTY()
	TObjectPtr<UInventoryComp> BoundInventory;
};
