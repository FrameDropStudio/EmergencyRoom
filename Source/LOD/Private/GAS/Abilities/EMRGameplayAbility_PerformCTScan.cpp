#include "GAS/Abilities/EMRGameplayAbility_PerformCTScan.h"

#include "AbilitySystemComponent.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerController.h"
#include "GAS/EMRTags.h"
#include "Subsystems/EMRExamQueueSubsystem.h"

UEMRGameplayAbility_PerformCTScan::UEMRGameplayAbility_PerformCTScan()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag = EMRTags::Abilities::Exam::CTScan;
    TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);

    CTScanExamTag = EMRTags::Abilities::Exam::CTScan;
}

void UEMRGameplayAbility_PerformCTScan::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

	AEMRPlayerController* PlayerController = Cast<AEMRPlayerController>(GetAvatarActorFromActorInfo()->GetInstigatorController());
	if (!PlayerController)
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRGameplayAbility_PerformCTScan] No PlayerController (Owner=%s Avatar=%s)"),
			ActorInfo ? *GetNameSafe(ActorInfo->OwnerActor.Get()) : TEXT("nullptr"),
			ActorInfo ? *GetNameSafe(ActorInfo->AvatarActor.Get()) : TEXT("nullptr"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}
	
    if (HasAuthority(&ActivationInfo))
    {
    	const bool bWasSuccessful = TriggerEventData ? TriggerEventData->EventMagnitude > 0.0f : false;

        AEMRPatient* Patient = const_cast<AEMRPatient*>(Cast<AEMRPatient>(TriggerEventData ? TriggerEventData->Target : nullptr));
        if (!Patient)
        {
            UE_LOG(LogTemp, Error, TEXT("[EMRGameplayAbility_PerformCTScan] No patient found"));
            EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
            return;
        }

        UAbilitySystemComponent* PatientASC = Patient->GetAbilitySystemComponent();
        if (!PatientASC)
        {
            UE_LOG(LogTemp, Error, TEXT("[EMRGameplayAbility_PerformCTScan] Patient has no ASC"));
            EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
            return;
        }
    	
        UAbilitySystemComponent* SourceASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
        if (!SourceASC)
        {
            UE_LOG(LogTemp, Error, TEXT("[EMRGameplayAbility_PerformCTScan] Source ASC missing"));
            EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
            return;
        }

        if (!bWasSuccessful)
        {
            ApplyEffectToPatient(SourceASC, PatientASC, ExamFailureEffectClass);
            PlayerController->CloseMachineInteractionUI();
            EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
            return;
        }

        if (UWorld* World = GetWorld())
        {
            if (UGameInstance* GameInstance = World->GetGameInstance())
            {
                if (UEMRExamQueueSubsystem* ExamQueue = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>())
                {
                    ExamQueue->CompleteExamForPatient(Patient, CTScanExamTag, bWasSuccessful);
                	ApplyEffectToPatient(SourceASC, PatientASC, ExamSuccessEffectClass);
                }
            }
        }
    }



    PlayerController->CloseMachineInteractionUI();

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UEMRGameplayAbility_PerformCTScan::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    if (bWasCancelled)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRGameplayAbility_PerformCTScan] Ability cancelled"));
    }

    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UEMRGameplayAbility_PerformCTScan::ApplyEffectToPatient(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* PatientASC, const TSubclassOf<UGameplayEffect>& EffectClass) const
{
    if (!SourceASC || !PatientASC || !EffectClass)
    {
        return;
    }

    FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(EffectClass, GetAbilityLevel());
    if (!SpecHandle.IsValid())
    {
        return;
    }

    SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), PatientASC);
}
