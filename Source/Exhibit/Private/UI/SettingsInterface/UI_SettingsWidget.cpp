// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/SettingsInterface/UI_SettingsWidget.h"

#include "Components/Button.h"
#include "Components/WidgetSwitcher.h"

void UUI_SettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	CurrentIndex = 0 ;
	
	ToggleSoundButton->OnClicked.AddDynamic(this,&UUI_SettingsWidget::ToggleSound);
	ToggleControlButton->OnClicked.AddDynamic(this,&UUI_SettingsWidget::ToggleControl);
	ToggleVideoButton->OnClicked.AddDynamic(this,&UUI_SettingsWidget::ToggleVideo);
	ToggleQuitButton->OnClicked.AddDynamic(this,&UUI_SettingsWidget::ToggleQuit);
}

void UUI_SettingsWidget::ToggleSound()
{
	CurrentIndex = 0;
	SetWidgetSwitcher(CurrentIndex);
}

void UUI_SettingsWidget::ToggleControl()
{
	CurrentIndex = 1;
	SetWidgetSwitcher(CurrentIndex);
}

void UUI_SettingsWidget::ToggleVideo()
{
	CurrentIndex = 2;
	SetWidgetSwitcher(CurrentIndex);
}

void UUI_SettingsWidget::ToggleQuit()
{
	CurrentIndex = 3;
	SetWidgetSwitcher(CurrentIndex);
}

void UUI_SettingsWidget::SetWidgetSwitcher(int32 Index)
{
	ToggleWidgetSwitcher->SetActiveWidgetIndex(Index);
}
