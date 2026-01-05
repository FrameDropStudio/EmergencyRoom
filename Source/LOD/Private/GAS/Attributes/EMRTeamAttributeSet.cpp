// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/Attributes/EMRTeamAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"


void UEMRTeamAttributeSet::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Budget, COND_None, REPNOTIFY_Always)
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, TotalRevenue, COND_None, REPNOTIFY_Always)
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Reputation, COND_None, REPNOTIFY_Always)
}


void UEMRTeamAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetReputationAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, 100.f);
	}
}


void UEMRTeamAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetReputationAttribute())
	{
		const float ClampedValue = FMath::Clamp(GetReputation(), 0.f, 100.f);
		SetReputation(ClampedValue);
	}
}


void UEMRTeamAttributeSet::OnRep_Budget(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Budget, OldValue)
}


void UEMRTeamAttributeSet::OnRep_TotalRevenue(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, TotalRevenue, OldValue)
}


void UEMRTeamAttributeSet::OnRep_Reputation(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Reputation, OldValue)
}
