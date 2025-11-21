
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "EMRTeamAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)


UCLASS()
class UEMRTeamAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	ATTRIBUTE_ACCESSORS(UEMRTeamAttributeSet, Money)
	ATTRIBUTE_ACCESSORS(UEMRTeamAttributeSet, Reputation)
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
	



private:
	UPROPERTY(ReplicatedUsing = OnRep_Money, BlueprintReadOnly, Category = "EMR|Attributes|VitalSigns", meta=(AllowPrivateAccess = "true"))
	FGameplayAttributeData Money;

	UPROPERTY(ReplicatedUsing = OnRep_Reputation, BlueprintReadOnly, Category = "EMR|Attributes|VitalSigns", meta=(AllowPrivateAccess = "true"))
	FGameplayAttributeData Reputation;

	
	UFUNCTION()
	void OnRep_Money(const FGameplayAttributeData& OldValue);
    
	UFUNCTION()
	void OnRep_Reputation(const FGameplayAttributeData& OldValue);
};
