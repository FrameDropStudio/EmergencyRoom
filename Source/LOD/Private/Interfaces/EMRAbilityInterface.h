
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GAS/Abilities/EMRGameplayTypes.h"
#include "EMRAbilityInterface.generated.h"


class UEMRAbilitySystemGenerics;
class UGameplayAbility;

UINTERFACE()
class UEMRAbilityInterface : public UInterface
{
	GENERATED_BODY()
};


class LOD_API IEMRAbilityInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	virtual const TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>>& GetMainAbilities() const = 0;

	virtual const UEMRAbilitySystemGenerics* GetAbilitySystemGenerics() const = 0;
};
