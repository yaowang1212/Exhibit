// Fill out your copyright notice in the Description page of Project Settings.


#include "ExibitGameInstance/ExhibitGameInstance.h"
#include "ExibitGameInstance/AudioMusicSubsystem.h"
#include "ExibitGameInstance/AudioSFXSubsystem.h"
#include "ExibitGameInstance/SubSystem/UIManagerSubsystem.h"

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
	
	// 把配置资产传给音效子系统
	UAudioSFXSubsystem* SFXSys = GetSubsystem<UAudioSFXSubsystem>();
	if (SFXSys && SoundConfig)
	{
		SFXSys->SetSoundConfig(SoundConfig);
	}
	
	UUIManagerSubsystem* UIMgr = GetSubsystem<UUIManagerSubsystem>();
	if (UIMgr)
	{
		UIMgr->HUDWidgetClass = HUDWidgetClass;
		UIMgr->ExhibitDetailWidgetClass = ExhibitDetailWidgetClass;
		UIMgr->SettingsWidgetClass = SettingsWidgetClass;
	}
}
