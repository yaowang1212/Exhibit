// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/SettingsInterface/UI_AudioSettings.h"

#include "Components/Button.h"
#include "Components/Slider.h"
#include "ExibitGameInstance/AudioMusicSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Components/TextBlock.h"


void UUI_AudioSettings::NativeConstruct()
{
	Super::NativeConstruct();

	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	
	if (GI)
	{
		MusicSubsystem = GI->GetSubsystem<UAudioMusicSubsystem>();
	}

	if (MusicVolumeSlider)
	{
		if (MusicSubsystem)
		{
			float CurrentVolume = MusicSubsystem->GetVolume();
			MusicVolumeSlider->SetValue(CurrentVolume);
            
			// 初始化时也同步文字
			if (MusicVolumeText)
			{
				int32 Percent = FMath::RoundToInt(CurrentVolume * 100.f);
				MusicVolumeText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), Percent)));
			}
		}

		MusicVolumeSlider->OnValueChanged.AddDynamic(this, &UUI_AudioSettings::OnMusicVolumeChanged);
	}
	
	Next->OnClicked.AddDynamic(this, &UUI_AudioSettings::OnClickNext);
	Previous->OnClicked.AddDynamic(this, &UUI_AudioSettings::OnClickPrevious);
	Pause->OnClicked.AddDynamic(this, &UUI_AudioSettings::OnClickPause);
}

void UUI_AudioSettings::OnClickNext()
{
	MusicSubsystem->NextTrack();
}

void UUI_AudioSettings::OnClickPrevious()
{
	MusicSubsystem->PreviousTrack();
}

void UUI_AudioSettings::OnClickPause()
{
	MusicSubsystem->Pause();
}


void UUI_AudioSettings::OnMusicVolumeChanged(float Value)
{
	if (MusicSubsystem)
	{
		MusicSubsystem->SetVolume(Value);
	}

	// 把 0.0~1.0 转成 0%~100% 显示
	if (MusicVolumeText)
	{
		int32 Percent = FMath::RoundToInt(Value * 100.f);
		MusicVolumeText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), Percent)));
	}
}
