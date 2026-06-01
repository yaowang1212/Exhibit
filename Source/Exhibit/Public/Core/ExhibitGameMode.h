// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ExhibitGameMode.generated.h"

/**
 * 
 */
UCLASS()
class EXHIBIT_API AExhibitGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	
	AExhibitGameMode();
	
	virtual void BeginPlay() override;
	
};
