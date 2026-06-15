// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ExhibitPlayerController.h"
#include "Core/ExhibitCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ExhibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "Core/Component/InspectSystemComp.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "EnhancedInputSubsystems.h"
#include "UI/Inventory/UI_InventoryWidget.h"
#include "Inventory/InventoryComp.h"


AExhibitPlayerController::AExhibitPlayerController()
{
	InspectComp = CreateDefaultSubobject<UInspectSystemComp>("InspectComp");
}

void AExhibitPlayerController::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogTemp, Log, TEXT("[=== 启动链路 ===] PlayerController::BeginPlay()"));

	// 使用 Enhanced Input 注册 UI 输入上下文（优先级 10，高于角色 DefaultContext 的 0）
	// 确保 ESC 在主菜单等角色未生成的场景下也能正常工作
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (UIContext)
		{
			Subsystem->AddMappingContext(UIContext, 10);
		}
	}
}

void AExhibitPlayerController::ShowExhibitDetail(UItemDefinitionDataAsset* InData,AInteractableActorBase* Target)
{
	if (InspectComp) InspectComp->BeginInspect(Target);
}

void AExhibitPlayerController::HideExhibitDetail()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr) UIMgr->PopUI();
	}
}

bool AExhibitPlayerController::IsDetailOpen() const
{
	return InspectComp && InspectComp->IsInspecting();
}

void AExhibitPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EnhancedInputComponent->BindAction(EscAction, ETriggerEvent::Started, this, &AExhibitPlayerController::OnEscPressed);
		EnhancedInputComponent->BindAction(InventoryAction, ETriggerEvent::Started, this, &AExhibitPlayerController::ToggleInventory);
	}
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

void AExhibitPlayerController::ToggleInventory()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (!GI) return;

	UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
	if (!UIMgr) return;

	if (UIMgr->IsTopWidget(UIMgr->InventoryWidgetClass))
	{
		UIMgr->PopUI();
	}
	else
	{
		if (AExhibitCharacter* Char = Cast<AExhibitCharacter>(GetPawn()))
		{
			Char->GetCharacterMovement()->DisableMovement();
		}
		SetIgnoreLookInput(true);

		UUserWidget* Widget = UIMgr->PushUI(UIMgr->InventoryWidgetClass);
		if (UUI_InventoryWidget* InvWidget = Cast<UUI_InventoryWidget>(Widget))
		{
			if (AExhibitCharacter* Char = Cast<AExhibitCharacter>(GetPawn()))
			{
				InvWidget->BindInventoryComp(Char->InventoryComp);
			}
		}

		InventoryPopHandle = UIMgr->OnWidgetBeforePop.AddUObject(
			this, &AExhibitPlayerController::OnInventoryWidgetBeforePop);
	}
}

void AExhibitPlayerController::OnInventoryWidgetBeforePop(UUserWidget* Widget)
{
	if (!Widget || !Widget->GetClass()->IsChildOf(UUI_InventoryWidget::StaticClass()))
	{
		return;
	}

	if (AExhibitCharacter* Char = Cast<AExhibitCharacter>(GetPawn()))
	{
		Char->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	SetIgnoreLookInput(false);

	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr)
		{
			UIMgr->OnWidgetBeforePop.Remove(InventoryPopHandle);
		}
	}
}

