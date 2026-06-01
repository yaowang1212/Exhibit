// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ExhibitGameMode.h"
#include "Core/ExhibitCharacter.h"
#include "Core/ExhibitPlayerController.h"
#include "ExibitGameInstance/SubSystem/GameFlowSubsystem.h"
#include "Kismet/GameplayStatics.h"

AExhibitGameMode::AExhibitGameMode()
{
	DefaultPawnClass = AExhibitCharacter::StaticClass();
	PlayerControllerClass = AExhibitPlayerController::StaticClass();
}

void AExhibitGameMode::BeginPlay()
{
	Super::BeginPlay();
	
	GEngine->AddOnScreenDebugMessage(-1,5,FColor::Blue,TEXT("游戏模式加载"));
	
	// 触发游戏流程
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
		if (FlowSys)
		{
			FlowSys->StartFlow();
		}
	}
	
}

