// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameplayAbility_ShopPurchase.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "EMRTags.h"
#include "Framework/EMRGameState.h"
#include "GAS/Attributes/EMRTeamAttributeSet.h"


UEMRGameplayAbility_ShopPurchase::UEMRGameplayAbility_ShopPurchase()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer AssetTags;
	AssetTags.AddTag(EMRTags::Abilities::Player::ShopPurchase);
	SetAssetTags(AssetTags);

	BlockAbilitiesWithTag.AddTag(EMRTags::Abilities::Player::ShopPurchase);

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Abilities::Player::ShopPurchase;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
	
}


void UEMRGameplayAbility_ShopPurchase::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (TriggerEventData)
	{
		PurchaseCost = TriggerEventData->EventMagnitude;
	}
	
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("ShopPurchase validated"))
}


bool UEMRGameplayAbility_ShopPurchase::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!ActorInfo || !HasAuthority(&CurrentActivationInfo)) return false;

	UAbilitySystemComponent* TeamASC = GetTeamASC(ActorInfo);
	if (!TeamASC) return false;

	const float CurrentTeamMoney = TeamASC->GetNumericAttribute(UEMRTeamAttributeSet::GetMoneyAttribute());

	return (CurrentTeamMoney >= PurchaseCost);
}


void UEMRGameplayAbility_ShopPurchase::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (!ActorInfo || !HasAuthority(&CurrentActivationInfo)) return;

	UAbilitySystemComponent* AvatarASC = ActorInfo->AbilitySystemComponent.Get();
	UAbilitySystemComponent* TeamASC = GetTeamASC(ActorInfo);
	if (!AvatarASC || !TeamASC || !SpendMoneyEffect) return;

	FGameplayEffectContextHandle ContextHandle = AvatarASC->MakeEffectContext();
	ContextHandle.AddSourceObject(this);

	const int32 AbilityLevel = GetAbilityLevel(Handle, ActorInfo);
	FGameplayEffectSpecHandle EffectSpec = AvatarASC->MakeOutgoingSpec(SpendMoneyEffect, AbilityLevel, ContextHandle);

	EffectSpec.Data->SetSetByCallerMagnitude(CostSetByCallerTag, PurchaseCost);

	AvatarASC->ApplyGameplayEffectSpecToTarget(*EffectSpec.Data.Get(), TeamASC);
}


UAbilitySystemComponent* UEMRGameplayAbility_ShopPurchase::GetTeamASC(const FGameplayAbilityActorInfo* ActorInfo) const
{
	if (!ActorInfo || !ActorInfo->AvatarActor.IsValid()) return nullptr;

	if (!ActorInfo->AvatarActor->GetWorld()) return nullptr;
	
	AEMRGameState* GameState = Cast<AEMRGameState>(GetWorld()->GetGameState());
	if (!GameState) return nullptr;

	if (IAbilitySystemInterface* GameStateASI = Cast<IAbilitySystemInterface>(GameState))
	{
		return GameStateASI->GetAbilitySystemComponent();
	}
	return nullptr;
}
