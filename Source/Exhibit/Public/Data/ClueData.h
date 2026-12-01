// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ClueData.generated.h"


// 线索类型
UENUM(BlueprintType)
enum class EClueType : uint8
{
	Inscription  UMETA(DisplayName = "铭文"),
	Symbol       UMETA(DisplayName = "符号"),
	Sound        UMETA(DisplayName = "声音"),
	Image        UMETA(DisplayName = "图像")
};

// 线索的用途
UENUM(BlueprintType)
enum class EClueUsage : uint8
{
	Combination  UMETA(DisplayName = "可组合"),  // 需要和其他线索组合才能揭示信息
	Direct       UMETA(DisplayName = "直接"),    // 单条线索直接揭示信息
	Key          UMETA(DisplayName = "钥匙")     // 不揭示文本，而是作为"钥匙"解锁关卡机关
};


// 线索组合后产生的结果
USTRUCT(BlueprintType)
struct FClueCombinationResult
{
	GENERATED_BODY()

	// 组合成功后揭示的文本
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combination")
	FText RevealedText;

	// 可选 TriggerTag —— 关卡蓝图或 Actor 通过它来判断自己是否应该触发
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combination")
	FName TriggerTag;

	// 组合成功后是否消耗这些线索
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combination")
	bool bConsumeClues = false;
};
