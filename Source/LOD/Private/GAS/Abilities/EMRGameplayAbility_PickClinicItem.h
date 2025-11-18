// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility.h"
#include "EMRGameplayAbility_PickClinicItem.generated.h"

class AEMRClinicItemActor;
/**
 * 
 */
UCLASS()
class LOD_API UEMRGameplayAbility_PickClinicItem : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_PickClinicItem();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
	void HandleClinicItem(AEMRClinicItemActor& Item, ACharacter& Character, AActor* CurrentlyCarried) const;

	
	AActor* FindCarriedActor(const ACharacter& Character) const;
	FVector ComputeDropLocation(const ACharacter& Character) const;
};
