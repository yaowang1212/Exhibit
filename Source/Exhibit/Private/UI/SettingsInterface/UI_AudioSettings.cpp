// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/SettingsInterface/UI_AudioSettings.h"

#include "Components/Button.h"
#include "Components/Slider.h"
#include "ExibitGameInstance/AudioMusicSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Components/TextBlock.h"
#include "ExibitGameInstance/AudioSFXSubsystem.h"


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

		MusicVolumeSlider->OnValueChanged.AddUniqueDynamic(this, &UUI_AudioSettings::OnMusicVolumeChanged);
	}
	
	// 拿到音效子系统
	SFXSubsystem = GI->GetSubsystem<UAudioSFXSubsystem>();

	if (SFXVolumeSlider)
	{
		if (SFXSubsystem)
		{
			float CurrentVolume = SFXSubsystem->GetVolume();
			SFXVolumeSlider->SetValue(CurrentVolume);

			if (SFXVolumeText)
			{
				int32 Percent = FMath::RoundToInt(CurrentVolume * 100.f);
				SFXVolumeText->SetText(FText::FromString(
					FString::Printf(TEXT("%d%%"), Percent)));
			}
		}
		SFXVolumeSlider->OnValueChanged.AddUniqueDynamic(
			this, &UUI_AudioSettings::OnSFXVolumeChanged);
	}
	
	
	
	if (Next) Next->OnClicked.AddUniqueDynamic(this, &UUI_AudioSettings::OnClickNext);
	if (Previous) Previous->OnClicked.AddUniqueDynamic(this, &UUI_AudioSettings::OnClickPrevious);
	if (Pause) Pause->OnClicked.AddUniqueDynamic(this, &UUI_AudioSettings::OnClickPause);
}

void UUI_AudioSettings::OnSFXVolumeChanged(float Value)
{
	if (SFXSubsystem)
	{
		SFXSubsystem->SetVolume(Value);
	}

	if (SFXVolumeText)
	{
		int32 Percent = FMath::RoundToInt(Value * 100.f);
		SFXVolumeText->SetText(FText::FromString(
			FString::Printf(TEXT("%d%%"), Percent)));
	}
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
