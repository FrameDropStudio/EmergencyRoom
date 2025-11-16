// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameState.h"

#include "GAS/EMRAbilitySystemComponent.h"
#include "GAS/Attributes/EMRTeamAttributeSet.h"
#include "Net/UnrealNetwork.h"


AEMRGameState::AEMRGameState()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystemComponent = CreateDefaultSubobject<UEMRAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UEMRTeamAttributeSet>(TEXT("TeamAttributeSet"));
}


void AEMRGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, bGameplayPaused, COND_None, REPNOTIFY_Always)
}


UAbilitySystemComponent* AEMRGameState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}


void AEMRGameState::OnRep_bGameplayPaused()
{
	
}

