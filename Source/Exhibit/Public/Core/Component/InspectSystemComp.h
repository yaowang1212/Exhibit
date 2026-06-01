// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InspectSystemComp.generated.h"

class AInteractableActorBase;
class ASceneCapture2D;
class AExhibitCharacter;
class USceneCaptureComponent2D;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class EXHIBIT_API UInspectSystemComp : public UActorComponent
{
	GENERATED_BODY()
public:
	UInspectSystemComp();
	
	virtual void BeginPlay() override;

	// 开始查看展品
	void BeginInspect(AInteractableActorBase* Target);

	// 结束查看展品
	void EndInspect();

	bool IsInspecting() const { return bIsInspecting; }

private:
	void DisableMovement();
	void EnableMovement();
	void MoveCaptureTo(AInteractableActorBase* Target);
	void StartCapture(AInteractableActorBase* Target);
	void StopCapture();

	UPROPERTY()
	TObjectPtr<ASceneCapture2D> CaptureActor;

	bool bIsInspecting = false;
	
};
