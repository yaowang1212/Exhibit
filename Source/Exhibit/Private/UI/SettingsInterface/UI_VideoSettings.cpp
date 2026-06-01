#include "UI/SettingsInterface/UI_VideoSettings.h"
#include "Components/ComboBoxString.h"
#include "ExibitGameInstance/ExhibitGameInstance.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"

void UUI_VideoSettings::NativeConstruct()
{
    Super::NativeConstruct();
    
    // 初始化开始，忽略事件
    bIsInitializing = true;

    UExhibitGameInstance* GI = Cast<UExhibitGameInstance>(
        UGameplayStatics::GetGameInstance(GetWorld()));
    if (GI)
    {
        CurrentWindowMode = GI->SavedWindowMode;
    }

    if (WindowModeComboBox)
    {
        WindowModeComboBox->ClearOptions();
        WindowModeComboBox->AddOption(TEXT("全屏"));
        WindowModeComboBox->AddOption(TEXT("窗口"));

        if (CurrentWindowMode == EWindowMode::WindowedFullscreen ||
            CurrentWindowMode == EWindowMode::Fullscreen)
            WindowModeComboBox->SetSelectedOption(TEXT("全屏"));
        else
            WindowModeComboBox->SetSelectedOption(TEXT("窗口"));

        WindowModeComboBox->OnSelectionChanged.AddUniqueDynamic(
            this, &UUI_VideoSettings::OnWindowModeChanged);
    }

    if (ResolutionComboBox)
    {
        ResolutionComboBox->ClearOptions();
        ResolutionComboBox->AddOption(TEXT("1280x720"));
        ResolutionComboBox->AddOption(TEXT("1920x1080"));
        ResolutionComboBox->AddOption(TEXT("2560x1440"));

        FIntPoint CurrentRes = GEngine->GetGameUserSettings()->GetScreenResolution();
        ResolutionComboBox->SetSelectedOption(
            FString::Printf(TEXT("%dx%d"), CurrentRes.X, CurrentRes.Y));

        ResolutionComboBox->OnSelectionChanged.AddUniqueDynamic(
            this, &UUI_VideoSettings::OnResolutionChanged);
    }

    UpdateResolutionComboBox();
    
    // 初始化结束，开始响应事件
    bIsInitializing = false;
}

void UUI_VideoSettings::OnResolutionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
    
    if (bIsInitializing) return; 
    
    // 解析分辨率字符串
    TArray<FString> Parts;
    SelectedItem.ParseIntoArray(Parts, TEXT("x"));
    if (Parts.Num() == 2)
    {
        int32 Width = FCString::Atoi(*Parts[0]);
        int32 Height = FCString::Atoi(*Parts[1]);
        GEngine->GetGameUserSettings()->SetScreenResolution(FIntPoint(Width, Height));
        ApplySettings();
    }
}

void UUI_VideoSettings::OnWindowModeChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
    if (bIsInitializing) return; 
    
    if (SelectedItem == TEXT("全屏"))
    {
        CurrentWindowMode = EWindowMode::WindowedFullscreen;
        
        FDisplayMetrics DisplayMetrics;
        FDisplayMetrics::RebuildDisplayMetrics(DisplayMetrics);
        GEngine->GetGameUserSettings()->SetScreenResolution(
            FIntPoint(DisplayMetrics.PrimaryDisplayWidth, DisplayMetrics.PrimaryDisplayHeight));
    }
    else
    {
        CurrentWindowMode = EWindowMode::Windowed;
    }
    
    // 保存到 GameInstance
    UExhibitGameInstance* GI = Cast<UExhibitGameInstance>(
        UGameplayStatics::GetGameInstance(GetWorld()));
    if (GI)
    {
        GI->SavedWindowMode = CurrentWindowMode;
        UE_LOG(LogTemp, Warning, TEXT("保存窗口模式: %d"), (int32)CurrentWindowMode);
    }

    GEngine->GetGameUserSettings()->SetFullscreenMode(CurrentWindowMode);
    ApplySettings();
    UpdateResolutionComboBox();
}

void UUI_VideoSettings::ApplySettings()
{
    GEngine->GetGameUserSettings()->ApplySettings(false);
}

void UUI_VideoSettings::UpdateResolutionComboBox()
{
    if (!ResolutionComboBox) return;

    if (CurrentWindowMode == EWindowMode::WindowedFullscreen ||
        CurrentWindowMode == EWindowMode::Fullscreen)
    {
        ResolutionComboBox->SetIsEnabled(false);
        FDisplayMetrics DisplayMetrics;
        FDisplayMetrics::RebuildDisplayMetrics(DisplayMetrics);
        ResolutionComboBox->SetSelectedOption(FString::Printf(TEXT("%dx%d"),
            DisplayMetrics.PrimaryDisplayWidth,
            DisplayMetrics.PrimaryDisplayHeight));
    }
    else
    {
        ResolutionComboBox->SetIsEnabled(true);
    }
}
