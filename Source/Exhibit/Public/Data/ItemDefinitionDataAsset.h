// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/ItemData.h"
#include "ItemDefinitionDataAsset.generated.h"

/**
 **/
class USoundBase;

UCLASS()
class EXHIBIT_API UItemDefinitionDataAsset : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere,Category="Item Data")
	FText Name;
	
	UPROPERTY(EditAnywhere,Category="Item Data")
	EItemType Type;
	
	UPROPERTY(EditAnywhere,Category="Item Data")
	FText Description;
	
	UPROPERTY(EditAnywhere, Category = "Item Data")
	TSoftObjectPtr<USoundBase> ItemSound;
	
	UPROPERTY(EditAnywhere,Category="Item Data")
	TSoftObjectPtr<UStaticMesh> ItemMesh;
	
	
	virtual UItemDefinitionDataAsset* CreateItemCopy(UObject* NewOuter) const;
	
};
