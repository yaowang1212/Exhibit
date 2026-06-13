#include "UI/Exhibit/UI_ExhibitDetailWidget.h"
#include "Components/TextBlock.h"
#include "Data/ItemDefinitionDataAsset.h"
#include "Data/ItemData.h"
#include "Components/Image.h"
#include "Styling/SlateBrush.h"
#include "Core/ExhibitPlayerController.h"
#include "Core/Component/InspectSystemComp.h"
#include "Input/Reply.h"

void UUI_ExhibitDetailWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 设置预览图片为 SelfHitTestInvisible，让鼠标事件能穿透到父 Widget
	if (ExhibitPreviewImage)
	{
		ExhibitPreviewImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	// 从 InspectComp 获取 RenderTarget
	UpdatePreviewImage();
}

void UUI_ExhibitDetailWidget::SetExhibitData(UItemDefinitionDataAsset* InData)
{
	if (!InData) return;
	CurrentData = InData;

	if (ExhibitNameText)
	{
		ExhibitNameText->SetText(InData->Name);
	}

	if (ExhibitTypeText)
	{
		FText TypeText;
		switch (InData->Type)
		{
		case EItemType::Item:
			TypeText = FText::FromString(TEXT("类型:物品"));
			break;
		case EItemType::CulturalRelic:
			TypeText = FText::FromString(TEXT("类型:文物"));
			break;
		default:
			TypeText = FText::FromString(TEXT("类型:未标注"));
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
		CloseHintText->SetText(FText::FromString(TEXT("ESC退出")));
	}

	// 从 InspectComp 获取 Runtime 创建的 RenderTarget
	// 不使用蓝图中静态设置的 PreviewRenderTarget，因为 SceneCapture
	// 现在强制在 C++ 中创建新 RT，蓝图引用的旧资产已不适用
	if (ExhibitPreviewImage)
	{
		UpdatePreviewImage();
	}
}

void UUI_ExhibitDetailWidget::UpdatePreviewImage()
{
	if (!ExhibitPreviewImage) return;

	// 从 PlayerController 的 InspectComp 获取 RenderTarget
	AExhibitPlayerController* PC = Cast<AExhibitPlayerController>(GetOwningPlayer());
	if (!PC || !PC->InspectComp) return;

	UTextureRenderTarget2D* RT = PC->InspectComp->GetPreviewRenderTarget();
	if (!RT) return;

	FSlateBrush Brush;
	Brush.SetResourceObject(RT);
	Brush.ImageSize = FVector2D(RT->SizeX, RT->SizeY);
	ExhibitPreviewImage->SetBrush(Brush);

	// 缓存引用以便在蓝图中可以看见
	PreviewRenderTarget = RT;
}

FReply UUI_ExhibitDetailWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsDragging = true;
		LastMousePosition = InMouseEvent.GetScreenSpacePosition();
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return FReply::Unhandled();
}

FReply UUI_ExhibitDetailWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

FReply UUI_ExhibitDetailWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bIsDragging) return FReply::Unhandled();

	FVector2D CurrentPos = InMouseEvent.GetScreenSpacePosition();
	FVector2D Delta = CurrentPos - LastMousePosition;
	LastMousePosition = CurrentPos;

	AExhibitPlayerController* PC = Cast<AExhibitPlayerController>(GetOwningPlayer());
	if (PC && PC->InspectComp)
	{
		PC->InspectComp->RotateCamera(Delta.X * RotationSensitivity, -Delta.Y * RotationSensitivity);
	}

	return FReply::Handled();
}

FReply UUI_ExhibitDetailWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	AExhibitPlayerController* PC = Cast<AExhibitPlayerController>(GetOwningPlayer());
	if (PC && PC->InspectComp)
	{
		PC->InspectComp->ZoomCamera(InMouseEvent.GetWheelDelta());
	}
	return FReply::Handled();
}
