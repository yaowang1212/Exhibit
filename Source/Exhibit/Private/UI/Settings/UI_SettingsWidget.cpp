// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Settings/UI_SettingsWidget.h"

#include "Components/Button.h"
#include "Components/WidgetSwitcher.h"
#include "ExhibitGameInstance/SubSystem/AudioSFXSubsystem.h"
#include "Kismet/GameplayStatics.h"

void UUI_SettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	CurrentIndex = 0;

	if (ToggleSoundButton) ToggleSoundButton->OnClicked.AddUniqueDynamic(this, &UUI_SettingsWidget::ToggleSound);
	if (ToggleControlButton) ToggleControlButton->OnClicked.AddUniqueDynamic(this, &UUI_SettingsWidget::ToggleControl);
	if (ToggleVideoButton) ToggleVideoButton->OnClicked.AddUniqueDynamic(this, &UUI_SettingsWidget::ToggleVideo);
	if (ToggleQuitButton) ToggleQuitButton->OnClicked.AddUniqueDynamic(this, &UUI_SettingsWidget::ToggleQuit);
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
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (!GI) return;

	UAudioSFXSubsystem* SFXSys = GI->GetSubsystem<UAudioSFXSubsystem>();
	if (SFXSys) SFXSys->PlayUIClick();
}

void UUI_SettingsWidget::SetWidgetSwitcher(int32 Index)
{
	if (ToggleWidgetSwitcher) ToggleWidgetSwitcher->SetActiveWidgetIndex(Index);
}
