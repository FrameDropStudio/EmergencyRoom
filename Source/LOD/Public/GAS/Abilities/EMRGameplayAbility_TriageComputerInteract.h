#pragma once

#include "CoreMinimal.h"
#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_TriageComputerInteract.generated.h"

UCLASS()
class LOD_API UEMRGameplayAbility_TriageComputerInteract : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_TriageComputerInteract();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;
};
