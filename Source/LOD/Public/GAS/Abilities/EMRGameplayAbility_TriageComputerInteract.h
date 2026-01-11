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
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

private:
	void StartConfirmTask();
	void StartCancelTask();

	UFUNCTION()
	void HandleConfirmPressed(float TimeWaited);

	UFUNCTION()
	void HandleCancelEvent(FGameplayEventData Payload);

	UPROPERTY()
	TWeakObjectPtr<class AEMRTriageComputerActor> ActiveComputer;

	UPROPERTY()
	TWeakObjectPtr<class AEMRPlayerCharacter> ActivePlayer;

	UPROPERTY()
	TObjectPtr<class UAbilityTask_WaitInputPress> ConfirmTask;

	UPROPERTY()
	TObjectPtr<class UAbilityTask_WaitGameplayEvent> CancelTask;

	int32 CachedInputID = INDEX_NONE;
	bool bIgnoreInitialCancelEvent = false;
};
