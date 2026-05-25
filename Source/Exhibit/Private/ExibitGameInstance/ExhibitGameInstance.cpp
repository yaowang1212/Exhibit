// Fill out your copyright notice in the Description page of Project Settings.


#include "ExibitGameInstance/ExhibitGameInstance.h"
#include "ExibitGameInstance/AudioMusicSubsystem.h"

void UExhibitGameInstance::Init()
{
	Super::Init();
	// 只设置播放列表，不播放
	UAudioMusicSubsystem* MusicSys = GetSubsystem<UAudioMusicSubsystem>();
	if (MusicSys)
	{
		MusicSys->SetPlaylist(MusicPlaylist);
	}
}

void UExhibitGameInstance::OnStart()
{
	Super::OnStart();
	// OnStart 时 World 已经准备好了，可以安全播放
	UAudioMusicSubsystem* MusicSys = GetSubsystem<UAudioMusicSubsystem>();
	if (MusicSys)
	{
		MusicSys->Play();
	}
}
