// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameplayAbility_OpenPatientFolder.h"

#include "EMRTags.h"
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
		const AActor* PatientActor = TriggerEventData->Target.Get();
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
		
		// Afficher toutes les données
		UE_LOG(LogTemp, Warning, TEXT("========== PATIENT DATA =========="));
		UE_LOG(LogTemp, Warning, TEXT("Name: %s"), *PatientData->GetFullName().ToString());
		UE_LOG(LogTemp, Warning, TEXT("Age: %d"), PatientData->GetAge());
		UE_LOG(LogTemp, Warning, TEXT("Blood Type: %s"), *PatientData->GetBloodType().ToString());
		UE_LOG(LogTemp, Warning, TEXT("Type: %s"), *PatientData->GetParticularity().ToString());

		UE_LOG(LogTemp, Warning, TEXT("Pathologies:"));
		for (const FGameplayTag& Pathology : PatientData->GetPathologies())
		{
			UE_LOG(LogTemp, Warning, TEXT("  - %s"), *Pathology.ToString());
		}

		UE_LOG(LogTemp, Warning, TEXT("Symptoms:"));
		for (const FGameplayTag& Symptom : PatientData->GetSymptoms())
		{
			UE_LOG(LogTemp, Warning, TEXT("  - %s"), *Symptom.ToString());
		}

		UE_LOG(LogTemp, Warning, TEXT("Vital Stats:"));
		for (const FER_AttributeValue& Stat : PatientData->GetDefaultVitalStats())
		{
			UE_LOG(LogTemp, Warning, TEXT("  - %s: %.2f"), *Stat.Attribute.GetName(), Stat.Value);
		}

		UE_LOG(LogTemp, Warning, TEXT("=================================="));
		UE_LOG(LogTemp, Warning, TEXT("[EMR_OpenPatientFolderAbility]: PlayerController: %s"), *PlayerController->GetName())
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
