// Fill out your copyright notice in the Description page of Project Settings.


#include "ExibitGameInstance/SubSystem/UIManagerSubsystem.h"
#include "Core/ExhibitPlayerController.h"
#include "UI/HUD/UI_HUDWidget.h"
#include "UI/UI_ExhibitDetailWidget.h"
#include "UI/SettingsInterface/UI_SettingsWidget.h"
#include "Kismet/GameplayStatics.h"

void UUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    UE_LOG(LogTemp, Log, TEXT("UI管理子系统初始化"));
}

APlayerController* UUIManagerSubsystem::GetPC() const
{
    return UGameplayStatics::GetPlayerController(
        GetGameInstance()->GetWorld(), 0);
}

void UUIManagerSubsystem::ShowHUD()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (!HUDWidget && HUDWidgetClass)
    {
        HUDWidget = CreateWidget<UUI_HUDWidget>(PC, HUDWidgetClass);
    }
    if (HUDWidget && !HUDWidget->IsInViewport())
    {
        HUDWidget->AddToViewport();
    }
}

void UUIManagerSubsystem::HideHUD()
{
    if (HUDWidget) HUDWidget->SetVisibility(ESlateVisibility::Hidden);
}

void UUIManagerSubsystem::ShowExhibitDetail(
    UItemDefinitionDataAsset* InData, AInteractableActorBase* Target)
{
    
    UE_LOG(LogTemp, Warning, TEXT("UIManager::ShowExhibitDetail 被调用"));
    
    APlayerController* PC = GetPC();
    if (!PC)
    {
        UE_LOG(LogTemp, Warning, TEXT("PC 为空"));
        return;
    }

    if (!ExhibitDetailWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("ExhibitDetailWidgetClass 为空，检查GameInstance配置"));
        return;
    }

    if (!ExhibitDetailWidget)
    {
        ExhibitDetailWidget = CreateWidget<UUI_ExhibitDetailWidget>(
            PC, ExhibitDetailWidgetClass);
        UE_LOG(LogTemp, Warning, TEXT("创建了 ExhibitDetailWidget"));
    }

    if (ExhibitDetailWidget)
    {
        ExhibitDetailWidget->SetExhibitData(InData);
        ExhibitDetailWidget->AddToViewport();
        UE_LOG(LogTemp, Warning, TEXT("ExhibitDetailWidget 已添加到视口"));

        PC->bShowMouseCursor = true;
        FInputModeGameAndUI InputMode;
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    }
    
}

void UUIManagerSubsystem::HideExhibitDetail()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (ExhibitDetailWidget)
    {
        
        ExhibitDetailWidget->RemoveFromParent();
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
    }
}

bool UUIManagerSubsystem::IsDetailOpen() const
{
    return ExhibitDetailWidget && ExhibitDetailWidget->IsInViewport();
}

void UUIManagerSubsystem::ShowSettings()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (!SettingsWidget && SettingsWidgetClass)
    {
        SettingsWidget = CreateWidget<UUI_SettingsWidget>(PC, SettingsWidgetClass);
    }
    if (SettingsWidget)
    {
        SettingsWidget->AddToViewport();
        PC->bShowMouseCursor = true;
        FInputModeGameAndUI InputMode;
        InputMode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(InputMode);
    }
}

void UUIManagerSubsystem::HideSettings()
{
    APlayerController* PC = GetPC();
    if (!PC) return;

    if (SettingsWidget)
    {
        SettingsWidget->RemoveFromParent();
        PC->bShowMouseCursor = false;
        PC->SetInputMode(FInputModeGameOnly());
    }
}

bool UUIManagerSubsystem::IsSettingsOpen() const
{
    return SettingsWidget && SettingsWidget->IsInViewport();
}

void UUIManagerSubsystem::HandleEscPressed()
{
    if (IsDetailOpen())
    {
        // 通知 PlayerController 走完整的结束流程
        APlayerController* PC = GetPC();
        if (AExhibitPlayerController* ExhibitPC = Cast<AExhibitPlayerController>(PC))
        {
            ExhibitPC->HideExhibitDetail();
        }
        return;
    }
    if (IsSettingsOpen())
    {
        HideSettings();
        return;
    }
    ShowSettings();
    
}