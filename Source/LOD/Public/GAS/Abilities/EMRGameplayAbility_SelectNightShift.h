#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "EMRGameplayAbility_SelectNightShift.generated.h"

class UEMRNightShiftDefinition;

/**
 * Server-authoritative ability that validates and caches hub NightShift selections.
 */
UCLASS()
class LOD_API UEMRGameplayAbility_SelectNightShift : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_SelectNightShift();

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
    UEMRNightShiftDefinition* ResolveDefinitionFromOfferIndex(const FGameplayAbilityActorInfo* ActorInfo, int32 OfferIndex) const;
    bool ValidateSelection(const FGameplayAbilityActorInfo* ActorInfo, UEMRNightShiftDefinition* Definition) const;
    void CacheSelectionOnServer(const FGameplayAbilityActorInfo* ActorInfo, UEMRNightShiftDefinition* Definition) const;

	UPROPERTY()
	TArray<FActiveGameplayEffectHandle> PendingNightShiftEffects;
};
