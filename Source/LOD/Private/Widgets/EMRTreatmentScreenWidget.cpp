
#include "Widgets/EMRTreatmentScreenWidget.h"

#include "Widgets/Patient/EMRPatientFolderWidget.h"
#include "Widgets/Patient/EMRPatientUIController.h"


void UEMRTreatmentScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();
}


void UEMRTreatmentScreenWidget::NativeDestruct()
{
	ClearPatientData();
	Super::NativeDestruct();
}


void UEMRTreatmentScreenWidget::BindToPatient(UEMRPatientUIController* InUIController)
{
	if (!InUIController)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentScreen] Cannot bind to null UIController"));
		return;
	}

	ClearPatientData();

	UIController = InUIController;

	if (!Widget_PatientFolder)
	{
		UE_LOG(LogTemp, Error, TEXT("[TreatmentScreen] Widget_PatientFolder is NULL (not bound)"));
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("[TreatmentScreen] Widget_PatientFolder: %s"),
	*Widget_PatientFolder->GetName());
	

	Widget_PatientFolder->InitializePatientFolder(UIController);
	
	UIController->StartMonitoring();

	UE_LOG(LogTemp, Log, TEXT("[TreatmentScreen] Bound to patient via PatientFolder"));
}


void UEMRTreatmentScreenWidget::ClearPatientData()
{
	if (UIController)
	{
		UIController->StopMonitoring();
	}

	if (Widget_PatientFolder)
	{
		Widget_PatientFolder->Cleanup();
	}

	UIController = nullptr;

	UE_LOG(LogTemp, Log, TEXT("[TreatmentScreen] Patient data cleared"));
}

