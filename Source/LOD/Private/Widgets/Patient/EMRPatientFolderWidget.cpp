#include "Widgets/Patient/EMRPatientFolderWidget.h"

#include "Widgets/Patient/EMRPatientUIController.h"
#include "Widgets/Patient/EMRPatientUIData.h"
#include "Framework/EMRLocalizationSubsystem.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"


void UEMRPatientFolderWidget::NativeConstruct()
{
    Super::NativeConstruct();
}


void UEMRPatientFolderWidget::NativeDestruct()
{
    Cleanup();
    Super::NativeDestruct();
}


void UEMRPatientFolderWidget::InitializePatientFolder(UEMRPatientUIController* InUIController)
{
    if (!InUIController)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientFolder] InitializePatientFolder called with null UIController"));
        return;
    }
	UE_LOG(LogTemp, Warning, TEXT("[PatientFolder] InitializePatientFolder called"));

    // Cleanup previous bindings if any
    Cleanup();

    UIController = InUIController;

    // Bind to UIController events
    UIController->OnVitalStatsUpdated.AddDynamic(this, &UEMRPatientFolderWidget::OnVitalStatsUpdated);
    UIController->OnPhaseChanged.AddDynamic(this, &UEMRPatientFolderWidget::OnPhaseChanged);

    // Initial update
    FEMRPatientUIData InitialData = UIController->GetPatientUIData();
    OnVitalStatsUpdated(InitialData);
}


void UEMRPatientFolderWidget::Cleanup()
{
    if (UIController)
    {
        UIController->OnVitalStatsUpdated.RemoveDynamic(this, &UEMRPatientFolderWidget::OnVitalStatsUpdated);
        UIController->OnPhaseChanged.RemoveDynamic(this, &UEMRPatientFolderWidget::OnPhaseChanged);
        UIController = nullptr;
    }
}


void UEMRPatientFolderWidget::OnVitalStatsUpdated(const FEMRPatientUIData& UIData)
{
    if (!UIData.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientFolder] Received invalid UIData"));
        return;
    }

	UE_LOG(LogTemp, Log, TEXT("[PatientFolder] OnVitalStatsUpdated called - Name: %s, Age: %d"),
	*UIData.FullName.ToString(), UIData.Age);

	UE_LOG(LogTemp, Log, TEXT("[PatientFolder] Text_FullName: %s, Text_Age: %s, Text_BloodType: %s"),
	Text_FullName ? TEXT("Valid") : TEXT("NULL"),
	Text_Age ? TEXT("Valid") : TEXT("NULL"),
	Text_BloodType ? TEXT("Valid") : TEXT("NULL"));
	
    UEMRLocalizationSubsystem* LocalizationSubsystem = GetGameInstance()->GetSubsystem<UEMRLocalizationSubsystem>();
    if (!LocalizationSubsystem)
    {
        UE_LOG(LogTemp, Error, TEXT("[PatientFolder] LocalizationSubsystem not available"));
        return;
    }

    // Identity
    if (Text_FullName)
    {
        Text_FullName->SetText(UIData.FullName);
    	UE_LOG(LogTemp, Log, TEXT("[PatientFolder] SetText(FullName) = %s"), *UIData.FullName.ToString());
    }

    if (Text_Age)
    {
        Text_Age->SetText(FText::AsNumber(UIData.Age));
    }

    if (Text_BloodType)
    {
        Text_BloodType->SetText(LocalizationSubsystem->GetLocalizedTag(UIData.BloodType));
    }

    if (Text_PatientType)
    {
        Text_PatientType->SetText(LocalizationSubsystem->GetLocalizedTag(UIData.PatientType));
    }

    if (Image_Portrait)
    {
        // Load portrait texture asynchronously
        if (UIData.Portrait.IsValid())
        {
            UTexture2D* Portrait = UIData.Portrait.Get();
            if (Portrait)
            {
                Image_Portrait->SetBrushFromTexture(Portrait);
            }
        }
    }

    // Medical
    if (Text_Pathologies)
    {
    	TArray<FGameplayTag> PathologiesArray;
    	UIData.Pathologies.GetGameplayTagArray(PathologiesArray);
    	Text_Pathologies->SetText(LocalizationSubsystem->GetLocalizedList(PathologiesArray));
    }

    if (Text_Symptoms)
    {
    	TArray<FGameplayTag> SymptomsArray;
    	UIData.Symptoms.GetGameplayTagArray(SymptomsArray);
    	Text_Symptoms->SetText(LocalizationSubsystem->GetLocalizedList(SymptomsArray));
    }

    // Phase
    if (Text_CurrentPhase)
    {
        Text_CurrentPhase->SetText(LocalizationSubsystem->GetLocalizedTag(UIData.CurrentPhase));
    }

	
    // Vital Stats
    if (Text_HeartRate)
    {
        Text_HeartRate->SetText(FText::AsNumber(FMath::RoundToInt(UIData.HeartRate)));
    }

    if (Text_BloodPressure)
    {
        Text_BloodPressure->SetText(UIData.GetFormattedBloodPressure());
    }

    if (Text_OxygenSaturation)
    {
        Text_OxygenSaturation->SetText(FText::AsPercent(UIData.OxygenSaturation / 100.0f));
    }

    if (Text_RespiratoryRate)
    {
        Text_RespiratoryRate->SetText(FText::AsNumber(FMath::RoundToInt(UIData.RespiratoryRate)));
    }

    if (Text_Temperature)
    {
        Text_Temperature->SetText(FText::Format(
            FText::FromString("{0}°C"),
            FText::AsNumber(UIData.Temperature, &FNumberFormattingOptions::DefaultNoGrouping())
        ));
    }

    if (Text_GlasgowScore)
    {
        Text_GlasgowScore->SetText(FText::AsNumber(FMath::RoundToInt(UIData.GlasgowScore)));
    }

    if (ProgressBar_Patience)
    {
        ProgressBar_Patience->SetPercent(UIData.GetPatienceRatio());
    }

    // Call optional Blueprint hook
    BP_OnPostVitalStatsUpdated(UIData);
}


void UEMRPatientFolderWidget::OnPhaseChanged(FGameplayTag NewPhase)
{
    UEMRLocalizationSubsystem* LocalizationSubsystem = GetGameInstance()->GetSubsystem<UEMRLocalizationSubsystem>();
    
    if (Text_CurrentPhase && LocalizationSubsystem)
    {
        Text_CurrentPhase->SetText(LocalizationSubsystem->GetLocalizedTag(NewPhase));
    }

    // Call optional Blueprint hook
    BP_OnPostPhaseChanged(NewPhase);
}