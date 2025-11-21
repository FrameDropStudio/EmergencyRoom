// Fill out your copyright notice in the Description page of Project Settings.


#include "Framework/EMRGameState.h"

#include "GAS/EMRAbilitySystemComponent.h"
#include "GAS/Attributes/EMRTeamAttributeSet.h"
#include "Net/UnrealNetwork.h"


AEMRGameState::AEMRGameState()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystemComponent = CreateDefaultSubobject<UEMRAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	TeamAttributeSet = CreateDefaultSubobject<UEMRTeamAttributeSet>(TEXT("TeamAttributeSet"));
}


void AEMRGameState::BeginPlay()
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


void AEMRGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}


UAbilitySystemComponent* AEMRGameState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

