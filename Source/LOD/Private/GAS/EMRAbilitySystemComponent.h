#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "EMRAbilitySystemComponent.generated.h"

enum class EAbilityInputID : uint8;
class UEMRAbilitySystemGenerics;

UCLASS()
class UEMRAbilitySystemComponent : public UAbilitySystemComponent
{
    GENERATED_BODY()

public:
    UEMRAbilitySystemComponent();

    void InitializeAbilitySystemComponent_Server();
	
	
	void AuthApplyGameplayEffectToSelf(const TSubclassOf<UGameplayEffect> GameplayEffect, const int32 Level);
	
};