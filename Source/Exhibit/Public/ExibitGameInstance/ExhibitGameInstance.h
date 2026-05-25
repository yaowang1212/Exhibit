// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ExhibitGameInstance.generated.h"

class USoundBase;

/**
 * 
 */
UCLASS()
class EXHIBIT_API UExhibitGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	virtual void Init() override;
	
	virtual void OnStart() override;
	
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Music")
	TArray<TSoftObjectPtr<USoundBase>> MusicPlaylist;
};
