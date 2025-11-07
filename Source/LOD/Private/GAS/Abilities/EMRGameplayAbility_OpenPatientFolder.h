// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility.h"
#include "EMRGameplayAbility_OpenPatientFolder.generated.h"

/**
 * 
 */
UCLASS()
class LOD_API UEMRGameplayAbility_OpenPatientFolder : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_OpenPatientFolder();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
