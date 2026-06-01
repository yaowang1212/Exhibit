// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/UI_ExhibitDetailWidget.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDataAsset.h"
#include "Data/ItemData.h"
#include "Components/Image.h"
#include "Styling/SlateBrush.h"


void UUI_ExhibitDetailWidget::SetExhibitData(UItemDefinitionDataAsset* InData)
{ 
	if (!InData) return;
	CurrentData = InData;
	// 后面细化 UI 时在这里填充各个控件的内容
	
	if (ExhibitNameText)
	{
		ExhibitNameText->SetText(InData->Name);
	}
	
	if (ExhibitTypeText)
	{
		FText TypeText;
		switch (InData->Type)
		{
		case EItemType::Tool:
			TypeText=FText::FromString(TEXT("类型:工具"));
			break;
		case EItemType::CulturalRelic:
			TypeText=FText::FromString(TEXT("类型:文物"));
			break;
		default:
			TypeText=FText::FromString(TEXT("类型:未标注"));
			break;
		}
		
		ExhibitTypeText->SetText(TypeText);
	}
	
	if (ExhibitDescriptionText)
	{
		ExhibitDescriptionText->SetText(InData->Description);
	}
	
	if (CloseHintText)
	{
		CloseHintText->SetText(FText::FromString(TEXT("F/ESC退出")));
	}
	
	if (ExhibitPreviewImage && PreviewRenderTarget)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(PreviewRenderTarget);
		Brush.ImageSize = FVector2D(PreviewRenderTarget->SizeX, PreviewRenderTarget->SizeY);
		ExhibitPreviewImage->SetBrush(Brush);
	}
}
