// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ExibitGameInstance/SubSystem/GameFlowSubsystem.h"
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

	// 设置主菜单播放列表
	void SetMainMenuPlaylist(const TArray<TSoftObjectPtr<USoundBase>>& InPlaylist);

	// 切换到主菜单音乐
	void SwitchToMainMenuMusic();

	// 切换到游戏音乐
	void SwitchToGameMusic();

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

	// 监听游戏状态
	void StartListening();

private:

	UFUNCTION()
	void OnGameStateChanged(EGameFlowState NewState);

	void PlayCurrentTrack();

	UPROPERTY()
	TObjectPtr<UAudioComponent> AudioComponent;

	// 游戏播放列表（由 SetPlaylist 设置）
	TArray<TSoftObjectPtr<USoundBase>> GamePlaylist;

	// 主菜单播放列表
	TArray<TSoftObjectPtr<USoundBase>> MainMenuPlaylist;

	// 当前活跃播放列表（指向 GamePlaylist 或 MainMenuPlaylist）
	TArray<TSoftObjectPtr<USoundBase>> Playlist;

	int32 CurrentIndex = 0;
	float Volume = 0.5f;
	bool bShuffle = false;
	bool bIsPlaying = false;
};
