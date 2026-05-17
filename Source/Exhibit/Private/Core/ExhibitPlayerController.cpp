// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ExhibitPlayerController.h"
#include "UI/UI_ExhibitDetailWidget.h"
#include "Core/ExhibitCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"


void AExhibitPlayerController::ShowExhibitDetail(UItemDefinitionDataAsset* InData)
{
	// 第一次打开时创建，之后复用
	if (!ExhibitDetailWidget)
	{
		ExhibitDetailWidget = CreateWidget<UUI_ExhibitDetailWidget>(this, ExhibitDetailWidgetClass);
	}

	if (ExhibitDetailWidget)
	{
		ExhibitDetailWidget->SetExhibitData(InData);
		ExhibitDetailWidget->AddToViewport();

		// 显示鼠标
		bShowMouseCursor = true;

		// 改成 GameAndUI，UI 打开时 F 键仍然能被游戏接收到
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
	
	// 只锁定移动，不影响其他输入
	if (AExhibitCharacter* ExhibitChar = Cast<AExhibitCharacter>(GetPawn()))
	{
		ExhibitChar->GetCharacterMovement()->DisableMovement();
	}
	
}

void AExhibitPlayerController::HideExhibitDetail()
{
	if (ExhibitDetailWidget)
	{
		ExhibitDetailWidget->RemoveFromParent();

		// 隐藏鼠标
		bShowMouseCursor = false;

		// 恢复游戏输入
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
	}
	
	// 恢复移动
	if (AExhibitCharacter* ExhibitChar = Cast<AExhibitCharacter>(GetPawn()))
	{
		ExhibitChar->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

bool AExhibitPlayerController::IsDetailOpen() const
{
	return ExhibitDetailWidget && ExhibitDetailWidget->IsInViewport();
}
