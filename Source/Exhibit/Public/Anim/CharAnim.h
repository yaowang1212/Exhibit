// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CharAnim.generated.h"

class AExhibitCharacter;
/**
 * 
 */
UCLASS()
class EXHIBIT_API UCharAnim : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	// 角色引用，BeginPlay 时缓存一次
	UPROPERTY()
	TObjectPtr<AExhibitCharacter> OwnerCharacter;

	// 喂给混合空间的两个变量
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float Speed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float Direction = 0.f;
	
};
