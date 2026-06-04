#include "UI/SettingsInterface/UI_VideoSettings.h"
#include "Components/ComboBoxString.h"
#include "ExibitGameInstance/ExhibitGameInstance.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"

void UUI_VideoSettings::NativeConstruct()
{
    Super::NativeConstruct();

    bIsInitializing = true;

    // 从 UGameUserSettings 读取实际保存的窗口模式（持久化数据）
    UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
    CurrentWindowMode = UserSettings->GetFullscreenMode();

    // 同步到 GameInstance 以备其他系统使用
    UExhibitGameInstance* GI = Cast<UExhibitGameInstance>(
        UGameplayStatics::GetGameInstance(GetWorld()));
    if (GI)
    {
        GI->SavedWindowMode = CurrentWindowMode;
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

        FIntPoint CurrentRes = UserSettings->GetScreenResolution();
        ResolutionComboBox->SetSelectedOption(
            FString::Printf(TEXT("%dx%d"), CurrentRes.X, CurrentRes.Y));

        ResolutionComboBox->OnSelectionChanged.AddUniqueDynamic(
            this, &UUI_VideoSettings::OnResolutionChanged);
    }

    UpdateResolutionComboBox();

    bIsInitializing = false;
}

void UUI_VideoSettings::OnResolutionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
    if (bIsInitializing) return;

    TArray<FString> Parts;
    SelectedItem.ParseIntoArray(Parts, TEXT("x"));
    if (Parts.Num() == 2)
    {
        int32 Width = FCString::Atoi(*Parts[0]);
        int32 Height = FCString::Atoi(*Parts[1]);

        UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
        UserSettings->SetScreenResolution(FIntPoint(Width, Height));
        // 设置分辨率时同步窗口模式，确保引擎正确处理
        UserSettings->SetFullscreenMode(CurrentWindowMode);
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
    UGameUserSettings* UserSettings = GEngine->GetGameUserSettings();
    UserSettings->ApplySettings(false);
    UserSettings->SaveSettings();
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
