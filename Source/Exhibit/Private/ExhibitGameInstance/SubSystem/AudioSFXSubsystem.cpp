// Fill out your copyright notice in the Description page of Project Settings.


#include "ExhibitGameInstance/SubSystem/AudioSFXSubsystem.h"

#include "Data/SoundConfigDataAsset.h"
#include "Settings/ExhibitGameUserSettings.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"

void UAudioSFXSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UExhibitGameUserSettings* Settings = UExhibitGameUserSettings::Get())
	{
		SFXVolume = Settings->GetSFXVolume();
	}

	UE_LOG(LogTemp, Log, TEXT("音效子系统初始化，音量=%.2f"), SFXVolume);
}

void UAudioSFXSubsystem::SetSoundConfig(USoundConfigDataAsset* InConfig)
{
	SoundConfig = InConfig;
}

void UAudioSFXSubsystem::PlayInteractSound(FVector Location)
{
	if (!SoundConfig) return;
	USoundBase* Sound = SoundConfig->InteractSound.LoadSynchronous();
	if (!Sound) return;
	PlaySFXAtLocation(Sound, Location);
}

void UAudioSFXSubsystem::PlaySFXAtLocation(USoundBase* Sound, FVector Location)
{
	if (!Sound) return;
    
	UGameplayStatics::PlaySoundAtLocation(
		GetGameInstance(),
		Sound,
		Location,
		SFXVolume
	);
}

void UAudioSFXSubsystem::PlaySFX2D(USoundBase* Sound)
{
	if (!Sound) return;
    
	UGameplayStatics::PlaySound2D(
		GetGameInstance(),
		Sound,
		SFXVolume
	);
}

void UAudioSFXSubsystem::PlayFootstep(FVector Location)
{
	if (!SoundConfig) return;
    
	USoundBase* Sound = SoundConfig->FootstepSound.LoadSynchronous();
	if (!Sound) return;
    
	PlaySFXAtLocation(Sound, Location);
}

void UAudioSFXSubsystem::PlayUIClick()
{
	if (!SoundConfig) return;
	USoundBase* Sound = SoundConfig->UIClickSound.LoadSynchronous();
	if (!Sound) return;
	PlaySFX2D(Sound);
}

void UAudioSFXSubsystem::SetVolume(float InVolume)
{
	SFXVolume = FMath::Clamp(InVolume, 0.f, 1.f);

	if (UExhibitGameUserSettings* Settings = UExhibitGameUserSettings::Get())
	{
		Settings->SetSFXVolume(SFXVolume);
		Settings->ApplyAndSave();
	}
}
