
#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility.h"
#include "EMRGameplayAbility_BlackHole.generated.h"


class UAbilityTask_WaitTargetData;
class AEMRTargetActor_BlackHole;
class UAbilityTask_PlayMontageAndWait;
class AEMRTargetActor_PickGroundTarget;

UCLASS()
class LOD_API UEMRGameplayAbility_BlackHole : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;


private:
	UFUNCTION()
	void OnMontageEnded();

	UFUNCTION()
	void PlaceBlackHole(const FGameplayAbilityTargetDataHandle& TargetDataHandle);
	
	UFUNCTION()
	void PlacementCanceled(const FGameplayAbilityTargetDataHandle& TargetDataHandle);

	UFUNCTION()
	void OnValidData(const FGameplayAbilityTargetDataHandle& TargetDataHandle);

	
	UFUNCTION()
	void OnCancelled(const FGameplayAbilityTargetDataHandle& TargetDataHandle);

	UFUNCTION()
	void SpawnBlackHoleTargetActor();
	
	void AddAimEffect();
	void RemoveAimEffect();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Targeting")
	TSubclassOf<AEMRTargetActor_PickGroundTarget> TargetActorClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Targeting")
	TSubclassOf<AEMRTargetActor_BlackHole> BlackHoleTargetActorClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Targeting")
	TSubclassOf<UGameplayEffect> AimEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Targeting")
	TSubclassOf<UGameplayEffect> BlackHoleDamageEffectClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Animation")
	TObjectPtr<UAnimMontage> BlackHoleTargetingMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Animation")
	TObjectPtr<UAnimMontage> HoldBlackHoleMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Animation")
	TObjectPtr<UAnimMontage> FinalBlowMontage = nullptr;
	
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Targeting")
	float BlackHoleAreaRadius = 3000.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Targeting")
	float TargetingMaxRange = 2000.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Targeting")
	float BlackHolePullSpeed = 3000.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Targeting")
	float BlackHoleDuration = 5.f;
	
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_PlayMontageAndWait> PlayCastBlackHoleMontageTask = nullptr;

	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitTargetData> BlackHoleTargetingTask = nullptr;

	UPROPERTY()
	FGameplayAbilityTargetDataHandle CachedTargetDataHandle;
	
	FActiveGameplayEffectHandle AimEffectHandle;

	FTimerHandle SpawnBlackHoleTimerHandle;
};
