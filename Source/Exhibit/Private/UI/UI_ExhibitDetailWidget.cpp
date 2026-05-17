// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/UI_ExhibitDetailWidget.h"

void UUI_ExhibitDetailWidget::SetExhibitData(UItemDefinitionDataAsset* InData)
{
	CurrentData = InData;
	// 后面细化 UI 时在这里填充各个控件的内容
}
