// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/ClueData.h"
#include "ClueDataAsset.generated.h"

UCLASS()
class EXHIBIT_API UClueDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// === 基本信息 ===

	// 线索唯一标识，如 "Clue_BronzeInscription"
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue|Basic")
	FName ClueID;

	// 线索名称，如 "青铜铭文·子"
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue|Basic")
	FText DisplayName;

	// 线索类型
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue|Basic")
	EClueType ClueType = EClueType::Inscription;

	// 线索用途
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue|Basic")
	EClueUsage Usage = EClueUsage::Direct;

	// === 线索内容 ===

	// 线索的核心文本——玩家"发现"后看到的内容
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue|Content")
	FText ClueContent;

	// 线索图标（可选）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue|Content")
	TSoftObjectPtr<UTexture2D> ClueIcon;

	// === 组合规则（仅 Usage == Combination 时生效）===

	// 和哪些线索组合（通过 ClueID 引用）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue|Combination",
		meta = (EditCondition = "Usage == EClueUsage::Combination"))
	TArray<FName> CombineWithClues;

	// 组合结果
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clue|Combination",
		meta = (EditCondition = "Usage == EClueUsage::Combination"))
	FClueCombinationResult CombinationResult;
};
