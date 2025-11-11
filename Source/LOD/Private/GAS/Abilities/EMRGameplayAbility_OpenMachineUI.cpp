// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameplayAbility_OpenMachineUI.h"


#include "AI/EMRPatient.h"
#include "Player/EMRPlayerController.h"


UEMRGameplayAbility_OpenMachineUI::UEMRGameplayAbility_OpenMachineUI()
{
}


void UEMRGameplayAbility_OpenMachineUI::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;	
	}

	if (HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		const AEMRPatient* PatientActor = Cast<AEMRPatient>(TriggerEventData->Target.Get());
		if (!PatientActor)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

		AEMRPlayerController* PlayerController = Cast<AEMRPlayerController>(ActorInfo->PlayerController.Get());
		if (!PlayerController)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

		OpenMachineUI(PlayerController, PatientActor);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


void UEMRGameplayAbility_OpenMachineUI::OpenMachineUI(AEMRPlayerController* InPlayerController, const AEMRPatient* InPatient)
{
	
}
