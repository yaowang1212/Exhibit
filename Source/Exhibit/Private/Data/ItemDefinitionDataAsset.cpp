// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/ItemDefinitionDataAsset.h"
UItemDefinitionDataAsset* UItemDefinitionDataAsset::CreateItemCopy(UObject* NewOuter) const
{
	UItemDefinitionDataAsset* ItemCopy = NewObject<UItemDefinitionDataAsset>(NewOuter,StaticClass());
	
	ItemCopy->Name = this->Name;
	ItemCopy->Description = this->Description;
	ItemCopy->Type = this->Type;
	ItemCopy->ItemSound = this->ItemSound;
	ItemCopy->ItemMesh = this->ItemMesh;
	ItemCopy->ItemIcon = this->ItemIcon;
	ItemCopy->PreviewCameraDistance = this->PreviewCameraDistance;
	ItemCopy->PreviewCameraHeight = this->PreviewCameraHeight;

	return ItemCopy;
}
