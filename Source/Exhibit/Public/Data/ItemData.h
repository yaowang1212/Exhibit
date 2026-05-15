// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ItemData.generated.h"

/**
 **/

class UItemDefinitionDataAsset;


UENUM()
enum class EItemType : uint8
{
	Tool UMETA(DisplayName="Tool"),
	CulturalRelic UMETA(DisplayName="Cultural relic")
};

USTRUCT()
struct FItemText
{
	GENERATED_BODY()
	
	FText Name;
	FText Description;
	
};

USTRUCT()
struct FItemDataDefinitionTable : public FTableRowBase
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere,Category="Item Data")
	FName ID;
	
	UPROPERTY(EditAnywhere,Category="Item Data")
	FText Name;
	
	UPROPERTY(EditAnywhere,Category="Item Data")
	TSoftObjectPtr<UItemDefinitionDataAsset> ItemDataAsset;
};

class EXHIBIT_API ItemData
{
public:
	ItemData();
	~ItemData();
};
