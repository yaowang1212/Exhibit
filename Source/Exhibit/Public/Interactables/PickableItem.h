// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Interactables/InteractableActorBase.h"
#include "PickableItem.generated.h"

UCLASS()
class EXHIBIT_API APickableItem : public AInteractableActorBase
{
	GENERATED_BODY()

public:
	// 覆盖交互行为：加入背包并隐藏自身
	virtual void OnInteract_Implementation(AActor* Interactor) override;

	// 返回"可拾取"
	virtual FText GetInteractTypeText() const override;

	// 拾取后是否销毁自身，默认仅隐藏+禁用碰撞
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickable")
	bool bDestroyOnPickup = false;
};
