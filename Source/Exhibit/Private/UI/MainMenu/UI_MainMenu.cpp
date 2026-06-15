// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainMenu/UI_MainMenu.h"
#include "Components/Button.h"
#include "ExhibitGameInstance/SubSystem/GameFlowSubsystem.h"
#include "ExhibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "UI/Settings/UI_SettingsWidget.h"

void UUI_MainMenu::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (StartButton)
		StartButton->OnClicked.AddUniqueDynamic(
			this, &UUI_MainMenu::OnStartClicked);
	if (SettingsButton)
		SettingsButton->OnClicked.AddUniqueDynamic(
			this, &UUI_MainMenu::OnSettingsClicked);
	if (QuitButton)
		QuitButton->OnClicked.AddUniqueDynamic(
			this, &UUI_MainMenu::OnQuitClicked);
}

void UUI_MainMenu::OnStartClicked()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (!GI) return;

	UGameFlowSubsystem* FlowSys = GI->GetSubsystem<UGameFlowSubsystem>();
	if (FlowSys)
	{
		FlowSys->SwitchState(EGameFlowState::Loading);
	}
}

void UUI_MainMenu::OnSettingsClicked()
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(GetWorld());
	if (!GI) return;

	UUIManagerSubsystem* UIMgr = GI->GetSubsystem<UUIManagerSubsystem>();
	if (UIMgr) UIMgr->PushUI(UIMgr->SettingsWidgetClass);
}

void UUI_MainMenu::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(
	  GetWorld(),
	  GetOwningPlayer(),
	  EQuitPreference::Quit,
	  false
  );
}



