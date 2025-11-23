// Fill out your copyright notice in the Description page of Project Settings.


#include "Framework/EMRRunGameState.h"

#include "GAS/EMRAbilitySystemComponent.h"
#include "GAS/Attributes/EMRTeamAttributeSet.h"
#include "Net/UnrealNetwork.h"


AEMRRunGameState::AEMRRunGameState()
{
	PrimaryActorTick.bCanEverTick = false;

	TeamASC = CreateDefaultSubobject<UEMRAbilitySystemComponent>(TEXT("TeamASC"));
	TeamASC->SetIsReplicated(true);
	TeamASC->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	
	TeamAttributeSet = CreateDefaultSubobject<UEMRTeamAttributeSet>(TEXT("TeamAttributeSet"));
}


void AEMRRunGameState::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		return;
	}

	UAbilitySystemComponent* TeamASC = GetAbilitySystemComponent();
	if (!TeamASC)
	{
		return;
	}
	
	if (!InitTeamEffects.IsEmpty())
	{
		for (const TSubclassOf<UGameplayEffect>& Effect : InitTeamEffects)
		{
			FGameplayEffectContextHandle ContextHandle = TeamASC->MakeEffectContext();
			FGameplayEffectSpecHandle EffectSpec = TeamASC->MakeOutgoingSpec(Effect, 1, ContextHandle);
			TeamASC->ApplyGameplayEffectSpecToSelf(*EffectSpec.Data.Get());
		}
	}
}


void AEMRRunGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, RunPhase);
	DOREPLIFETIME(ThisClass, bRunFailed);
	DOREPLIFETIME(ThisClass, bDirectorUnlocked);

	DOREPLIFETIME(ThisClass, CurrentCycleIndex);
	DOREPLIFETIME(ThisClass, NightShiftIndexInCycle);
	DOREPLIFETIME(ThisClass, CurrentCycleQuota);
	DOREPLIFETIME(ThisClass, CurrentCycleStartRevenue);

	DOREPLIFETIME(ThisClass, RemainingTimeInNightShift);

	DOREPLIFETIME(ThisClass, CurrentNightShiftDefinition);
	DOREPLIFETIME(ThisClass, NextNightShiftsAvailable);
}


UAbilitySystemComponent* AEMRRunGameState::GetAbilitySystemComponent() const
{
	return TeamASC;
}


float AEMRRunGameState::GetTotalRevenue() const
{
	return TeamAttributeSet ? TeamAttributeSet->GetTotalRevenue() : 0.0f;
}


float AEMRRunGameState::GetBudget() const
{
	return TeamAttributeSet ? TeamAttributeSet->GetBudget() : 0.0f;
}



void AEMRRunGameState::SetRunPhase(EER_RunPhase NewPhase)
{
	if (!HasAuthority())
	{
		return;
	}

	RunPhase = NewPhase;

	// Call on server if we need it to do someting on it
	OnRep_RunPhase();
}


void AEMRRunGameState::SetRunFailed(bool bFailed)
{
	if (!HasAuthority())
	{
		return;
	}

	bRunFailed = bFailed;
}


void AEMRRunGameState::SetFinalMissionUnlocked(bool bUnlocked)
{
	if (!HasAuthority())
	{
		return;
	}

	bDirectorUnlocked = bUnlocked;
}


void AEMRRunGameState::SetCurrentCycleInfo(int32 NewCycleIndex, float NewCycleQuota, float NewCycleStartRevenue)
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentCycleIndex        = NewCycleIndex;
	CurrentCycleQuota        = NewCycleQuota;
	CurrentCycleStartRevenue = NewCycleStartRevenue;

	OnRep_CurrentCycleQuota();
}

void AEMRRunGameState::SetNightShiftIndexInCycle(int32 NewNightShiftIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	NightShiftIndexInCycle = NewNightShiftIndex;
}


void AEMRRunGameState::SetRemainingTimeInNightShift(float NewRemainingTime)
{
	if (!HasAuthority())
	{
		return;
	}

	RemainingTimeInNightShift = NewRemainingTime;
	
	OnRep_RemainingTimeInNightShift();
}


void AEMRRunGameState::SetCurrentNightShiftDefinition(UEMRNightShiftDefinition* NewNightShift)
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentNightShiftDefinition = NewNightShift;
}

void AEMRRunGameState::SetAvailableNextNightShifts(const TArray<UEMRNightShiftDefinition*>& NewList)
{
	if (!HasAuthority())
	{
		return;
	}

	NextNightShiftsAvailable.Reset();
	for (UEMRNightShiftDefinition* NightShiftDef : NewList)
	{
		NextNightShiftsAvailable.Add(NightShiftDef);
	}
}



void AEMRRunGameState::OnRep_RunPhase()
{
}

void AEMRRunGameState::OnRep_CurrentCycleQuota()
{
}

void AEMRRunGameState::OnRep_RemainingTimeInNightShift()
{
}

