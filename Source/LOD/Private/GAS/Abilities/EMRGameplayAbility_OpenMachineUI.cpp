// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameplayAbility_OpenMachineUI.h"


#include "EMRTags.h"
#include "AI/EMRPatient.h"
#include "Player/EMRPlayerController.h"


UEMRGameplayAbility_OpenMachineUI::UEMRGameplayAbility_OpenMachineUI()
{
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Machine::Any;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_OpenMachineUI::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	
	const AActor* TargetActor = TriggerEventData->Target.Get();
	AEMRPatient* PatientActor = const_cast<AEMRPatient*>(Cast<AEMRPatient>(TargetActor));
	if (!PatientActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("[OpenMachineUI] No patient in event data"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	AEMRPlayerController* PlayerController = ActorInfo ? Cast<AEMRPlayerController>(ActorInfo->PlayerController.Get()) : nullptr;
	if (!PlayerController && ActorInfo && ActorInfo->AvatarActor.IsValid())
	{
		PlayerController = Cast<AEMRPlayerController>(ActorInfo->AvatarActor->GetInstigatorController());
	}
		
	if (!PlayerController)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GA_Interact] No PlayerController (Owner=%s Avatar=%s)"),
			ActorInfo ? *GetNameSafe(ActorInfo->OwnerActor.Get()) : TEXT("nullptr"),
			ActorInfo ? *GetNameSafe(ActorInfo->AvatarActor.Get()) : TEXT("nullptr"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}
	const FGameplayTag MachineType = TriggerEventData->EventTag;
    
	if (!MachineType.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[OpenMachineUI] Invalid machine type tag"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[OpenMachineUI] "));
	PlayerController->OpenMachineInteractionUI(PatientActor, MachineType);
	
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

