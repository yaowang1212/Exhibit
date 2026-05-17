// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputSubsystems.h"
#include "ExhibitCharacter.generated.h"

//前置声明
class UInputMappingContext;
class UInputAction;
class UCameraComponent;
class UInventoryComponent;
class UInteractComponent;

UCLASS()
class EXHIBIT_API AExhibitCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AExhibitCharacter();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly,Category="Input")
	TObjectPtr<UInputMappingContext> DefaultContext;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly,Category="Input")
	TObjectPtr<UInputAction> MoveAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly,Category="Input")
	TObjectPtr<UInputAction> LookAction;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input | Sensitivity")
	float Sensitivity = 0.5f;
	
	
public:
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly,Category="Play|Camera")
	TObjectPtr<UCameraComponent> playCamera;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInventoryComponent> InventoryComp;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInteractComponent> InteractComp;
	

public:
	UFUNCTION()
	void Move(const FInputActionValue& value);
	
	UFUNCTION()
	void Look(const FInputActionValue& value);
	
	UFUNCTION()
	void Interact();
	
	
};
