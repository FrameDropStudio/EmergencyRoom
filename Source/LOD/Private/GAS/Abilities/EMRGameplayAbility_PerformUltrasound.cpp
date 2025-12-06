#include "GAS/Abilities/EMRGameplayAbility_PerformUltrasound.h"

#include "AbilitySystemComponent.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerController.h"
#include "GAS/EMRTags.h"
#include "Subsystems/EMRExamQueueSubsystem.h"

UEMRGameplayAbility_PerformUltrasound::UEMRGameplayAbility_PerformUltrasound()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag = EMRTags::Abilities::Exam::Ultrasound;
    TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);

    UltrasoundExamTag = EMRTags::Abilities::Exam::Ultrasound;
}

void UEMRGameplayAbility_PerformUltrasound::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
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
        UE_LOG(LogTemp, Warning, TEXT("[EMRGameplayAbility_PerformUltrasound] No PlayerController (Owner=%s Avatar=%s)"),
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
            UE_LOG(LogTemp, Error, TEXT("[EMRGameplayAbility_PerformUltrasound] No patient found"));
            EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
            return;
        }

        UAbilitySystemComponent* PatientASC = Patient->GetAbilitySystemComponent();
        if (!PatientASC)
        {
            UE_LOG(LogTemp, Error, TEXT("[EMRGameplayAbility_PerformUltrasound] Patient has no ASC"));
            EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
            return;
        }

        UAbilitySystemComponent* SourceASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
        if (!SourceASC)
        {
            UE_LOG(LogTemp, Error, TEXT("[EMRGameplayAbility_PerformUltrasound] Source ASC missing"));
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
                    ExamQueue->CompleteExamForPatient(Patient, UltrasoundExamTag, bWasSuccessful);
                    ApplyEffectToPatient(SourceASC, PatientASC, ExamSuccessEffectClass);
                }
            }
        }
    }

    PlayerController->CloseMachineInteractionUI();

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UEMRGameplayAbility_PerformUltrasound::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
    if (bWasCancelled)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRGameplayAbility_PerformUltrasound] Ability cancelled"));
    }

    Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UEMRGameplayAbility_PerformUltrasound::ApplyEffectToPatient(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* PatientASC, const TSubclassOf<UGameplayEffect>& EffectClass) const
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
