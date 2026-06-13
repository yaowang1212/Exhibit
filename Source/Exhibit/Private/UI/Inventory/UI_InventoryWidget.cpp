// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Inventory/UI_InventoryWidget.h"
#include "UI/Inventory/UI_InventorySlot.h"
#include "Components/PanelWidget.h"
#include "Components/UniformGridPanel.h"
#include "Inventory/InventoryComp.h"
#include "Data/ItemDefinitionDataAsset.h"


void UUI_InventoryWidget::BindInventoryComp(UInventoryComp* InComp)
{
	if (IsValid(BoundInventory))
	{
		BoundInventory->OnItemAdded.RemoveDynamic(this, &UUI_InventoryWidget::HandleItemAdded);
		BoundInventory->OnItemRemoved.RemoveDynamic(this, &UUI_InventoryWidget::HandleItemRemoved);
	}

	BoundInventory = InComp;

	if (IsValid(BoundInventory))
	{
		BoundInventory->OnItemAdded.AddDynamic(this, &UUI_InventoryWidget::HandleItemAdded);
		BoundInventory->OnItemRemoved.AddDynamic(this, &UUI_InventoryWidget::HandleItemRemoved);
	}

	// 重建固定格子并填入已有物品
	RefreshAllSlots();
}


void UUI_InventoryWidget::NativeDestruct()
{
	if (IsValid(BoundInventory))
	{
		BoundInventory->OnItemAdded.RemoveDynamic(this, &UUI_InventoryWidget::HandleItemAdded);
		BoundInventory->OnItemRemoved.RemoveDynamic(this, &UUI_InventoryWidget::HandleItemRemoved);
		BoundInventory = nullptr;
	}

	Super::NativeDestruct();
}


const TArray<UItemDefinitionDataAsset*>& UUI_InventoryWidget::GetInventoryItems() const
{
	if (IsValid(BoundInventory))
	{
		return BoundInventory->GetItems();
	}

	static const TArray<UItemDefinitionDataAsset*> Empty;
	return Empty;
}


void UUI_InventoryWidget::RefreshAllSlots()
{
	if (!ItemContainer || !SlotClass) return;

	ItemContainer->ClearChildren();
	AllSlots.Empty();

	APlayerController* PC = GetOwningPlayer();
	if (!PC) return;

	// 第一步：创建固定数量的空槽位，按网格排列
	for (int32 i = 0; i < SlotCount; ++i)
	{
		UUI_InventorySlot* NewSlot = CreateWidget<UUI_InventorySlot>(PC, SlotClass);
		if (NewSlot)
		{
			AddSlotToContainer(NewSlot, i);
			AllSlots.Add(NewSlot);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("InventoryWidget: 创建了 %d 个槽位"), AllSlots.Num());

	// 第二步：如果有已绑定的库存，按顺序把物品填入槽位
	if (IsValid(BoundInventory))
	{
		const TArray<UItemDefinitionDataAsset*>& Items = BoundInventory->GetItems();
		UE_LOG(LogTemp, Log, TEXT("InventoryWidget: 库存中有 %d 件物品"), Items.Num());
		for (int32 i = 0; i < Items.Num() && i < AllSlots.Num(); ++i)
		{
			AllSlots[i]->SetItemData(Items[i]);
			UE_LOG(LogTemp, Log, TEXT("InventoryWidget: 槽位[%d] ← '%s'"), i, *Items[i]->Name.ToString());
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryWidget: BoundInventory 为空！"));
	}
}


void UUI_InventoryWidget::AddSlotToContainer(UUI_InventorySlot* InSlot, int32 Index)
{
	if (!InSlot || !ItemContainer) return;

	if (UUniformGridPanel* Grid = Cast<UUniformGridPanel>(ItemContainer))
	{
		int32 Row = Index / GridColumns;
		int32 Col = Index % GridColumns;
		Grid->AddChildToUniformGrid(InSlot, Row, Col);
	}
	else
	{
		ItemContainer->AddChild(InSlot);
	}
}

void UUI_InventoryWidget::HandleItemAdded(UItemDefinitionDataAsset* Item)
{
	if (!Item) return;

	UE_LOG(LogTemp, Log, TEXT("InventoryWidget: OnItemAdded 触发 → '%s'"), *Item->Name.ToString());

	UUI_InventorySlot* EmptySlot = FindEmptySlot();
	if (EmptySlot)
	{
		EmptySlot->SetItemData(Item);
		UE_LOG(LogTemp, Log, TEXT("InventoryWidget: 已填入空槽位"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryWidget: 背包已满，无空槽位"));
	}
}


void UUI_InventoryWidget::HandleItemRemoved(UItemDefinitionDataAsset* Item)
{
	if (!Item) return;

	UUI_InventorySlot* FoundSlot = FindSlotWithItem(Item);
	if (FoundSlot)
	{
		FoundSlot->ClearItemData();
	}
}


UUI_InventorySlot* UUI_InventoryWidget::FindEmptySlot() const
{
	for (UUI_InventorySlot* Slt : AllSlots)
	{
		if (Slt && Slt->IsEmpty())
		{
			return Slt;
		}
	}
	return nullptr;
}


UUI_InventorySlot* UUI_InventoryWidget::FindSlotWithItem(UItemDefinitionDataAsset* Item) const
{
	if (!Item) return nullptr;

	for (UUI_InventorySlot* Slt : AllSlots)
	{
		if (Slt && Slt->GetItemData() == Item)
		{
			return Slt;
		}
	}
	return nullptr;
}
