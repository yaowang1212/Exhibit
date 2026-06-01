// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI_Loading.generated.h"

class UProgressBar;
class UTextBlock;
/**
 * 
 */
UCLASS()
class EXHIBIT_API UUI_Loading : public UUserWidget
{
	GENERATED_BODY()
public:
	void UpdateProgress(float Percent);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> LoadingProgressBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LoadingPercentText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LoadingHintText;

private:
	TArray<FString> HintTexts = {
		TEXT("博物馆珍藏了数千年的历史..."),
		TEXT("每一件展品都有自己的故事..."),
		TEXT("慢慢欣赏，感受历史的厚重..."),
	};
};
