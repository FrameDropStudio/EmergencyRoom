// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/Attributes/EMRTeamAttributeSet.h"

#include "Net/UnrealNetwork.h"


void UEMRTeamAttributeSet::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Money, COND_None, REPNOTIFY_Always)
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Reputation, COND_None, REPNOTIFY_Always)
}


void UEMRTeamAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	
}


void UEMRTeamAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	
}


void UEMRTeamAttributeSet::OnRep_Money(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Money, OldValue)

}


void UEMRTeamAttributeSet::OnRep_Reputation(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Reputation, OldValue)

}
