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

	UPROPERTY(EditAnywhere, Category = "Item Data")
	TSoftObjectPtr<UTexture2D> ItemIcon;
	
	// 预览摄像机距离，默认80
	UPROPERTY(EditAnywhere, Category = "Preview")
	float PreviewCameraDistance = 80.f;

	// 预览摄像机高度偏移，默认50
	UPROPERTY(EditAnywhere, Category = "Preview")
	float PreviewCameraHeight = 50.f;
	
	virtual UItemDefinitionDataAsset* CreateItemCopy(UObject* NewOuter) const;
	
};
