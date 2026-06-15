// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InspectSystemComp.generated.h"

class AInteractableActorBase;
class ASceneCapture2D;
class AExhibitCharacter;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UUserWidget;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class EXHIBIT_API UInspectSystemComp : public UActorComponent
{
	GENERATED_BODY()
public:
	UInspectSystemComp();

	virtual void BeginPlay() override;

	// 开始查看展品
	void BeginInspect(AInteractableActorBase* Target);

	// 结束查看展品（清理状态，不操作 UI）
	void EndInspect();

	// 响应 UI 栈弹出
	void OnDetailWidgetBeforePop(UUserWidget* Widget);

	bool IsInspecting() const { return bIsInspecting; }

	// 鼠标拖拽旋转镜头（由 UI 调用）
	void RotateCamera(float DeltaYaw, float DeltaPitch);

	// 获取预览用 RenderTarget
	UTextureRenderTarget2D* GetPreviewRenderTarget() const { return PreviewRenderTarget; }

	// 鼠标滚轮缩放（由 UI 调用）
	void ZoomCamera(float DeltaWheel);

private:
	void DisableMovement();
	void EnableMovement();
	void StartCapture(AInteractableActorBase* Target);
	void StopCapture();
	void EnsureCaptureActor();

	// 根据轨道参数更新 CaptureActor 位置
	void UpdateOrbitCamera();

	UPROPERTY()
	TObjectPtr<ASceneCapture2D> CaptureActor;

	// 运行时创建的 RenderTarget
	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> PreviewRenderTarget;

	bool bIsInspecting = false;

	FDelegateHandle PopDelegateHandle;

	// 轨道相机参数
	FVector OrbitCenter = FVector::ZeroVector;
	float OrbitDistance = 100.f;
	float OrbitYaw = 0.f;
	float OrbitPitch = 0.f;

	// 缩放参数
	float ZoomSpeed = 0.5f;
	float MinZoomDistance = 30.f;
	float MaxZoomDistance = 500.f;

};
