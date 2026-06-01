// Fill out your copyright notice in the Description page of Project Settings.


#include "Interactables/InteractComponent.h"
#include "Interactables/InteractableActorBase.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "DrawDebugHelpers.h"
#include "Core/ExhibitPlayerController.h"
#include "Data/ItemDefinitionDataAsset.h"
#include "ExibitGameInstance/AudioSFXSubsystem.h"
#include "Kismet/GameplayStatics.h"

// Sets default values for this component's properties
UInteractComponent::UInteractComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	// ...
}


// Called when the game starts
void UInteractComponent::BeginPlay()
{
	Super::BeginPlay();
	
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1,5,FColor::Green,FString::Printf(TEXT("交互组件初始化")));
	}

	// ...
	// BeginPlay 时找到 Owner 身上的摄像机缓存起来
	// 为什么在 BeginPlay 找而不是 Tick？
	// 因为摄像机不会变，每帧都 GetComponentByClass 很浪费
	if (AActor* Owner = GetOwner())
	{
		OwnerCamera = Owner->FindComponentByClass<UCameraComponent>();
	}
	
}


// Called every frame
void UInteractComponent::TickComponent(float DeltaTime, ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
	TraceForInteractable();
}


void UInteractComponent::TryInteract()
{
	AExhibitPlayerController* PC = Cast<AExhibitPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));
    
	if (!PC) return;

	// 如果 UI 已经打开，按 F 就关闭
	if (PC->IsDetailOpen())
	{
		PC->HideExhibitDetail();
		return;
	}

	// UI 没开，检查当前是否有交互目标
	if (CurrentInteractable.IsValid())
	{
		AInteractableActorBase* Interactable = Cast<AInteractableActorBase>(CurrentInteractable.Get());
		if (Interactable && Interactable->ReferenceItem)
		{
			// 播放交互音效
			UAudioSFXSubsystem* SFXSys = UGameplayStatics::GetGameInstance(GetWorld())
				->GetSubsystem<UAudioSFXSubsystem>();
			if (SFXSys)
			{
				SFXSys->PlayInteractSound(Interactable->GetActorLocation());
			}
			
			PC->ShowExhibitDetail(Interactable->ReferenceItem, Interactable);
		}
	}
}

void UInteractComponent::TraceForInteractable()
{
	// 摄像机无效就不做检测
	if (!OwnerCamera.IsValid()) return;

	// 射线起点是摄像机位置，方向是摄像机朝向
	// 为什么用摄像机而不是角色位置？
	// 因为第一人称视角，玩家"看"的方向就是摄像机方向
	FVector Start = OwnerCamera->GetComponentLocation();
	FVector End = Start + OwnerCamera->GetForwardVector() * TraceDistance;

	FHitResult HitResult;
	FCollisionQueryParams Params;
    
	// 忽略自己，不然射线会打到自己身上
	Params.AddIgnoredActor(GetOwner());

	bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		Start,
		End,
		ECC_GameTraceChannel1, // 
		Params
	);
	
	
	if (bDebug)
	{
		// ====== 调试显示 ======
		if (bHit && Cast<AInteractableActorBase>(HitResult.GetActor()))
		{
			// 打到交互物体：绿色
			DrawDebugLine(GetWorld(), Start, HitResult.ImpactPoint, FColor::Green, false, -1, 0, 1.5f);
			DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 2.f, 8, FColor::Green, false, -1);
		}
		else
		{
			// 没打到或打到普通物体：红色
			DrawDebugLine(GetWorld(), Start, End, FColor::Red, false, -1, 0, 1.5f);
		}
		// ====== 调试结束 ======
	}
	

	// 尝试把打到的 Actor 转成 InteractableActorBase
	// 如果没打到或者打到的不是交互物体，HitInteractable 就是 nullptr
	//AInteractableActorBase* HitInteractable = nullptr;
	
	IInteractableInterface* HitInteractable = nullptr;
	
	if (bHit && HitResult.GetActor())
	{
		HitInteractable = Cast<IInteractableInterface>(HitResult.GetActor());
	}

	// 只有目标发生变化时才更新
	// 为什么要判断变化？
	// 因为每帧都调用 ShowWidget/HideWidget 没有意义，只在切换时处理一次就够了
	if (HitInteractable != Cast<IInteractableInterface>(CurrentInteractable.Get()))
	{
		// 隐藏上一个
		if (CurrentInteractable.IsValid())
		{
			IInteractableInterface* OldInteractable = Cast<IInteractableInterface>(CurrentInteractable.Get());
			if (OldInteractable)
			{
				IInteractableInterface::Execute_HideWidget(CurrentInteractable.Get());
			}
		}

		// 显示新的
		if (HitInteractable)
		{
			IInteractableInterface::Execute_ShowWidget(HitResult.GetActor());
			CurrentInteractable = HitResult.GetActor();
		}
		else
		{
			CurrentInteractable = nullptr;
		}
	}
}

