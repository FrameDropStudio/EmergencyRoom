
#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility.h"
#include "EMRGameplayAbility_Uppercut.generated.h"


UCLASS()
class LOD_API UEMRGameplayAbility_Uppercut : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_Uppercut();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
private:
	void PlayUppercutMontageAndWaitTask();
	void WaitUppercutPhaseChangeTask();
	void WaitTargetsPositionsForUppercutLaunchTask();
	
	void StartClicConfirmWindow();

	UFUNCTION()
	void ApplyAllGameplayEffectsToTarget(FGameplayEventData EventData);
	
	UFUNCTION()
	void OnUppercutPhaseChangedGameplayEventReceived(FGameplayEventData EventData);

	UFUNCTION()
	void HandleBasicAttackPressed();
	
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Ability|Animation")
	TObjectPtr<UAnimMontage> UppercutMontage;

	FName NextUppercutPhase = NAME_None;
};
