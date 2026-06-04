// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/SettingsInterface/UI_QuitPanel.h"
#include "Components/Button.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"

void UUI_QuitPanel::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (QUIT) QUIT->OnClicked.AddUniqueDynamic(this, &UUI_QuitPanel::QUIT_Clicked);
}

void UUI_QuitPanel::QUIT_Clicked()
{
	//退出游戏
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this,0);
	if (PlayerController)
	{
		UKismetSystemLibrary::QuitGame(
		this,
		PlayerController,
		EQuitPreference::Quit,
		false);
	}
}
