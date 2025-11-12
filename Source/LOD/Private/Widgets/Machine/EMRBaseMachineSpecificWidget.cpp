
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
	UE_LOG(LogTemp, Log, TEXT("[MachineWidget] Initialized with patient: %s"), *Patient->GetName());
}


void UEMRBaseMachineSpecificWidget::SubmitResults(const TArray<FGameplayTag>& Results)
{
	if (!CanSubmitResults(Results))
	{
		UE_LOG(LogTemp, Warning, TEXT("[MachineWidget] Cannot submit results - validation failed"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[MachineWidget] Submitting %d result(s)"), Results.Num());
	OnTaskCompleted.Broadcast(Results);
}


bool UEMRBaseMachineSpecificWidget::CanSubmitResults_Implementation(const TArray<FGameplayTag>& Results) const
{
	// Default: allow submission if at least 1 result
	return Results.Num() > 0;
}
