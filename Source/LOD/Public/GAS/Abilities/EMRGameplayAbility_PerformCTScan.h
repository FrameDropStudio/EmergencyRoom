#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayTagContainer.h"
#include "EMRGameplayAbility_PerformCTScan.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;

class AEMRPatient;

/**
 * Gameplay Ability to validate and complete a CT scan exam.
 * Triggered from the CT scan mini-game widget via gameplay event.
 */
UCLASS()
class LOD_API UEMRGameplayAbility_PerformCTScan : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_PerformCTScan();

protected:
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan", meta = (Categories = "EMR.Abilities.Exam"))
    FGameplayTag CTScanExamTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan")
    TSubclassOf<UGameplayEffect> ExamSuccessEffectClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan")
    TSubclassOf<UGameplayEffect> ExamFailureEffectClass;

    void ApplyEffectToPatient(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* PatientASC, const TSubclassOf<UGameplayEffect>& EffectClass) const;
};
