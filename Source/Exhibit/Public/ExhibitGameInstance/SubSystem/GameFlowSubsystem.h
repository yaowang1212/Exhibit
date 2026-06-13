// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFlowSubsystem.generated.h"


UENUM(BlueprintType)
enum class EGameFlowState : uint8
{
	None        UMETA(DisplayName = "None"),
	MainMenu    UMETA(DisplayName = "MainMenu"),
	Loading     UMETA(DisplayName = "Loading"),
	Playing     UMETA(DisplayName = "Playing"),
	Paused      UMETA(DisplayName = "Paused")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameFlowStateChanged, EGameFlowState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLevelLoaded);
/**
 * 
 */
UCLASS()
class EXHIBIT_API UGameFlowSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// GameMode::BeginPlay 调用这个启动流程
	void StartFlow();

	// 切换状态（唯一状态控制者）
	void SwitchState(EGameFlowState NewState);

	EGameFlowState GetCurrentState() const { return CurrentState; }

	// 状态变化广播
	UPROPERTY()
	FOnGameFlowStateChanged OnStateChanged;

	// 关卡加载完成广播（由 LevelTransitionSubsystem 触发）
	UPROPERTY()
	FOnLevelLoaded OnLevelLoaded;

private:
	bool CanSwitchTo(EGameFlowState NewState) const;

	UFUNCTION()
	void HandleLevelLoaded();

	EGameFlowState CurrentState = EGameFlowState::None;

	// 最小加载时间（秒）
	static constexpr float MinLoadingDuration = 1.5f;
	double LoadingStartTime = 0.0;
	bool bLevelReady = false;
	FTSTicker::FDelegateHandle DelayedTickHandle;

	bool DelayedTransitionToPlaying(float DeltaTime);
};
