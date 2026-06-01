// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/Component/InspectSystemComp.h"
#include "Core/ExhibitCharacter.h"
#include "Engine/SceneCapture2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interactables/InteractableActorBase.h"
#include "Kismet/GameplayStatics.h"
#include "ExibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "Data/ItemDefinitionDataAsset.h"


// Sets default values for this component's properties
UInspectSystemComp::UInspectSystemComp()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UInspectSystemComp::BeginPlay()
{
	Super::BeginPlay();

	// ...
	// 找 SceneCapture2D
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(
		GetWorld(), ASceneCapture2D::StaticClass(), FoundActors);
	if (FoundActors.Num() > 0)
	{
		CaptureActor = Cast<ASceneCapture2D>(FoundActors[0]);
		UE_LOG(LogTemp, Warning, TEXT("InspectSystem: 找到 SceneCapture2D"));
	}
	
}

void UInspectSystemComp::BeginInspect(AInteractableActorBase* Target)
{
	if (!Target || !Target->ReferenceItem) return;

	bIsInspecting = true;

	DisableMovement();
	StartCapture(Target);

	// 禁用视角旋转
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (PC)
	{
		PC->SetIgnoreLookInput(true);
	}

	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr) UIMgr->ShowExhibitDetail(Target->ReferenceItem, Target);
	}
	
}

void UInspectSystemComp::EndInspect()
{
	if (!bIsInspecting) return;

	bIsInspecting = false;

	EnableMovement();
	StopCapture();

	// 恢复视角旋转
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (PC)
	{
		PC->SetIgnoreLookInput(false);
	}

	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr) UIMgr->HideExhibitDetail();
	}
}

void UInspectSystemComp::DisableMovement()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC) return;

	if (AExhibitCharacter* Char = Cast<AExhibitCharacter>(PC->GetPawn()))
	{
		Char->GetCharacterMovement()->DisableMovement();
	}
}

void UInspectSystemComp::EnableMovement()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC) return;

	if (AExhibitCharacter* Char = Cast<AExhibitCharacter>(PC->GetPawn()))
	{
		Char->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

void UInspectSystemComp::MoveCaptureTo(AInteractableActorBase* Target)
{
	if (!CaptureActor || !Target || !Target->ReferenceItem) return;

	FVector ExhibitLocation = Target->GetActorLocation();
	FVector ExhibitForward = Target->GetActorForwardVector();

	float Distance = Target->ReferenceItem->PreviewCameraDistance;
	float Height = Target->ReferenceItem->PreviewCameraHeight;

	FVector CaptureLocation = ExhibitLocation + ExhibitForward * -Distance
		+ FVector(0.f, 0.f, Height);
	FRotator CaptureRotation = (ExhibitLocation - CaptureLocation).Rotation();

	CaptureActor->SetActorLocationAndRotation(CaptureLocation, CaptureRotation);
}

void UInspectSystemComp::StartCapture(AInteractableActorBase* Target)
{
	if (!CaptureActor || !Target) return;

	MoveCaptureTo(Target);

	USceneCaptureComponent2D* Comp = CaptureActor->GetCaptureComponent2D();
	if (Comp)
	{
		Comp->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		Comp->ShowOnlyActors.Empty();
		Comp->ShowOnlyActors.Add(Target);
		Comp->bAlwaysPersistRenderingState = true;
		Comp->bCaptureEveryFrame = true;
	}
}

void UInspectSystemComp::StopCapture()
{
	if (!CaptureActor) return;

	USceneCaptureComponent2D* Comp = CaptureActor->GetCaptureComponent2D();
	if (Comp) Comp->bCaptureEveryFrame = false;
}

