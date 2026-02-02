#pragma once

#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_ToggleWatch.generated.h"

UCLASS()
class LOD_API UEMRGameplayAbility_ToggleWatch : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_ToggleWatch();

    virtual void ActivateAbility(
        const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;
};
