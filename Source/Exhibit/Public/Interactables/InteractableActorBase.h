// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableActorBase.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UDataTable;
class UItemDefinitionDataAsset;
class UWidgetComponent;


UCLASS()
class EXHIBIT_API AInteractableActorBase : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AInteractableActorBase();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

public:
	
	UPROPERTY(EditInstanceOnly,category = "InteractableData | ID ")
	FName ID;
	
	UPROPERTY(EditAnywhere,Category = "InteractableData | Table")
	TObjectPtr<UDataTable> InteractableDataTable;
	
	UPROPERTY(VisibleDefaultsOnly,BlueprintReadOnly,Category="InteractableData | Mesh")
	TObjectPtr<UStaticMeshComponent> ExhibitMesh;
	
	UPROPERTY(VisibleAnywhere,Category = "InteractableData | Reference Item")
	TObjectPtr<UItemDefinitionDataAsset> ReferenceItem;
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly ,Category = "InteractableData | Sphere")
	TObjectPtr<USphereComponent> SphereComponent;
	
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="InteractableData | Widget")
	TObjectPtr<UWidgetComponent> InteractableWidget;
	
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override; // ✅ 加上 virtual 和 override
#endif
	
	void Initialize();
	
	void ShowWidget();
	
	void HideWidget();
	
	UFUNCTION(BlueprintImplementableEvent)
	void ItemAscending();
	
	UFUNCTION()
	void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
