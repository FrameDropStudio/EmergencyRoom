
#include "Widgets/EMRTreatmentScreenWidget.h"

#include "Widgets/Patient/EMRPatientFolderWidget.h"
#include "Widgets/Patient/EMRPatientUIController.h"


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

	if (Widget_PatientFolder)
	{
		Widget_PatientFolder->InitializePatientFolder(UIController);
	}

	UE_LOG(LogTemp, Log, TEXT("[TreatmentScreen] Bound to patient via PatientFolder"));
}


void UEMRTreatmentScreenWidget::ClearPatientData()
{
	if (Widget_PatientFolder)
	{
		Widget_PatientFolder->Cleanup();
	}

	UIController = nullptr;

	UE_LOG(LogTemp, Log, TEXT("[TreatmentScreen] Patient data cleared"));
}
