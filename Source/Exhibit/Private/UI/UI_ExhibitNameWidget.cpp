// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/UI_ExhibitNameWidget.h"
#include "Components/TextBlock.h"

void UUI_ExhibitNameWidget::SetExhibitName(const FText& InName)
{
	if (ExhibitNameText)
	{
		ExhibitNameText->SetText(InName);
	}
}
