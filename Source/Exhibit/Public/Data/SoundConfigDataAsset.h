// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SoundConfigDataAsset.generated.h"

/**
 * 
 */
UCLASS()
class EXHIBIT_API USoundConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, Category = "Footstep")
	TSoftObjectPtr<USoundBase> FootstepSound;

	UPROPERTY(EditAnywhere, Category = "Interact")
	TSoftObjectPtr<USoundBase> InteractSound;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSoftObjectPtr<USoundBase> UIClickSound;
};
