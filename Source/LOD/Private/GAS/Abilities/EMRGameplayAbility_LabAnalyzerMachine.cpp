#include "GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "EMRLabAnalyzerLog.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRLabAnalyzerMachine.h"

UEMRGameplayAbility_LabAnalyzerMachine::UEMRGameplayAbility_LabAnalyzerMachine()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag = EMRTags::Machine::LabAnalyzer;
    TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);
}

void UEMRGameplayAbility_LabAnalyzerMachine::ActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!HasAuthority(&ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    AEMRPlayerCharacter* PlayerCharacter = ActorInfo ? Cast<AEMRPlayerCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
    AEMRLabAnalyzerMachine* LabAnalyzerMachine = TriggerEventData
        ? const_cast<AEMRLabAnalyzerMachine*>(Cast<AEMRLabAnalyzerMachine>(TriggerEventData->OptionalObject))
        : nullptr;

    if (!PlayerCharacter || !LabAnalyzerMachine)
    {
        EMR_LAB_LOG(Log, "LabAnalyzerMachine ability rejected: missing player or machine");
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    if (LabAnalyzerMachine->GetCurrentOperator() == PlayerCharacter)
    {
        EMR_LAB_LOG(Log, "LabAnalyzerMachine ability: stop exam player=%s", *GetNameSafe(PlayerCharacter));
        LabAnalyzerMachine->StopExam(PlayerCharacter, true);
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    EMR_LAB_LOG(Log, "LabAnalyzerMachine ability: start exam player=%s", *GetNameSafe(PlayerCharacter));
    LabAnalyzerMachine->TryStartExam(PlayerCharacter);
    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
