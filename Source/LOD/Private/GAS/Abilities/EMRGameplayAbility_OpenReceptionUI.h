// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility_OpenMachineUI.h"
#include "EMRGameplayAbility_OpenReceptionUI.generated.h"


UCLASS()
class LOD_API UEMRGameplayAbility_OpenReceptionUI : public UEMRGameplayAbility_OpenMachineUI
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_OpenReceptionUI();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	void OpenMachineUI(AEMRPlayerController* InPlayerController, const AEMRPatient* InPatient) override;
};
