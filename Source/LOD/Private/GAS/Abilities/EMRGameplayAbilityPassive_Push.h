
#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility.h"
#include "EMRGameplayAbilityPassive_Push.generated.h"


UCLASS()
class LOD_API UEMRGameplayAbilityPassive_Push : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbilityPassive_Push();
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Launch")
	TMap<FGameplayTag, FVector> LaunchProfilesMap;
};
