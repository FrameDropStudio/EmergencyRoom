#include "UI/Machines/Triage/EMRTriagePatientDetailWidget.h"

#include "UI/Machines/Triage/EMRTriagePatientCard.h"
#include "UI/Frontend/Core/EMRFrontendCommonButtonBase.h"
#include "UI/Patient/EMRPatientUIController.h"
#include "Characters/Patient/EMRPatient.h"

void UEMRTriagePatientDetailWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (CommonButton_Close)
	{
		CommonButton_Close->OnClicked().RemoveAll(this);
		CommonButton_Close->OnClicked().AddUObject(this, &ThisClass::HandleCloseClicked);
	}
}

void UEMRTriagePatientDetailWidget::NativeDestruct()
{
	if (CommonButton_Close)
	{
		CommonButton_Close->OnClicked().RemoveAll(this);
	}

	ClearPatient();

	Super::NativeDestruct();
}

void UEMRTriagePatientDetailWidget::SetPatient(AEMRPatient* InPatient)
{
	if (!InPatient || !Widget_TriagePatientCard)
	{
		ClearPatient();
		return;
	}

	if (ActivePatient.Get() == InPatient && ActiveUIController)
	{
		return;
	}

	ClearPatient();

	ActivePatient = InPatient;
	ActiveUIController = NewObject<UEMRPatientUIController>(this);
	if (ActiveUIController)
	{
		ActiveUIController->BindToPatient(InPatient);
	}

	Widget_TriagePatientCard->InitializeCard(InPatient, ActiveUIController);
}

void UEMRTriagePatientDetailWidget::ClearPatient()
{
	if (Widget_TriagePatientCard)
	{
		Widget_TriagePatientCard->ResetCard();
	}

	if (ActiveUIController)
	{
		ActiveUIController->StopMonitoring();
	}

	ActiveUIController = nullptr;
	ActivePatient = nullptr;
}

void UEMRTriagePatientDetailWidget::HandleCloseClicked()
{
	OnCloseRequested.Broadcast();
}
