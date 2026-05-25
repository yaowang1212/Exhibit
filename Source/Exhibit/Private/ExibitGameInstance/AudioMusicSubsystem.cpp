// Fill out your copyright notice in the Description page of Project Settings.


#include "ExibitGameInstance/AudioMusicSubsystem.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"

void UAudioMusicSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogTemp, Log, TEXT("音乐子系统初始化"));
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
	Playlist = InPlaylist;
	CurrentIndex = 0;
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
    
	if (AudioComponent)
	{
		AudioComponent->SetVolumeMultiplier(Volume);
        
		// 音量从 0 恢复时，如果音频已经停了就重新播放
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
