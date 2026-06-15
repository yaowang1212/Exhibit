#include "Settings/ExhibitGameUserSettings.h"
#include "Engine/Engine.h"

UExhibitGameUserSettings* UExhibitGameUserSettings::Get()
{
	return Cast<UExhibitGameUserSettings>(GEngine->GetGameUserSettings());
}

void UExhibitGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();

	SFXVolume = 0.4f;
	MusicVolume = 0.5f;

	ApplyAndSave();
}

void UExhibitGameUserSettings::SetSFXVolume(float InVolume)
{
	SFXVolume = FMath::Clamp(InVolume, 0.f, 1.f);
}

void UExhibitGameUserSettings::SetMusicVolume(float InVolume)
{
	MusicVolume = FMath::Clamp(InVolume, 0.f, 1.f);
}

void UExhibitGameUserSettings::ApplyAndSave()
{
	ApplySettings(false);
	SaveSettings();
}
