#include "GAS/Abilities/EMRGameplayAbility_ToggleWatch.h"

#include "Characters/Player/EMRPlayerCharacter.h"

UEMRGameplayAbility_ToggleWatch::UEMRGameplayAbility_ToggleWatch()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UEMRGameplayAbility_ToggleWatch::ActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    if (!ActorInfo || !ActorInfo->IsLocallyControlled())
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    if (AEMRPlayerCharacter* PlayerCharacter = Cast<AEMRPlayerCharacter>(GetAvatarActorFromActorInfo()))
    {
        PlayerCharacter->HandleToggleWatchAbility();
    }

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
