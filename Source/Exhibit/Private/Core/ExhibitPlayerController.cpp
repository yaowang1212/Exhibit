// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ExhibitPlayerController.h"
#include "UI/UI_ExhibitDetailWidget.h"
#include "Core/ExhibitCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/SceneCapture2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Interactables/InteractableActorBase.h"
#include "Kismet/GameplayStatics.h"
#include "UI/HUD/UI_HUDWidget.h"
#include "Data/ItemDefinitionDataAsset.h"
#include "UI/SettingsInterface/UI_SettingsWidget.h"


void AExhibitPlayerController::ShowExhibitDetail(UItemDefinitionDataAsset* InData,AInteractableActorBase* Target)
{
	// 第一次打开时创建，之后复用
	if (!ExhibitDetailWidget)
	{
		ExhibitDetailWidget = CreateWidget<UUI_ExhibitDetailWidget>(this, ExhibitDetailWidgetClass);
	}

	if (ExhibitDetailWidget)
	{
		ExhibitDetailWidget->SetExhibitData(InData);
		ExhibitDetailWidget->AddToViewport();

		// 显示鼠标
		bShowMouseCursor = true;

		// 改成 GameAndUI，UI 打开时 F 键仍然能被游戏接收到
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
	
	// 只锁定移动，不影响其他输入
	if (AExhibitCharacter* ExhibitChar = Cast<AExhibitCharacter>(GetPawn()))
	{
		ExhibitChar->GetCharacterMovement()->DisableMovement();
	}
	
	MoveCaptureTo(Target);
	
	// 打开时开启捕获
	if (ExhibitCaptureActor)
	{
		USceneCaptureComponent2D* Comp = ExhibitCaptureActor->GetCaptureComponent2D();
		if (Comp) Comp->bCaptureEveryFrame = true;
	}
	
}

void AExhibitPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	if (HUDWidgetClass)
	{
		HUDWidget = CreateWidget<UUI_HUDWidget>(this,HUDWidgetClass);
		if (HUDWidget)
		{
			HUDWidget->AddToViewport();
		}
	}
	
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASceneCapture2D::StaticClass(), FoundActors);
    
	if (FoundActors.Num() > 0)
	{
		ExhibitCaptureActor = Cast<ASceneCapture2D>(FoundActors[0]);
		UE_LOG(LogTemp, Warning, TEXT("找到 SceneCapture2D"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("没找到 SceneCapture2D，请检查关卡里是否有放"));
	}
	
}

void AExhibitPlayerController::HideExhibitDetail()
{
	if (ExhibitDetailWidget)
	{
		ExhibitDetailWidget->RemoveFromParent();

		// 隐藏鼠标
		bShowMouseCursor = false;

		// 恢复游戏输入
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
	}
	
	// 恢复移动
	if (AExhibitCharacter* ExhibitChar = Cast<AExhibitCharacter>(GetPawn()))
	{
		ExhibitChar->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	
	// 关闭时停止捕获，节省性能
	if (ExhibitCaptureActor)
	{
		USceneCaptureComponent2D* Comp = ExhibitCaptureActor->GetCaptureComponent2D();
		if (Comp) Comp->bCaptureEveryFrame = false;
	}
}

bool AExhibitPlayerController::IsDetailOpen() const
{
	return ExhibitDetailWidget && ExhibitDetailWidget->IsInViewport();
}

void AExhibitPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	// 绑定 ESC 键
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AExhibitPlayerController::OnEscPressed);
}

void AExhibitPlayerController::OnEscPressed()
{
	// 展品UI开着，优先关展品UI
	if (IsDetailOpen())
	{
		HideExhibitDetail();
		return;
	}

	// 设置UI开着，关设置UI
	if (IsSettingsOpen())
	{
		HideSettings();
		return;
	}

	// 都没开，打开设置UI
	ShowSettings();
}

void AExhibitPlayerController::ShowSettings()
{
	if (!SettingsWidget)
	{
		SettingsWidget = CreateWidget<UUI_SettingsWidget>(this, SettingsWidgetClass);
	}

	if (SettingsWidget)
	{
		SettingsWidget->AddToViewport();
		bShowMouseCursor = true;

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
}

void AExhibitPlayerController::HideSettings()
{
	if (SettingsWidget)
	{
		SettingsWidget->RemoveFromParent();
		bShowMouseCursor = false;

		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
	}
}

bool AExhibitPlayerController::IsSettingsOpen() const
{
	return SettingsWidget && SettingsWidget->IsInViewport();
}


void AExhibitPlayerController::MoveCaptureTo(AInteractableActorBase* Target)
{
	if (!ExhibitCaptureActor || !Target) return;

	FVector ExhibitLocation = Target->GetActorLocation();
	FVector ExhibitForward = Target->GetActorForwardVector();
	
	float Distance = Target->ReferenceItem->PreviewCameraDistance;
	float Height = Target->ReferenceItem->PreviewCameraHeight;
	
	FVector CaptureLocation = ExhibitLocation + ExhibitForward * -Distance + FVector(0.f, 0.f, Height);
	FRotator CaptureRotation = (ExhibitLocation - CaptureLocation).Rotation();

	ExhibitCaptureActor->SetActorLocationAndRotation(CaptureLocation, CaptureRotation);

	// 拿到 SceneCaptureComponent
	USceneCaptureComponent2D* CaptureComp = ExhibitCaptureActor->GetCaptureComponent2D();
	if (!CaptureComp) return;

	// 改成只渲染指定列表里的 Actor
	CaptureComp->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;

	// 清空列表，只加入展品的网格
	CaptureComp->ShowOnlyActors.Empty();
	CaptureComp->ShowOnlyActors.Add(Target);

	CaptureComp->bAlwaysPersistRenderingState = true;

}
