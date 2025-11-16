// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility.h"
#include "EMRGameplayAbility_ShopPurchase.generated.h"

/**
 * 
 */
UCLASS()
class LOD_API UEMRGameplayAbility_ShopPurchase : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_ShopPurchase();
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;

private:
	UAbilitySystemComponent* GetTeamASC(const FGameplayAbilityActorInfo* ActorInfo) const;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	TSubclassOf<UGameplayEffect> SpendMoneyEffect;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	FGameplayTag CostSetByCallerTag;

	UPROPERTY(Transient)
	float PurchaseCost = 0.f;
};
