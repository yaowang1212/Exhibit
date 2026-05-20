// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_HUDWidget.generated.h"

class UTextBlock;
class UImage;

/**
 * 
 */
UCLASS()
class EXHIBIT_API UUI_HUDWidget : public UUserWidget
{
	GENERATED_BODY()


protected:
	// 准星
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Crosshair;
	
};
