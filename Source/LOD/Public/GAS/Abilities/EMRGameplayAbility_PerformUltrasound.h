#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayTagContainer.h"
#include "EMRGameplayAbility_PerformUltrasound.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;

class AEMRPatient;

/**
 * Gameplay Ability to validate and complete an ultrasound exam.
 * Triggered from the ultrasound mini-game widget via gameplay event.
 */
UCLASS()
class LOD_API UEMRGameplayAbility_PerformUltrasound : public UGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_PerformUltrasound();

protected:
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound", meta = (Categories = "EMR.Abilities.Exam"))
    FGameplayTag UltrasoundExamTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound")
    TSubclassOf<UGameplayEffect> ExamSuccessEffectClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound")
    TSubclassOf<UGameplayEffect> ExamFailureEffectClass;

    void ApplyEffectToPatient(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* PatientASC, const TSubclassOf<UGameplayEffect>& EffectClass) const;
};
