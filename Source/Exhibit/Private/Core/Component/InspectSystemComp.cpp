#include "Core/Component/InspectSystemComp.h"
#include "Core/ExhibitCharacter.h"
#include "Engine/SceneCapture2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interactables/InteractableActorBase.h"
#include "Kismet/GameplayStatics.h"
#include "ExhibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "Data/ItemDefinitionDataAsset.h"
#include "UI/Exhibit/UI_ExhibitDetailWidget.h"

UInspectSystemComp::UInspectSystemComp()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInspectSystemComp::BeginPlay()
{
	Super::BeginPlay();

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

	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (PC)
	{
		PC->SetIgnoreLookInput(true);
	}

	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr)
		{
			UUserWidget* Widget = UIMgr->PushUI(UIMgr->ExhibitDetailWidgetClass);
			if (UUI_ExhibitDetailWidget* Detail = Cast<UUI_ExhibitDetailWidget>(Widget))
			{
				Detail->SetExhibitData(Target->ReferenceItem);
			}
			PopDelegateHandle = UIMgr->OnWidgetBeforePop.AddUObject(
				this, &UInspectSystemComp::OnDetailWidgetBeforePop);
		}
	}
}

void UInspectSystemComp::EndInspect()
{
	if (!bIsInspecting) return;

	bIsInspecting = false;

	EnableMovement();
	StopCapture();

	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (PC)
	{
		PC->SetIgnoreLookInput(false);
	}
}

void UInspectSystemComp::OnDetailWidgetBeforePop(UUserWidget* Widget)
{
	if (!Widget || !Widget->GetClass()->IsChildOf(UUI_ExhibitDetailWidget::StaticClass()))
	{
		return;
	}

	EndInspect();

	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (GI)
	{
		UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
		if (UIMgr)
		{
			UIMgr->OnWidgetBeforePop.Remove(PopDelegateHandle);
		}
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

void UInspectSystemComp::StartCapture(AInteractableActorBase* Target)
{
	EnsureCaptureActor();
	if (!CaptureActor || !Target) return;

	// 1. 计算相机初始位置
	FVector ExhibitLocation = Target->GetActorLocation();
	FVector ExhibitForward = Target->GetActorForwardVector();

	float Distance = Target->ReferenceItem->PreviewCameraDistance;
	float Height = Target->ReferenceItem->PreviewCameraHeight;

	FVector CaptureLocation = ExhibitLocation + ExhibitForward * -Distance
		+ FVector(0.f, 0.f, Height);
	FRotator CaptureRotation = (ExhibitLocation - CaptureLocation).Rotation();

	CaptureActor->SetActorLocationAndRotation(CaptureLocation, CaptureRotation);

	// 2. 存储轨道参数
	OrbitCenter = ExhibitLocation;
	FVector Offset = CaptureLocation - OrbitCenter;
	OrbitDistance = Offset.Size();
	FVector Dir = Offset.GetSafeNormal();
	OrbitYaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	OrbitPitch = FMath::RadiansToDegrees(FMath::Asin(Dir.Z / FMath::Max(OrbitDistance, 1.f)));

	// 3. 配置 SceneCaptureComponent
	//     使用关卡中已设置的 TextureTarget（在蓝图中配置参数），
	//     只在没有设置时兜底创建
	USceneCaptureComponent2D* Comp = CaptureActor->GetCaptureComponent2D();
	if (Comp)
	{
		if (Comp->TextureTarget)
		{
			PreviewRenderTarget = Cast<UTextureRenderTarget2D>(Comp->TextureTarget);
		}
		else
		{
			PreviewRenderTarget = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
			PreviewRenderTarget->InitAutoFormat(512, 512);
			Comp->TextureTarget = PreviewRenderTarget;
		}

		Comp->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
		Comp->ShowOnlyActors.Empty();
		Comp->ShowOnlyActors.Add(Target);
		Comp->bAlwaysPersistRenderingState = true;
		Comp->bCaptureEveryFrame = true;
		Comp->FOVAngle = 30.f;

		Comp->ShowFlags.SetLighting(true);
		Comp->ShowFlags.SetSkyLighting(true);
		Comp->ShowFlags.SetBloom(false);
		Comp->ShowFlags.SetMotionBlur(false);
		Comp->ShowFlags.SetLensFlares(false);
		Comp->ShowFlags.SetDepthOfField(false);

		FPostProcessSettings& PPS = Comp->PostProcessSettings;
		PPS.bOverride_IndirectLightingIntensity = true;
		PPS.IndirectLightingIntensity = 5.0f;
	}
}

void UInspectSystemComp::StopCapture()
{
	if (!CaptureActor) return;

	USceneCaptureComponent2D* Comp = CaptureActor->GetCaptureComponent2D();
	if (Comp) Comp->bCaptureEveryFrame = false;
}

void UInspectSystemComp::EnsureCaptureActor()
{
	if (CaptureActor) return;

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(
		GetWorld(), ASceneCapture2D::StaticClass(), FoundActors);
	if (FoundActors.Num() > 0)
	{
		CaptureActor = Cast<ASceneCapture2D>(FoundActors[0]);
		UE_LOG(LogTemp, Warning, TEXT("InspectSystem: 延迟查找到 SceneCapture2D"));
	}
}

void UInspectSystemComp::RotateCamera(float DeltaYaw, float DeltaPitch)
{
	if (!bIsInspecting || !CaptureActor) return;

	OrbitYaw += DeltaYaw;
	OrbitPitch = FMath::Clamp(OrbitPitch + DeltaPitch, -80.f, 80.f);

	UpdateOrbitCamera();
}

void UInspectSystemComp::ZoomCamera(float DeltaWheel)
{
	if (!bIsInspecting || !CaptureActor) return;

	OrbitDistance -= DeltaWheel * ZoomSpeed;
	OrbitDistance = FMath::Clamp(OrbitDistance, MinZoomDistance, MaxZoomDistance);

	UpdateOrbitCamera();
}

void UInspectSystemComp::UpdateOrbitCamera()
{
	float YawRad = FMath::DegreesToRadians(OrbitYaw);
	float PitchRad = FMath::DegreesToRadians(OrbitPitch);

	FVector Dir;
	Dir.X = FMath::Cos(PitchRad) * FMath::Cos(YawRad);
	Dir.Y = FMath::Cos(PitchRad) * FMath::Sin(YawRad);
	Dir.Z = FMath::Sin(PitchRad);

	FVector NewLocation = OrbitCenter + Dir * OrbitDistance;
	FRotator NewRotation = (OrbitCenter - NewLocation).Rotation();

	CaptureActor->SetActorLocationAndRotation(NewLocation, NewRotation);
}
