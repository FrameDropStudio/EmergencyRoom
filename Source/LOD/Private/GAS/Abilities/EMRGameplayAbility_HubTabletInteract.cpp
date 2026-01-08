#include "GAS/Abilities/EMRGameplayAbility_HubTabletInteract.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRHubTabletActor.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Abilities/GameplayAbilityTargetTypes.h"

UEMRGameplayAbility_HubTabletInteract::UEMRGameplayAbility_HubTabletInteract()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag = EMRTags::Abilities::HubTabletInteract;
    TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);
}

void UEMRGameplayAbility_HubTabletInteract::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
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

    const AActor* AvatarActor = GetAvatarActorFromActorInfo();
    AEMRHubTabletActor* TabletActor = TriggerEventData
        ? const_cast<AEMRHubTabletActor*>(Cast<AEMRHubTabletActor>(TriggerEventData->Target.Get()))
        : nullptr;
    AEMRPlayerCharacter* PlayerCharacter = const_cast<AEMRPlayerCharacter*>(Cast<AEMRPlayerCharacter>(AvatarActor));

    const FHitResult* TabletHitResult = nullptr;
    if (TriggerEventData)
    {
        if (const FGameplayAbilityTargetData* TargetData = TriggerEventData->TargetData.Get(0))
        {
            TabletHitResult = TargetData->GetHitResult();
        }
    }

    if (PlayerCharacter && TabletActor && ActorInfo && ActorInfo->IsLocallyControlled())
    {
        if (TabletHitResult)
        {
            PlayerCharacter->HandleHubTabletInteractWithHit(TabletActor, *TabletHitResult);
        }
        else
        {
            PlayerCharacter->HandleHubTabletInteract(TabletActor);
        }
    }
    else if (TabletActor && AvatarActor)
    {
        if (AEMRPlayerController* PlayerController = Cast<AEMRPlayerController>(AvatarActor->GetInstigatorController()))
        {
            PlayerController->Client_HandleHubTabletInteract(TabletActor);
        }
    }

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
