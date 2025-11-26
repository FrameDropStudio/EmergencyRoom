#include "UI/Machines/PatientCaller/EMRPatientCallerEntryWidget.h"

#include "Components/Button.h"
#include "UI/Machines/PatientCaller/EMRPatientCallerEntryItem.h"
#include "UI/Patient/EMRPatientFolderWidget.h"
#include "UI/Patient/EMRPatientUIController.h"
#include "Characters/Patient/EMRPatient.h"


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
        InitializeEntry(Item->GetPatient(), Item->GetUIController());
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
	
    if (Button_Call)
    {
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


void UEMRPatientCallerEntryWidget::ClearEntry()
{
    if (Button_Call)
    {
        Button_Call->OnClicked.RemoveDynamic(this, &UEMRPatientCallerEntryWidget::OnCallButtonClicked);
    }

    if (Widget_PatientFolderWidget)
    {
        Widget_PatientFolderWidget->Cleanup();
        Widget_PatientFolderWidget = nullptr;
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
