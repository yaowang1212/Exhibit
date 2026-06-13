// Fill out your copyright notice in the Description page of Project Settings.


#include "Interactables/PickableItem.h"
#include "Core/ExhibitCharacter.h"
#include "Data/ItemDefinitionDataAsset.h"
#include "Inventory/InventoryComp.h"


void APickableItem::OnInteract_Implementation(AActor* Interactor)
{
	if (!ReferenceItem) return;

	AExhibitCharacter* Character = Cast<AExhibitCharacter>(Interactor);
	if (!Character || !Character->InventoryComp) return;

	Character->InventoryComp->AddItem(ReferenceItem);

	// 关闭 Widget 并禁用交互
	HideWidget_Implementation();
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);

	if (bDestroyOnPickup)
	{
		Destroy();
	}
}

FText APickableItem::GetInteractTypeText() const
{
	return FText::FromString(TEXT("可拾取"));
}
