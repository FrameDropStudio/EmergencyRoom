
#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility.h"
#include "EMRGameplayAbility_Laser.generated.h"


class AEMRTargetActor_Line;

UCLASS()
class LOD_API UEMRGameplayAbility_Laser : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
private:
	UFUNCTION()
	void FireLaser(FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageEnded();

	UFUNCTION()
	void OnLaserCanceled();

	UFUNCTION()
	void TargetReceived(const FGameplayAbilityTargetDataHandle& TargetDataHandle);

	void ManaUpdated(const FOnAttributeChangeData& ManaChangeData);
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Targeting")
	TSubclassOf<AEMRTargetActor_Line> LaserTargetActorClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Targeting")
	FName TargetActorAttachSocketName = TEXT("Laser");
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Effects")
	TSubclassOf<UGameplayEffect> OngoingManaCostEffectClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation")
	TObjectPtr<UAnimMontage> LaserMontage = nullptr;

	FActiveGameplayEffectHandle OngoingManaCostEffectHandle;
	
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Targeting")
	float TargetRange = 4000.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Targeting")
	float CylinderDetectionRadius = 30.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Targeting")
	float TargetingFrequency = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Targeting")
	bool bShouldDrawDebug = false;
};
