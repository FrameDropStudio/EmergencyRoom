#include "UI/Machines/PatientCaller/EMRPatientCallerEntryItem.h"

#include "Characters/Patient/EMRPatient.h"
#include "UI/Patient/EMRPatientUIController.h"

void UEMRPatientCallerEntryItem::Initialize(AEMRPatient* InPatient, UEMRPatientUIController* InController)
{
    Patient = InPatient;
    UIController = InController;
}

void UEMRPatientCallerEntryItem::Cleanup()
{
    if (UIController)
    {
        UIController->StopMonitoring();
    }

    UIController = nullptr;
    Patient.Reset();
}

