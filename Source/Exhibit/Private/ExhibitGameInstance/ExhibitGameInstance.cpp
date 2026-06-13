// Fill out your copyright notice in the Description page of Project Settings.


#include "ExhibitGameInstance/ExhibitGameInstance.h"
#include "Data/SoundConfigDataAsset.h"
#include "ExhibitGameInstance/SubSystem/AudioMusicSubsystem.h"
#include "ExhibitGameInstance/SubSystem/AudioSFXSubsystem.h"
#include "ExhibitGameInstance/SubSystem/LevelTransitionSubsystem.h"
#include "ExhibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "UI/Loading/UI_Loading.h"
#include "UI/MainMenu/UI_MainMenu.h"

void UExhibitGameInstance::Init()
{
	Super::Init();
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] GameInstance::Init() 开始"));

	// 检查所有子系统是否存在
	UAudioMusicSubsystem* MusicSys = GetSubsystem<UAudioMusicSubsystem>();
	UAudioSFXSubsystem* SFXSys = GetSubsystem<UAudioSFXSubsystem>();
	UUIManagerSubsystem* UIMgr = GetSubsystem<UUIManagerSubsystem>();
	UGameFlowSubsystem* FlowSys = GetSubsystem<UGameFlowSubsystem>();
	ULevelTransitionSubsystem* LevelSys = GetSubsystem<ULevelTransitionSubsystem>();

	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] 子系统检查: MusicSys=%s, SFXSys=%s, UIMgr=%s, FlowSys=%s, LevelSys=%s"),
		MusicSys ? TEXT("OK") : TEXT("NULL"),
		SFXSys ? TEXT("OK") : TEXT("NULL"),
		UIMgr ? TEXT("OK") : TEXT("NULL"),
		FlowSys ? TEXT("OK") : TEXT("NULL"),
		LevelSys ? TEXT("OK") : TEXT("NULL"));

	if (MusicSys)
	{
		MusicSys->SetPlaylist(MusicPlaylist);
		MusicSys->SetMainMenuPlaylist(MainMenuMusicPlaylist);
	}
}

void UExhibitGameInstance::OnStart()
{
	Super::OnStart();
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] GameInstance::OnStart() — World=%s"),
		GetWorld() ? TEXT("OK") : TEXT("NULL"));

	// 检查声音配置资产
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] OnStart: SoundConfig=%s, MusicPlaylist.Num()=%d"),
		SoundConfig ? *SoundConfig->GetName() : TEXT("NULL"),
		MusicPlaylist.Num());

	// 检查传给 UIManager 的 Widget 类
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] OnStart: 检查Widget类 — HUD=%s, Detail=%s, Settings=%s, MainMenu=%s, Loading=%s"),
		HUDWidgetClass ? *HUDWidgetClass->GetName() : TEXT("NULL"),
		ExhibitDetailWidgetClass ? *ExhibitDetailWidgetClass->GetName() : TEXT("NULL"),
		SettingsWidgetClass ? *SettingsWidgetClass->GetName() : TEXT("NULL"),
		MainMenuWidgetClass ? *MainMenuWidgetClass->GetName() : TEXT("NULL"),
		LoadingWidgetClass ? *LoadingWidgetClass->GetName() : TEXT("NULL"));

	UAudioMusicSubsystem* MusicSys = GetSubsystem<UAudioMusicSubsystem>();
	if (MusicSys)
	{
		// 音乐播放改为由 GameFlow 状态驱动（MainMenu → 主菜单音乐, Playing → 游戏音乐）
		UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] OnStart: 音乐子系统已就绪，播放由 GameFlow 控制"));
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
		UIMgr->MainMenuWidgetClass = MainMenuWidgetClass;
		UIMgr->LoadingWidgetClass = LoadingWidgetClass;
		UIMgr->InventoryWidgetClass = InventoryWidgetClass;
		UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] OnStart: Widget类已传递给UIManagerSubsystem"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[=== 启动链路 ===] OnStart: UIManagerSubsystem 为 NULL！"));
	}
}
