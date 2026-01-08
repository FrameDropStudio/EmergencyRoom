#pragma once

#include "CoreMinimal.h"
#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_HubTabletInteract.generated.h"

class AEMRHubTabletActor;

UCLASS()
class LOD_API UEMRGameplayAbility_HubTabletInteract : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_HubTabletInteract();

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;
};
