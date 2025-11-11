// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameplayAbility_OpenReceptionUI.h"

#include "EMRTags.h"
#include "Player/EMRPlayerController.h"


UEMRGameplayAbility_OpenReceptionUI::UEMRGameplayAbility_OpenReceptionUI()
{
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Machine::Reception::Root;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_OpenReceptionUI::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	
}

void UEMRGameplayAbility_OpenReceptionUI::OpenMachineUI(AEMRPlayerController* InPlayerController, const AEMRPatient* InPatient)
{
	InPlayerController->OpenReceptionUI(InPatient);
}
