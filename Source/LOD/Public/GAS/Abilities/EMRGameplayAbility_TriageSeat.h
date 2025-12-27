#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_TriageSeat.generated.h"

class UEMRTransparentCommonActivatableWidget;
class UEMRFrontendCommonActivatableWidgetBase;

UCLASS()
class LOD_API UEMRGameplayAbility_TriageSeat : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_TriageSeat();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage")
	TSoftClassPtr<UEMRTransparentCommonActivatableWidget> TransparentActivatableWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage", meta = (Categories = "EMR.UI.WidgetStack"))
	FGameplayTag TriageWidgetStackTag;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Triage")
	FName PlayerSeatSocketName = TEXT("SeatSocket");
};
