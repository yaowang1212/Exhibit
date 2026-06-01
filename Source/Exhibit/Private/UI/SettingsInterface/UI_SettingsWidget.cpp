// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/SettingsInterface/UI_SettingsWidget.h"

#include "Components/Button.h"
#include "Components/WidgetSwitcher.h"
#include "ExibitGameInstance/AudioSFXSubsystem.h"
#include "Kismet/GameplayStatics.h"

void UUI_SettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	CurrentIndex = 0 ;
	
	ToggleSoundButton->OnClicked.AddUniqueDynamic(this,&UUI_SettingsWidget::ToggleSound);
	ToggleControlButton->OnClicked.AddUniqueDynamic(this,&UUI_SettingsWidget::ToggleControl);
	ToggleVideoButton->OnClicked.AddUniqueDynamic(this,&UUI_SettingsWidget::ToggleVideo);
	ToggleQuitButton->OnClicked.AddUniqueDynamic(this,&UUI_SettingsWidget::ToggleQuit);
}

void UUI_SettingsWidget::ToggleSound()
{
	PlayClickedSound();
	CurrentIndex = 0;
	SetWidgetSwitcher(CurrentIndex);
}

void UUI_SettingsWidget::ToggleControl()
{
	PlayClickedSound();
	CurrentIndex = 1;
	SetWidgetSwitcher(CurrentIndex);
}

void UUI_SettingsWidget::ToggleVideo()
{
	PlayClickedSound();
	CurrentIndex = 2;
	SetWidgetSwitcher(CurrentIndex);
}

void UUI_SettingsWidget::ToggleQuit()
{
	PlayClickedSound();
	CurrentIndex = 3;
	SetWidgetSwitcher(CurrentIndex);
}

void UUI_SettingsWidget::PlayClickedSound()
{
	UAudioSFXSubsystem* SFXSys = UGameplayStatics::GetGameInstance(GetWorld())
		->GetSubsystem<UAudioSFXSubsystem>();
	if (SFXSys) SFXSys->PlayUIClick();
}

void UUI_SettingsWidget::SetWidgetSwitcher(int32 Index)
{
	ToggleWidgetSwitcher->SetActiveWidgetIndex(Index);
}
