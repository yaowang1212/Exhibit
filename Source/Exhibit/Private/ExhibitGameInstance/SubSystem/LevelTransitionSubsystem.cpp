// Fill out your copyright notice in the Description page of Project Settings.


#include "ExhibitGameInstance/SubSystem/LevelTransitionSubsystem.h"
#include "ExhibitGameInstance/SubSystem/GameFlowSubsystem.h"
#include "Engine/LevelStreaming.h"
#include "Kismet/GameplayStatics.h"
#include "Tickable.h"

void ULevelTransitionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    UE_LOG(LogTemp, Log, TEXT("LevelTransitionSubsystem 初始化"));
}

void ULevelTransitionSubsystem::Deinitialize()
{
    UnregisterTick();
    Super::Deinitialize();
}

void ULevelTransitionSubsystem::LoadLevel(FName LevelName)
{
    UE_LOG(LogTemp, Log, TEXT("开始加载关卡: %s"), *LevelName.ToString());

    CurrentLoadingLevel = LevelName;
    bIsLoading = true;

    FLatentActionInfo LatentInfo;
    LatentInfo.CallbackTarget = GetGameInstance();
    LatentInfo.UUID = FMath::RandRange(0, 100000);
    LatentInfo.Linkage = 0;

    UGameplayStatics::LoadStreamLevel(
        GetGameInstance()->GetWorld(),
        LevelName,
        true,
        false,
        LatentInfo
    );

    // 开始每帧检查进度
    RegisterTick();
}

void ULevelTransitionSubsystem::UnloadLevel(FName LevelName)
{
    UE_LOG(LogTemp, Log, TEXT("卸载关卡: %s"), *LevelName.ToString());

    FLatentActionInfo LatentInfo;
    LatentInfo.CallbackTarget = GetGameInstance();
    LatentInfo.UUID = FMath::RandRange(0, 100000);
    LatentInfo.Linkage = 0;

    UGameplayStatics::UnloadStreamLevel(
        GetGameInstance()->GetWorld(),
        LevelName,
        LatentInfo,
        false
    );
}

float ULevelTransitionSubsystem::GetLoadingProgress() const
{
    if (!bIsLoading) return 100.f;

    ULevelStreaming* StreamingLevel = UGameplayStatics::GetStreamingLevel(
        GetGameInstance()->GetWorld(), CurrentLoadingLevel);

    if (!StreamingLevel) return 0.f;

    if (StreamingLevel->IsLevelLoaded() && StreamingLevel->IsLevelVisible())
    {
        return 100.f;
    }

    if (StreamingLevel->IsLevelLoaded())
    {
        return 90.f;
    }

    return 40.f;
}

void ULevelTransitionSubsystem::StartListening()
{
    UGameFlowSubsystem* FlowSys = GetGameInstance()->GetSubsystem<UGameFlowSubsystem>();
    if (FlowSys)
    {
        FlowSys->OnStateChanged.AddDynamic(
            this, &ULevelTransitionSubsystem::OnGameStateChanged);
    }
}

void ULevelTransitionSubsystem::OnGameStateChanged(EGameFlowState NewState)
{
    UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] LevelTransition::OnGameStateChanged: 状态=%d"), (int32)NewState);

    switch (NewState)
    {
    case EGameFlowState::MainMenu:
        UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] LevelTransition: 加载主菜单关卡 L_MainMenu"));
        LoadLevel(MainMenuLevelName);
        break;
    case EGameFlowState::Loading:
        LoadLevel(MuseumLevelName);
        UnloadLevel(MainMenuLevelName);
        break;
    default:
        break;
    }
}

void ULevelTransitionSubsystem::RegisterTick()
{
    if (TickHandle.IsValid()) return;

    TickHandle = FTSTicker::GetCoreTicker().AddTicker(
        FTickerDelegate::CreateUObject(this, &ULevelTransitionSubsystem::OnTick));
}

void ULevelTransitionSubsystem::UnregisterTick()
{
    FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
    TickHandle.Reset();
}

bool ULevelTransitionSubsystem::OnTick(float DeltaTime)
{
    if (!bIsLoading) return true;

    float Progress = GetLoadingProgress();

    // 广播进度给 UIManager
    OnLoadingProgressUpdated.Broadcast(Progress);

    // 加载完成
    if (Progress >= 100.f)
    {
        bIsLoading = false;
        UnregisterTick();

        UE_LOG(LogTemp, Log, TEXT("关卡加载完成，广播 OnLevelLoaded"));

        // 通知 GameFlowSubsystem
        UGameInstance* GI = GetGameInstance();
        if (GI)
        {
            UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
            if (FlowSys)
            {
                FlowSys->OnLevelLoaded.Broadcast();
            }
        }
    }

    return true; // 返回 true 继续 Tick
}