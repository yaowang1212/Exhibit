// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioSFXSubsystem.generated.h"

class USoundConfigDataAsset;
/**
 * 
 */
UCLASS()
class EXHIBIT_API UAudioSFXSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void SetSoundConfig(USoundConfigDataAsset* InConfig);
	void PlayInteractSound(FVector Location);
	void PlaySFXAtLocation(USoundBase* Sound, FVector Location);
	void PlaySFX2D(USoundBase* Sound);
	void PlayFootstep(FVector Location);
	void PlayUIClick();

	void SetVolume(float InVolume);
	float GetVolume() const { return SFXVolume; }

private:
	float SFXVolume = 0.0f;

	UPROPERTY()
	TObjectPtr<USoundConfigDataAsset> SoundConfig;
	
};
