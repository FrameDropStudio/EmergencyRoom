// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameplayAbility_OpenPatientFolder.h"

#include "EMRTags.h"
#include "AI/EMRPatient.h"
#include "Data/Patient/EMRPatientData.h"
#include "Player/EMRPlayerController.h"


UEMRGameplayAbility_OpenPatientFolder::UEMRGameplayAbility_OpenPatientFolder()
{
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Patient::Phase::Interaction;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;

	AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_OpenPatientFolder::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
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

		const UEMRPatientData* PatientData = Cast<UEMRPatientData>(TriggerEventData->OptionalObject);
		if (!PatientData)
		{
			UE_LOG(LogTemp, Error, TEXT("[OpenPatientFolder] No PatientData in EventData"));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

		PlayerController->OpenPatientFolder(PatientActor);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
