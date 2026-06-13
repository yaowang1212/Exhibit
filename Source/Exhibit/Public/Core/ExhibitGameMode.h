// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ExhibitCharacter.h"
#include "GameFramework/GameModeBase.h"
#include "ExhibitGameInstance/SubSystem/GameFlowSubsystem.h"
#include "ExhibitGameMode.generated.h"

class AExhibitCharacter;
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
	
public:
	
	// 函数
	void StartListening();

	UFUNCTION()
	void OnGameStateChanged(EGameFlowState NewState);

	// 角色和控制器类
	UPROPERTY(EditAnywhere, Category = "Gameplay")
	TSubclassOf<AExhibitCharacter> ExhibitCharacterClass;
	
};
