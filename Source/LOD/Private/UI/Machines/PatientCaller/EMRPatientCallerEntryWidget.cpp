#include "UI/Machines/PatientCaller/EMRPatientCallerEntryWidget.h"

#include "Components/Button.h"
#include "Components/Border.h"
#include "UI/Machines/PatientCaller/EMRPatientCallerEntryItem.h"
#include "UI/Patient/EMRPatientFolderWidget.h"
#include "UI/Patient/EMRPatientUIController.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "GAS/EMRTags.h"


void UEMRPatientCallerEntryWidget::NativeConstruct()
{
    Super::NativeConstruct();
	
}

void UEMRPatientCallerEntryWidget::NativeDestruct()
{
    ClearEntry();

    Super::NativeDestruct();
}

void UEMRPatientCallerEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
    if (UEMRPatientCallerEntryItem* Item = Cast<UEMRPatientCallerEntryItem>(ListItemObject))
    {
        AEMRPatient* PatientToInitialize = Item->GetPatient();
        UEMRPatientUIController* ControllerToInitialize = Item->GetUIController();

        if (!PatientToInitialize || !ControllerToInitialize)
        {
            UE_LOG(LogTemp, Warning, TEXT("[PatientCallerEntry] Invalid list item data, clearing entry"));
            ClearEntry();
            SetIsEnabled(false);
            return;
        }

        SetIsEnabled(true);
        InitializeEntry(PatientToInitialize, ControllerToInitialize);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCallerEntry] Received unexpected list item type, clearing entry"));
        ClearEntry();
        SetIsEnabled(false);
    }
}

void UEMRPatientCallerEntryWidget::InitializeEntry(AEMRPatient* InPatient, UEMRPatientUIController* InUIController)
{
    if (!InPatient || !InUIController)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCallerEntry] Invalid initialization parameters"));
        return;
    }

    Patient = InPatient;
    UIController = InUIController;

    if (Widget_PatientFolderWidget)
    {
        Widget_PatientFolderWidget->InitializePatientFolder(InUIController);
    }

    UpdateSeverityBorder();

    if (Button_Call)
    {
        Button_Call->OnClicked.RemoveDynamic(this, &UEMRPatientCallerEntryWidget::OnCallButtonClicked);
        Button_Call->OnClicked.AddDynamic(this, &UEMRPatientCallerEntryWidget::OnCallButtonClicked);
    }

    if (UIController)
    {
        UIController->StartMonitoring();
    }
}

void UEMRPatientCallerEntryWidget::ResetEntry()
{
    ClearEntry();
}


void UEMRPatientCallerEntryWidget::UpdateSeverityBorder()
{
    if (!Border_SeverityOutline)
    {
        return;
    }

    FLinearColor BorderColor = FLinearColor::Transparent;

    if (const AEMRPatient* PatientPtr = Patient.Get())
    {
        if (const UEMRPatientData* PatientData = PatientPtr->GetPatientData())
        {
            const FGameplayTag SeverityTag = PatientData->GetSeverity();

            if (SeverityTag.MatchesTagExact(EMRTags::Patient::Severity::Red))
            {
                BorderColor = SeverityRedColor;
            }
            else if (SeverityTag.MatchesTagExact(EMRTags::Patient::Severity::Yellow))
            {
                BorderColor = SeverityYellowColor;
            }
            else if (SeverityTag.MatchesTagExact(EMRTags::Patient::Severity::Green))
            {
                BorderColor = SeverityGreenColor;
            }
            else if (SeverityTag.MatchesTagExact(EMRTags::Patient::Severity::Black))
            {
                BorderColor = SeverityBlackColor;
            }
        }
    }

    Border_SeverityOutline->SetBrushColor(BorderColor);
}

void UEMRPatientCallerEntryWidget::ClearEntry()
{
    if (Button_Call)
    {
        Button_Call->OnClicked.RemoveDynamic(this, &UEMRPatientCallerEntryWidget::OnCallButtonClicked);
    }

    if (Widget_PatientFolderWidget)
    {
        Widget_PatientFolderWidget->Cleanup();
    }

    if (Border_SeverityOutline)
    {
        Border_SeverityOutline->SetBrushColor(FLinearColor::Transparent);
    }

    if (UIController)
    {
        UIController->StopMonitoring();
        UIController = nullptr;
    }

    Patient.Reset();
}

void UEMRPatientCallerEntryWidget::OnCallButtonClicked()
{
    if (!Patient.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[PatientCallerEntry] Attempted to call an invalid patient"));
        return;
    }

    OnPatientCallRequested.Broadcast(Patient.Get());
}
