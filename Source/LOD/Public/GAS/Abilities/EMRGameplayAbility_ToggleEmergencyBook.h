#pragma once

#include "CoreMinimal.h"
#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_ToggleEmergencyBook.generated.h"

class AEMRPlayerController;

UCLASS()
class LOD_API UEMRGameplayAbility_ToggleEmergencyBook : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_ToggleEmergencyBook();

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
    AEMRPlayerController* GetPlayerController() const;
};
