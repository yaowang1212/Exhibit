// Fill out your copyright notice in the Description page of Project Settings.


#include "ExhibitGameInstance/SubSystem/GameFlowSubsystem.h"

#include "ExhibitGameInstance/SubSystem/LevelTransitionSubsystem.h"
#include "ExhibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "ExhibitGameInstance/SubSystem/AudioMusicSubsystem.h"

void UGameFlowSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogTemp, Log, TEXT("GameFlowSubsystem 初始化"));
}

void UGameFlowSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(DelayedTickHandle);
	Super::Deinitialize();
}

void UGameFlowSubsystem::StartFlow()
{
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] GameFlowSubsystem::StartFlow() 开始"));

	// 绑定关卡加载完成事件
	OnLevelLoaded.AddDynamic(this, &UGameFlowSubsystem::HandleLevelLoaded);

	UGameInstance* GI = GetGameInstance();
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr)
		{
			UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] StartFlow: 通知 UIMgr->StartListening()"));
			UIMgr->StartListening();
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("[=== 启动链路 ===] StartFlow: UIManagerSubsystem 为 NULL"));
		}

		ULevelTransitionSubsystem* LevelSys = GI->GetSubsystem<ULevelTransitionSubsystem>();
		if (LevelSys)
		{
			UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] StartFlow: 通知 LevelSys->StartListening()"));
			LevelSys->StartListening();
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("[=== 启动链路 ===] StartFlow: LevelTransitionSubsystem 为 NULL"));
		}

		// 音乐子系统开始监听状态变化
		UAudioMusicSubsystem* MusicSys = GI->GetSubsystem<UAudioMusicSubsystem>();
		if (MusicSys)
		{
			UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] StartFlow: 通知 MusicSys->StartListening()"));
			MusicSys->StartListening();
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] StartFlow: 即将切换到 MainMenu 状态"));
	SwitchState(EGameFlowState::MainMenu);
}

void UGameFlowSubsystem::SwitchState(EGameFlowState NewState)
{
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] SwitchState: 当前=%d, 目标=%d, CanSwitch=%s"),
		(int32)CurrentState, (int32)NewState,
		CanSwitchTo(NewState) ? TEXT("true") : TEXT("false"));

	if (!CanSwitchTo(NewState))
	{
		UE_LOG(LogTemp, Warning, TEXT("非法状态切换: %d → %d"),
			(int32)CurrentState, (int32)NewState);
		return;
	}

	CurrentState = NewState;

	// 进入 Loading 时记录时间，用于最小加载时长
	if (NewState == EGameFlowState::Loading)
	{
		LoadingStartTime = FPlatformTime::Seconds();
		bLevelReady = false;
	}

	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] SwitchState: 广播 OnStateChanged, 当前状态=%d"), (int32)CurrentState);
	OnStateChanged.Broadcast(NewState);
}

bool UGameFlowSubsystem::CanSwitchTo(EGameFlowState NewState) const
{
	switch (NewState)
	{
	case EGameFlowState::MainMenu:
		return true;
	case EGameFlowState::Loading:
		return CurrentState == EGameFlowState::MainMenu;
	case EGameFlowState::Playing:
		return CurrentState == EGameFlowState::Loading;
	case EGameFlowState::Paused:
		return CurrentState == EGameFlowState::Playing;
	default:
		return false;
	}
}

void UGameFlowSubsystem::HandleLevelLoaded()
{
	UE_LOG(LogTemp, Log, TEXT("关卡加载完成，检查最小加载时间"));

	bLevelReady = true;

	const float Elapsed = static_cast<float>(FPlatformTime::Seconds() - LoadingStartTime);
	const float Remaining = MinLoadingDuration - Elapsed;

	if (Remaining <= 0.f)
	{
		// 已经超过了最小时间，直接切换
		UE_LOG(LogTemp, Log, TEXT("最小加载时间已满足，直接切换到 Playing"));
		SwitchState(EGameFlowState::Playing);
	}
	else
	{
		// 还没到最小时间，注册一个延迟回调
		UE_LOG(LogTemp, Log, TEXT("等待 %.2f 秒后切换到 Playing"), Remaining);
		DelayedTickHandle = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateUObject(this, &UGameFlowSubsystem::DelayedTransitionToPlaying),
			Remaining);
	}
}

bool UGameFlowSubsystem::DelayedTransitionToPlaying(float DeltaTime)
{
	SwitchState(EGameFlowState::Playing);
	return false; // 只执行一次
}