// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_Interact.generated.h"

class APlayerController;
class ACharacter;
class UEMRCarryableComponent;
/**
 *
 */
UCLASS()
class LOD_API UEMRGameplayAbility_Interact : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_Interact();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

 private:
        FHitResult GetHitResultFromLineTrace(APlayerController* InPlayerController) const;
    UEMRCarryableComponent* GetCarriedComponent(const ACharacter& Character) const;
};
