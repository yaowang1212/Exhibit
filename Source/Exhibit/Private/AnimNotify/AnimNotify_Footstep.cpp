// Fill out your copyright notice in the Description page of Project Settings.


#include "AnimNotify/AnimNotify_Footstep.h"
#include "ExhibitGameInstance/SubSystem/AudioSFXSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void UAnimNotify_Footstep::Notify(USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (!MeshComp || !MeshComp->GetOwner())
	{
		UE_LOG(LogTemp, Warning, TEXT("MeshComp 或 Owner 为空"));
		return;
	}

	UGameInstance* GI = UGameplayStatics::GetGameInstance(MeshComp->GetWorld());
	if (!GI)
	{
		UE_LOG(LogTemp, Warning, TEXT("GameInstance 为空"));
		return;
	}

	UAudioSFXSubsystem* SFXSys = GI->GetSubsystem<UAudioSFXSubsystem>();
	if (!SFXSys)
	{
		UE_LOG(LogTemp, Warning, TEXT("SFXSubsystem 为空"));
		return;
	}
	
	SFXSys->PlayFootstep(MeshComp->GetOwner()->GetActorLocation());
}