
#include "EMRGameplayAbility_PerformXRay.h"

#include "EMRTags.h"
#include "AbilitySystemComponent.h"
#include "AI/EMRPatient.h"
#include "Framework/EMRExamQueueSubsystem.h"
#include "Player/EMRPlayerController.h"


UEMRGameplayAbility_PerformXRay::UEMRGameplayAbility_PerformXRay()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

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
	
	if (HasAuthority(&ActivationInfo))
    {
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
				}
			}
		}
    }

	if (!HasAuthority(&ActivationInfo))
	{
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
	
		PlayerController->CloseMachineInteractionUI();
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