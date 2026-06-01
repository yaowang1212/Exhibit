// Fill out your copyright notice in the Description page of Project Settings.


#include "ExibitGameInstance/SubSystem/GameFlowSubsystem.h"

void UGameFlowSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogTemp, Log, TEXT("GameFlowSubsystem 初始化"));
}

void UGameFlowSubsystem::StartFlow()
{
	UE_LOG(LogTemp, Log, TEXT("GameFlowSubsystem::StartFlow 开始"));

	// 绑定关卡加载完成事件
	OnLevelLoaded.AddDynamic(this, &UGameFlowSubsystem::HandleLevelLoaded);

	// 启动主菜单状态
	SwitchState(EGameFlowState::MainMenu);
}

void UGameFlowSubsystem::SwitchState(EGameFlowState NewState)
{
	if (!CanSwitchTo(NewState))
	{
		UE_LOG(LogTemp, Warning, TEXT("非法状态切换: %d → %d"),
			(int32)CurrentState, (int32)NewState);
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("状态切换: %d → %d"),
		(int32)CurrentState, (int32)NewState);

	CurrentState = NewState;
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
	// 关卡加载完成，切换到 Playing
	UE_LOG(LogTemp, Log, TEXT("关卡加载完成，切换到 Playing"));
	SwitchState(EGameFlowState::Playing);
}