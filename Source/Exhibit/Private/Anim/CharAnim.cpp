// Fill out your copyright notice in the Description page of Project Settings.


#include "Anim/CharAnim.h"
#include "Core/ExhibitCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KismetAnimationLibrary.h"

void UCharAnim::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	
	// 缓存角色引用，只找一次
	OwnerCharacter = Cast<AExhibitCharacter>(TryGetPawnOwner());
}

void UCharAnim::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	
	if (!OwnerCharacter) return;

	FVector Velocity = OwnerCharacter->GetVelocity();
    
	// 计算速度大小，忽略Z轴（不计算跳跃速度）
	Velocity.Z = 0.f;
	Speed = Velocity.Size();

	// 计算移动方向和角色朝向的夹角
	Direction = UKismetAnimationLibrary::CalculateDirection(Velocity,OwnerCharacter->GetActorRotation());
}
