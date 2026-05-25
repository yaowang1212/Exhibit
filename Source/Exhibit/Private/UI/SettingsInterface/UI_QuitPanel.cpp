// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/SettingsInterface/UI_QuitPanel.h"
#include "Components/Button.h"

void UUI_QuitPanel::NativeConstruct()
{
	Super::NativeConstruct();
	
	QUIT->OnClicked.AddDynamic(this,&UUI_QuitPanel::QUIT_Clicked);
}

void UUI_QuitPanel::QUIT_Clicked()
{
	
}
