#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "ExhibitGameUserSettings.generated.h"

UCLASS(config = GameUserSettings)
class EXHIBIT_API UExhibitGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	static UExhibitGameUserSettings* Get();

	virtual void SetToDefaults() override;

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	float GetSFXVolume() const { return SFXVolume; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetSFXVolume(float InVolume);

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	float GetMusicVolume() const { return MusicVolume; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetMusicVolume(float InVolume);

	void ApplyAndSave();

private:
	UPROPERTY(Config)
	float SFXVolume = 0.4f;

	UPROPERTY(Config)
	float MusicVolume = 0.5f;
};
