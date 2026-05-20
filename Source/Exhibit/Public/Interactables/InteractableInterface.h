// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractableInterface.generated.h"

// This class does not need to be modified.
UINTERFACE()
class UInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class EXHIBIT_API IInteractableInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	
	UFUNCTION(BlueprintNativeEvent)
	void ShowWidget();

	UFUNCTION(BlueprintNativeEvent)
	void HideWidget();

	UFUNCTION(BlueprintNativeEvent)
	void OnInteract(AActor* Interactor);
	
	UFUNCTION(BlueprintNativeEvent)
	void OnShowWidget();

	UFUNCTION(BlueprintNativeEvent)
	void OnHideWidget();
	
};
