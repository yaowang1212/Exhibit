// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AudioMusicSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

/**
 * 
 */
UCLASS()
class EXHIBIT_API UAudioMusicSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

public:
	// 设置播放列表
	void SetPlaylist(const TArray<TSoftObjectPtr<USoundBase>>& InPlaylist);

	// 播放控制
	void Play();
	void Pause();
	void NextTrack();
	void PreviousTrack();
	// 音量控制，供设置UI调用
	void SetVolume(float InVolume);
	float GetVolume() const { return Volume; }
	// 随机模式
	void SetShuffle(bool bInShuffle);
	bool SetIsPlay(bool& bInPlay);

private:
	
	void PlayCurrentTrack();

	UPROPERTY()
	TObjectPtr<UAudioComponent> AudioComponent;

	// 播放列表
	TArray<TSoftObjectPtr<USoundBase>> Playlist;

	int32 CurrentIndex = 0;
	float Volume = 0.5f;
	bool bShuffle = false;
	bool bIsPlaying = false;
};
