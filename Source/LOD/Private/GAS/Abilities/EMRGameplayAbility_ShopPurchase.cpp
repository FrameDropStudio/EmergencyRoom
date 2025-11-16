#include "EMRGameplayAbility_ShopPurchase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"
#include "GameFramework/GameStateBase.h"

#include "GAS/Attributes/EMRTeamAttributeSet.h"
#include "Framework/EMRGameState.h"
#include "EMRTags.h"

UEMRGameplayAbility_ShopPurchase::UEMRGameplayAbility_ShopPurchase()
{
	InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag   = EMRTags::Abilities::Player::ShopPurchase;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}

void UEMRGameplayAbility_ShopPurchase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                       const FGameplayAbilityActorInfo* ActorInfo,
                                                       const FGameplayAbilityActivationInfo ActivationInfo,
                                                       const FGameplayEventData* TriggerEventData)
{
	if (!HasAuthority(&ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Resolve the purchase cost for THIS activation.
	// Prefer: recompute from server-side catalog using an ItemId from TriggerEventData,
	// rather than trusting EventMagnitude blindly.
	
	float ResolvedCost = 0.f;
	if (TriggerEventData)
	{
		ResolvedCost = TriggerEventData->EventMagnitude; // TEMP: replace with server-side lookup
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] No TriggerEventData; aborting."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	PurchaseCost   = ResolvedCost;
	bHasCachedCost = true;

	UE_LOG(LogTemp, Log, TEXT("[GA_ShopPurchase] ActivateAbility - Cached Cost: %.2f"), PurchaseCost);

	// CommitAbility will call CheckCost() again (the real check happens now that we cached the cost)
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] CommitAbility failed (insufficient funds or other)."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
	// ... continue with purchase success flow: grant items, add to team inventory, messages, etc.
	UE_LOG(LogTemp, Log, TEXT("[GA_ShopPurchase] Purchase committed."));
}


bool UEMRGameplayAbility_ShopPurchase::CheckCost(const FGameplayAbilitySpecHandle Handle,
                                                 const FGameplayAbilityActorInfo* ActorInfo,
                                                 FGameplayTagContainer* OptionalRelevantTags) const
{
	// Client pre-check: let the server decide
	if (!ActorInfo || !ActorInfo->IsNetAuthority())
	{
		return true;
	}

	// Pre-activation CheckCost occurs BEFORE ActivateAbility when triggered by GameplayEvent.
	// If the cost hasn't been cached yet, skip the check here; the real check will happen at CommitAbility().
	if (!bHasCachedCost)
	{
		UE_LOG(LogTemp, Verbose, TEXT("[GA_ShopPurchase] CheckCost (pre) — skipping (no cached cost yet)."));
		return true;
	}

	UAbilitySystemComponent* TeamASC = GetTeamASC(ActorInfo);
	if (!TeamASC)
	{
		UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] CheckCost — Team ASC not found."));
		return false;
	}

	const float TeamMoney = TeamASC->GetNumericAttribute(UEMRTeamAttributeSet::GetMoneyAttribute());
	const bool bEnough    = (TeamMoney >= PurchaseCost);

	UE_LOG(LogTemp, Log, TEXT("[GA_ShopPurchase] CheckCost (commit) Need: %.2f, Have: %.2f -> %s"),
	       PurchaseCost, TeamMoney, bEnough ? TEXT("PASS") : TEXT("FAIL"));

	if (!bEnough && OptionalRelevantTags)
	{
		OptionalRelevantTags->AddTag(EMRTags::Abilities::Player::ShopPurchase);
	}
	return bEnough;
}


void UEMRGameplayAbility_ShopPurchase::ApplyCost(const FGameplayAbilitySpecHandle Handle,
                                                 const FGameplayAbilityActorInfo* ActorInfo,
                                                 const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (!ActorInfo || !ActorInfo->IsNetAuthority())
	{
		return;
	}

	UAbilitySystemComponent* SourceASC = ActorInfo->AbilitySystemComponent.Get();
	UAbilitySystemComponent* TeamASC   = GetTeamASC(ActorInfo);

	if (!SourceASC || !TeamASC || !SpendMoneyEffect || !CostSetByCallerTag.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] ApplyCost — missing ASC/GE/Tag."));
		return;
	}

	// Build effect spec; we pass a NEGATIVE magnitude so the GE simply adds it.
	FGameplayEffectContextHandle Ctx = SourceASC->MakeEffectContext();
	Ctx.AddSourceObject(this);

	const int32 AbilityLevel = GetAbilityLevel(Handle, ActorInfo);
	FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(SpendMoneyEffect, AbilityLevel, Ctx);
	if (!SpecHandle.IsValid())
	{
		return;
	}

	SpecHandle.Data->SetSetByCallerMagnitude(CostSetByCallerTag, -PurchaseCost);
	SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TeamASC);
}

void UEMRGameplayAbility_ShopPurchase::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                                  const FGameplayAbilityActorInfo* ActorInfo,
                                                  const FGameplayAbilityActivationInfo ActivationInfo,
                                                  const bool bReplicateEndAbility,
                                                  const bool bWasCancelled)
{
	// Reset per-activation state
	PurchaseCost   = 0.f;
	bHasCachedCost = false;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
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
