// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ExhibitPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ExibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "Core/Component/InspectSystemComp.h"


AExhibitPlayerController::AExhibitPlayerController()
{
	InspectComp = CreateDefaultSubobject<UInspectSystemComp>("InspectComp");
}

void AExhibitPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr) UIMgr->ShowHUD();
	}
	
}

void AExhibitPlayerController::ShowExhibitDetail(UItemDefinitionDataAsset* InData,AInteractableActorBase* Target)
{
	if (InspectComp) InspectComp->BeginInspect(Target);
}

void AExhibitPlayerController::HideExhibitDetail()
{
	if (InspectComp) InspectComp->EndInspect();
}

bool AExhibitPlayerController::IsDetailOpen() const
{
	return InspectComp && InspectComp->IsInspecting();
}

void AExhibitPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	// 绑定 ESC 键
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AExhibitPlayerController::OnEscPressed);
}

void AExhibitPlayerController::OnEscPressed()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr) UIMgr->HandleEscPressed();
	}
}

