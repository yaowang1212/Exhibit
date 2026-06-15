// Fill out your copyright notice in the Description page of Project Settings.


#include "ExhibitGameInstance/SubSystem/AudioMusicSubsystem.h"
#include "ExhibitGameInstance/SubSystem/GameFlowSubsystem.h"
#include "Settings/ExhibitGameUserSettings.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"

void UAudioMusicSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UExhibitGameUserSettings* Settings = UExhibitGameUserSettings::Get())
	{
		Volume = Settings->GetMusicVolume();
	}

	UE_LOG(LogTemp, Log, TEXT("音乐子系统初始化，音量=%.2f"), Volume);
}

void UAudioMusicSubsystem::Deinitialize()
{
	if (AudioComponent)
	{
		AudioComponent->Stop();
		AudioComponent = nullptr;
	}
	Super::Deinitialize();
}

void UAudioMusicSubsystem::SetPlaylist(const TArray<TSoftObjectPtr<USoundBase>>& InPlaylist)
{
	GamePlaylist = InPlaylist;
	Playlist = InPlaylist;
	CurrentIndex = 0;
}

void UAudioMusicSubsystem::SetMainMenuPlaylist(const TArray<TSoftObjectPtr<USoundBase>>& InPlaylist)
{
	MainMenuPlaylist = InPlaylist;
}

void UAudioMusicSubsystem::SwitchToMainMenuMusic()
{
	if (MainMenuPlaylist.Num() == 0) return;

	Playlist = MainMenuPlaylist;
	CurrentIndex = 0;

	if (AudioComponent)
	{
		AudioComponent->Stop();
	}

	PlayCurrentTrack();
}

void UAudioMusicSubsystem::SwitchToGameMusic()
{
	if (GamePlaylist.Num() == 0) return;

	Playlist = GamePlaylist;
	CurrentIndex = 0;

	if (AudioComponent)
	{
		AudioComponent->Stop();
	}

	PlayCurrentTrack();
}

void UAudioMusicSubsystem::StartListening()
{
	UGameFlowSubsystem* FlowSys = GetGameInstance()->GetSubsystem<UGameFlowSubsystem>();
	if (FlowSys)
	{
		FlowSys->OnStateChanged.AddDynamic(this, &UAudioMusicSubsystem::OnGameStateChanged);
	}
}

void UAudioMusicSubsystem::OnGameStateChanged(EGameFlowState NewState)
{
	switch (NewState)
	{
	case EGameFlowState::MainMenu:
		if (MainMenuPlaylist.Num() > 0)
		{
			SwitchToMainMenuMusic();
		}
		else if (GamePlaylist.Num() > 0)
		{
			// 没有主菜单列表时用游戏列表作为备用
			Playlist = GamePlaylist;
			CurrentIndex = 0;
			PlayCurrentTrack();
		}
		break;
	case EGameFlowState::Loading:
		// 进入加载界面，停止当前音乐避免与游戏音乐串音
		if (AudioComponent)
		{
			AudioComponent->Stop();
		}
		break;
	case EGameFlowState::Playing:
		SwitchToGameMusic();
		break;
	default:
		break;
	}
}

void UAudioMusicSubsystem::Play()
{
	PlayCurrentTrack();
}

void UAudioMusicSubsystem::Pause()
{
	if (AudioComponent)
	{
		AudioComponent->SetPaused(SetIsPlay(bIsPlaying));
	}
}

void UAudioMusicSubsystem::NextTrack()
{
	if (Playlist.Num() == 0) return;

	if (bShuffle)
	{
		CurrentIndex = FMath::RandRange(0, Playlist.Num() - 1);
	}
	else
	{
		CurrentIndex = (CurrentIndex + 1) % Playlist.Num();
	}
	PlayCurrentTrack();
}

void UAudioMusicSubsystem::PreviousTrack()
{
	if (Playlist.Num() == 0) return;
	
	CurrentIndex = (CurrentIndex - 1 + Playlist.Num()) % Playlist.Num();
	PlayCurrentTrack();
}

void UAudioMusicSubsystem::SetVolume(float InVolume)
{
	Volume = FMath::Clamp(InVolume, 0.f, 1.f);

	if (UExhibitGameUserSettings* Settings = UExhibitGameUserSettings::Get())
	{
		Settings->SetMusicVolume(Volume);
		Settings->ApplyAndSave();
	}

	if (AudioComponent)
	{
		AudioComponent->SetVolumeMultiplier(Volume);

		if (Volume > 0.f && !AudioComponent->IsPlaying())
		{
			AudioComponent->Play();
		}
	}
}

void UAudioMusicSubsystem::SetShuffle(bool bInShuffle)
{
	bShuffle = bInShuffle;
}

bool UAudioMusicSubsystem::SetIsPlay(bool& bInPlay)
{
	bInPlay = !bInPlay;
	return bInPlay;
}

void UAudioMusicSubsystem::PlayCurrentTrack()
{
	if (Playlist.Num() == 0) return;

	USoundBase* Sound = Playlist[CurrentIndex].LoadSynchronous();
	if (!Sound) return;

	if (AudioComponent)
	{
		AudioComponent->Stop();
	}

	// SpawnSound2D 不受场景影响，适合背景音乐
	AudioComponent = UGameplayStatics::SpawnSound2D(
		GetGameInstance(),
		Sound,
		Volume
	);
	
	if (AudioComponent)
	{
		AudioComponent->bAutoDestroy = false;
		AudioComponent->Play();

		UE_LOG(LogTemp, Warning, TEXT("Music Playing"));
	}
}
