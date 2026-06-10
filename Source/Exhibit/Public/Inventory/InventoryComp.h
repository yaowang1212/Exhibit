// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComp.generated.h"

class UItemDefinitionDataAsset;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class EXHIBIT_API UInventoryComp : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComp();

	// 添加物品到背包
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AddItem(UItemDefinitionDataAsset* Item);

	// 从背包移除物品
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void RemoveItem(UItemDefinitionDataAsset* Item);

	// 是否已拥有该物品
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool Contains(UItemDefinitionDataAsset* Item) const;

	// 获取所有物品
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	const TArray<UItemDefinitionDataAsset*>& GetItems() const { return Items; }

	// 背包容量，0 表示无限制
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 MaxCapacity = 0;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemAdded, UItemDefinitionDataAsset*, Item);
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemRemoved, UItemDefinitionDataAsset*, Item);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnItemAdded OnItemAdded;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnItemRemoved OnItemRemoved;

protected:
	virtual void BeginPlay() override;

	UPROPERTY()
	TArray<UItemDefinitionDataAsset*> Items;
};
