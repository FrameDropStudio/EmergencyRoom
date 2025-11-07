
#pragma once

#include "CoreMinimal.h"
#include "GameplayModMagnitudeCalculation.h"
#include "EMRMMC_ScalingByLevel.generated.h"


UCLASS()
class UEMRMMC_ScalingByLevel : public UGameplayModMagnitudeCalculation
{
	GENERATED_BODY()

public:
	UEMRMMC_ScalingByLevel();
	virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;

private:
	UPROPERTY(EditDefaultsOnly)
	FGameplayAttribute RateAttribute;

	FGameplayEffectAttributeCaptureDefinition RateAttributeDefinition;

	FGameplayEffectAttributeCaptureDefinition LevelCaptureDefinition;
};
