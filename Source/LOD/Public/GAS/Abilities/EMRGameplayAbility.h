
#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "EMRGameplayAbility.generated.h"

class UAnimInstance;

UCLASS()
class UEMRGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	UAnimInstance* GetAvatarAnimInstance() const;
	
	ACharacter* GetAvatarCharacter();

	void SendLocalGameplayEvent(const FGameplayTag& EventTag, const FGameplayEventData& EventData);
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "EMR|Debug")
	bool bDrawDebug = false;
	
private:
	UPROPERTY()
	TObjectPtr<ACharacter> AvatarCharacter;
};
