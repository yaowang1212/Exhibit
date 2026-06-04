// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/LoadingUI/UI_Loading.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UUI_Loading::NativeConstruct()
{
	Super::NativeConstruct();

	// 随机选一条提示文字
	if (LoadingHintText && HintTexts.Num() > 0)
	{
		const int32 RandIndex = FMath::RandRange(0, HintTexts.Num() - 1);
		LoadingHintText->SetText(FText::FromString(HintTexts[RandIndex]));
	}

	// 初始化进度为 0
	SmoothProgress = 0.f;
	TargetProgress = 0.f;
	UpdateProgress(0.f);
}

void UUI_Loading::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!FMath::IsNearlyEqual(SmoothProgress, TargetProgress, 0.5f))
	{
		// 每秒钟前进 80%，让进度条平滑追赶目标值
		SmoothProgress = FMath::FInterpTo(SmoothProgress, TargetProgress, InDeltaTime, 0.8f);

		if (LoadingProgressBar)
		{
			LoadingProgressBar->SetPercent(SmoothProgress / 100.f);
		}
		if (LoadingPercentText)
		{
			LoadingPercentText->SetText(
				FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(SmoothProgress)))
			);
		}
	}
}

void UUI_Loading::UpdateProgress(float Percent)
{
	// Clamp 到合法范围
	Percent = FMath::Clamp(Percent, 0.f, 100.f);

	// 只在初始化（回到 0）或者进度回退时直接跳转
	if (FMath::IsNearlyZero(Percent) || Percent < TargetProgress)
	{
		SmoothProgress = Percent;
		TargetProgress = Percent;
		if (LoadingProgressBar)
		{
			LoadingProgressBar->SetPercent(Percent / 100.f);
		}
		if (LoadingPercentText)
		{
			LoadingPercentText->SetText(
				FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Percent)))
			);
		}
		return;
	}

	// 正常向前推进：更新目标值，让 NativeTick 做平滑插值
	TargetProgress = Percent;
}