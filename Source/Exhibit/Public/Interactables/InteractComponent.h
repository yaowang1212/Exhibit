// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractComponent.generated.h"

class AInteractableActorBase;
class UCameraComponent;


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class EXHIBIT_API UInteractComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UInteractComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction) override;
	
public:
	// 射线检测距离，在编辑器里可以调
	UPROPERTY(EditAnywhere, Category = "Interact")
	float TraceDistance = 300.f;
	
	UPROPERTY(EditAnywhere, Category = "debug")
	bool bDebug = false;
	
	// 由角色的 Interact() 调用
	void TryInteract();

private:
	// 缓存当前正在看的交互物体
	// 用弱指针是因为不想影响物体的生命周期，物体被销毁时自动变空
	TWeakObjectPtr<AActor> CurrentInteractable;

	// 缓存摄像机引用，BeginPlay 时找一次就够了，不用每帧都找
	TWeakObjectPtr<UCameraComponent> OwnerCamera;

	// 执行射线检测的函数
	void TraceForInteractable();
	
};
