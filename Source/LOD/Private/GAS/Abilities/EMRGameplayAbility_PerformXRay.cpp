
#include "EMRGameplayAbility_PerformXRay.h"

#include "EMRTags.h"
#include "AbilitySystemComponent.h"
#include "AI/EMRPatient.h"
#include "Framework/EMRExamQueueSubsystem.h"
#include "Player/EMRPlayerController.h"


UEMRGameplayAbility_PerformXRay::UEMRGameplayAbility_PerformXRay()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(EMRTags::Abilities::Exam::XRay);
	SetAssetTags(AssetTags);

    BlockAbilitiesWithTag.AddTag(EMRTags::Patient::Phase::UnderTreatment);

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Abilities::Exam::XRay;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
    
    XRayMachineTag = EMRTags::Machine::XRay::Root;
}


void UEMRGameplayAbility_PerformXRay::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,const FGameplayEventData* TriggerEventData)
{
    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

	AEMRPatient* Patient = const_cast<AEMRPatient*>(Cast<AEMRPatient>(TriggerEventData->Target));
    if (!Patient)
    {
        UE_LOG(LogTemp, Error, TEXT("[EMRGameplayAbility_PerformXRay] No patient found"));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    UAbilitySystemComponent* PatientASC = Patient->GetAbilitySystemComponent();
    if (!PatientASC)
    {
        UE_LOG(LogTemp, Error, TEXT("[EMRGameplayAbility_PerformXRay] Patient has no ASC"));
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }
	
	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UEMRExamQueueSubsystem* ExamQueue = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>())
			{
				ExamQueue->CompleteExamForPatient(Patient, XRayMachineTag, true);
                
				UE_LOG(LogTemp, Log, TEXT("[GA_PerformXRay] Completed exam for patient %s"),
					*Patient->GetName());
			}
		}
	}
	
    if (AEMRPlayerController* PC = Cast<AEMRPlayerController>(ActorInfo->PlayerController.Get()))
    {
        PC->CloseMachineInteractionUI();
    }

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


void UEMRGameplayAbility_PerformXRay::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    if (bWasCancelled)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRGameplayAbility_PerformXRay] Ability cancelled"));
    }

    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}