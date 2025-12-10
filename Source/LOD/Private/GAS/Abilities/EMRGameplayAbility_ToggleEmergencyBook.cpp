#include "GAS/Abilities/EMRGameplayAbility_ToggleEmergencyBook.h"

#include "Characters/Player/EMRPlayerController.h"
#include "GAS/EMRTags.h"


UEMRGameplayAbility_ToggleEmergencyBook::UEMRGameplayAbility_ToggleEmergencyBook()
{
    InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    AbilityTags.AddTag(EMRTags::Abilities::ToggleEmergencyBook);
}


void UEMRGameplayAbility_ToggleEmergencyBook::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    if (AEMRPlayerController* PlayerController = GetPlayerController())
    {
        PlayerController->ToggleEmergencyBook();
    }

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


AEMRPlayerController* UEMRGameplayAbility_ToggleEmergencyBook::GetPlayerController() const
{
    if (const AActor* AvatarActor = GetAvatarActorFromActorInfo())
    {
        return Cast<AEMRPlayerController>(AvatarActor->GetInstigatorController());
    }

    return nullptr;
}
