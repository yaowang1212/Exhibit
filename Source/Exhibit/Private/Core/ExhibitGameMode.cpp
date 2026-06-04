// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ExhibitGameMode.h"
#include "Core/ExhibitCharacter.h"
#include "Core/ExhibitPlayerController.h"
#include "Kismet/GameplayStatics.h"

AExhibitGameMode::AExhibitGameMode()
{
	// 不再默认 Spawn 角色，由状态驱动
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AExhibitPlayerController::StaticClass();
}

void AExhibitGameMode::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] GameMode::BeginPlay() 被执行！"));

	// 检查 PC 是否存在
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] BeginPlay: PlayerController=%s"),
		PC ? TEXT("OK") : TEXT("NULL"));

	StartListening();

	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
		if (FlowSys)
		{
			UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] BeginPlay: 即将调用 StartFlow()"));
			FlowSys->StartFlow();

			UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] BeginPlay: 重新广播当前状态"));
			FlowSys->SwitchState(FlowSys->GetCurrentState());
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("[=== 启动链路 ===] BeginPlay: GameFlowSubsystem 为 NULL！"));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[=== 启动链路 ===] BeginPlay: GameInstance 为 NULL！"));
	}

}

void AExhibitGameMode::StartListening()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (!GI) return;

	UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
	if (FlowSys)
	{
		FlowSys->OnStateChanged.AddDynamic(
			this, &AExhibitGameMode::OnGameStateChanged);
	}
}

void AExhibitGameMode::OnGameStateChanged(EGameFlowState NewState)
{
	if (NewState != EGameFlowState::Playing) return;

	UE_LOG(LogTemp, Log, TEXT("Playing 状态，开始 Spawn 角色"));

	// 改之后
	UWorld* World = GetWorld();
	if (!World) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	if (!PC) return;

	AActor* StartSpot = FindPlayerStart(PC, TEXT(""));
	FVector SpawnLocation = StartSpot ? StartSpot->GetActorLocation() : FVector::ZeroVector;
	FRotator SpawnRotation = StartSpot ? StartSpot->GetActorRotation() : FRotator::ZeroRotator;

	if (ExhibitCharacterClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AExhibitCharacter* NewChar = World->SpawnActor<AExhibitCharacter>(
			ExhibitCharacterClass, SpawnLocation, SpawnRotation, SpawnParams);

		if (NewChar)
		{
			PC->Possess(NewChar);
			UE_LOG(LogTemp, Log, TEXT("角色 Spawn 成功"));
		}
	}
}

