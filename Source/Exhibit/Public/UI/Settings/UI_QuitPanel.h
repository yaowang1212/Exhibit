// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_QuitPanel.generated.h"

class UButton;

/**
 * 
 */
UCLASS()
class EXHIBIT_API UUI_QuitPanel : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	
public:
	
	UFUNCTION()
	void QUIT_Clicked();
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> QUIT;
	
};
