// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "LevelTransitionSubsystem.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLoadingProgressUpdated, float, Percent);
/**
 * 
 */
UCLASS()
class EXHIBIT_API ULevelTransitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// 加载关卡
	void LoadLevel(FName LevelName);

	// 卸载关卡
	void UnloadLevel(FName LevelName);

	// 获取当前加载进度
	float GetLoadingProgress() const;
	
	void StartListening();

	UFUNCTION()
	void OnGameStateChanged(EGameFlowState NewState);

	// 进度更新广播（UIManager 监听）
	UPROPERTY()
	FOnLoadingProgressUpdated OnLoadingProgressUpdated;

private:
	// 注册 Tick
	void RegisterTick();
	void UnregisterTick();
	bool OnTick(float DeltaTime);

	// 关卡名配置
	FName MainMenuLevelName = TEXT("L_MainMenu");
	FName MuseumLevelName = TEXT("L_Museum");
	
	FName CurrentLoadingLevel;
	bool bIsLoading = false;

	FTSTicker::FDelegateHandle TickHandle;
	
};
