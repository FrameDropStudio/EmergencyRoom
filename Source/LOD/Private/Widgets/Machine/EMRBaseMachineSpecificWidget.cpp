

#include "EMRBaseMachineSpecificWidget.h"

#include "AI/EMRPatient.h"


void UEMRBaseMachineSpecificWidget::InitializeMachineWidget(const AEMRPatient* Patient)
{
	if (!Patient)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MachineWidget] InitializeMachineWidget called with null patient"));
		return;
	}

	CurrentPatient = Patient;
	BP_OnMachineWidgetInitialized(Patient);
}


void UEMRBaseMachineSpecificWidget::SubmitResults(const TArray<FGameplayTag>& Results)
{
	if (!CanSubmitResults(Results))
	{
		UE_LOG(LogTemp, Warning, TEXT("[MachineWidget] Cannot submit results - validation failed"));
		return;
	}

	OnTaskCompleted.Broadcast(Results);
}


bool UEMRBaseMachineSpecificWidget::CanSubmitResults_Implementation(const TArray<FGameplayTag>& Results) const
{
	// Default: always allow (override in subclasses for validation)
	return Results.Num() > 0;
}