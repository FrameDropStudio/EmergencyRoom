
#include "UI/Machines/EMRBaseMachineTaskWidget.h"

#include "Characters/Patient/EMRPatient.h"


void UEMRBaseMachineTaskWidget::InitializeMachineWidget(AEMRPatient* Patient)
{
	if (!Patient)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MachineWidget] InitializeMachineWidget called with null patient"));
		return;
	}

	CurrentPatient = Patient;
	UE_LOG(LogTemp, Log, TEXT("[MachineWidget] Initialized with patient: %s"), *Patient->GetName());
}


bool UEMRBaseMachineTaskWidget::CanSubmitResults_Implementation(const TArray<FGameplayTag>& Results) const
{
	// Default: allow submission if at least 1 result
	return Results.Num() > 0;
}
