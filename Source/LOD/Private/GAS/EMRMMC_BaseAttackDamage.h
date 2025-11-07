
#pragma once

#include "CoreMinimal.h"
#include "GameplayModMagnitudeCalculation.h"
#include "EMRMMC_BaseAttackDamage.generated.h"


UCLASS()
class UEMRMMC_BaseAttackDamage : public UGameplayModMagnitudeCalculation
{
	GENERATED_BODY()

public:
	UEMRMMC_BaseAttackDamage();
	virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;

private:
	FGameplayEffectAttributeCaptureDefinition AttackDamageCaptureDefinition;
	FGameplayEffectAttributeCaptureDefinition ArmorPenetrationCaptureDefinition;
	FGameplayEffectAttributeCaptureDefinition ArmorCaptureDefinition;
};
