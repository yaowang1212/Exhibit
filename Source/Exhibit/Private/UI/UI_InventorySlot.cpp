// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/UI_InventorySlot.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Data/ItemDefinitionDataAsset.h"
#include "Data/ItemData.h"


void UUI_InventorySlot::SetItemData(UItemDefinitionDataAsset* InData)
{
	ItemData = InData;

	if (ItemData)
	{
		if (ItemNameText)
		{
			ItemNameText->SetText(ItemData->Name);
		}

		if (ItemIcon)
		{
			UTexture2D* Icon = ItemData->ItemIcon.LoadSynchronous();
			ItemIcon->SetBrushFromTexture(Icon);
			if (Icon)
			{
				// 用纹理实际尺寸作为笔刷参考，配合 Uniform 缩放不变形
				FSlateBrush& Brush = ItemIcon->Brush;
				Brush.ImageSize = FVector2D(Icon->GetSizeX(), Icon->GetSizeY());
				Brush.DrawAs = ESlateBrushDrawType::Image;
			}
		}

		if (ItemTypeText)
		{
			FText TypeText;
			switch (ItemData->Type)
			{
			case EItemType::Item:
				TypeText = FText::FromString(TEXT("工具"));
				break;
			case EItemType::CulturalRelic:
				TypeText = FText::FromString(TEXT("文物"));
				break;
			default:
				TypeText = FText::FromString(TEXT("未知"));
				break;
			}
			ItemTypeText->SetText(TypeText);
		}
	}
	else
	{
		if (ItemNameText)
		{
			ItemNameText->SetText(FText::GetEmpty());
		}
		if (ItemIcon)
		{
			ItemIcon->SetBrushFromTexture(nullptr);
		}
		if (ItemTypeText)
		{
			ItemTypeText->SetText(FText::GetEmpty());
		}
	}

	BP_OnSlotUpdated();
}


void UUI_InventorySlot::ClearItemData()
{
	SetItemData(nullptr);
}
