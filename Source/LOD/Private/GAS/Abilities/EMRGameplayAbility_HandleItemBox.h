#pragma once

#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_HandleItemBox.generated.h"

class AEMRItemBox;
class AEMRClinicItemActor;
class ACharacter;

/**
 * Handles pickup/drop interactions for item boxes and clinic items triggered by the interact ability.
 */
UCLASS()
class LOD_API UEMRGameplayAbility_HandleItemBox : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_HandleItemBox();

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;

private:
    void HandleItemBox(AEMRItemBox& ItemBox, ACharacter& Character, AActor* CurrentlyCarried, bool bRequestExtract) const;
    void HandleClinicItem(AEMRClinicItemActor& ItemActor, ACharacter& Character, AActor* CurrentlyCarried) const;

    AActor* FindCarriedActor(const ACharacter& Character) const;
    FVector ComputeDropLocation(const ACharacter& Character) const;
};
