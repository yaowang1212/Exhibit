// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory/InventoryComp.h"
#include "Data/ItemDefinitionDataAsset.h"


UInventoryComp::UInventoryComp()
{
	PrimaryComponentTick.bCanEverTick = false;
}


void UInventoryComp::BeginPlay()
{
	Super::BeginPlay();
}


void UInventoryComp::AddItem(UItemDefinitionDataAsset* Item)
{
	if (!Item) return;

	if (MaxCapacity > 0 && Items.Num() >= MaxCapacity)
	{
		UE_LOG(LogTemp, Warning, TEXT("InventoryComp: 背包已满，无法添加物品"));
		return;
	}

	Items.Add(Item);
	OnItemAdded.Broadcast(Item);

	UE_LOG(LogTemp, Log, TEXT("InventoryComp: 添加物品 '%s'，当前数量 %d"), *Item->Name.ToString(), Items.Num());
}


void UInventoryComp::RemoveItem(UItemDefinitionDataAsset* Item)
{
	if (!Item) return;

	if (Items.Remove(Item) > 0)
	{
		OnItemRemoved.Broadcast(Item);
		UE_LOG(LogTemp, Log, TEXT("InventoryComp: 移除物品 '%s'"), *Item->Name.ToString());
	}
}


bool UInventoryComp::Contains(UItemDefinitionDataAsset* Item) const
{
	return Item && Items.Contains(Item);
}
