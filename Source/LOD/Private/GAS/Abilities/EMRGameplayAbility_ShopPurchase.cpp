
#include "EMRGameplayAbility_ShopPurchase.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"
#include "GameFramework/GameStateBase.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Data/Inventory/EMRShopTypes.h"
#include "Engine/World.h"
#include "GAS/Attributes/EMRTeamAttributeSet.h"
#include "Framework/EMRGameState.h"
#include "Interaction/EMRClinicItemActor.h"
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
	
    const UEMRShoppingCartPayload* CartPayload = Cast<UEMRShoppingCartPayload>(TriggerEventData->OptionalObject);
    if (!CartPayload)
    {
            UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] No TriggerEventData; aborting."));
            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
            return;
    }

    PendingCartEntries = CartPayload->GetEntries();
    SpawnedItems.Reset();

    const float ResolvedCost = CartPayload->ComputeTotalCost();
    if (ResolvedCost <= 0.f)
    {
            UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] Invalid cost resolved; aborting."));
            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
            return;
    }

    PurchaseCost   = ResolvedCost;
    bHasCachedCost = true;

    if (TriggerEventData && !FMath::IsNearlyEqual(TriggerEventData->EventMagnitude, ResolvedCost))
    {
    	UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] Client reported cost %.2f but server computed %.2f."),
    		TriggerEventData->EventMagnitude, ResolvedCost);
    }

    UE_LOG(LogTemp, Log, TEXT("[GA_ShopPurchase] ActivateAbility - Cached Cost: %.2f"), PurchaseCost);

	
	// CommitAbility will call CheckCost() again (the real check happens now that we cached the cost)
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] CommitAbility failed (insufficient funds or other)."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	SpawnPurchasedItems(ActorInfo);

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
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
        PendingCartEntries.Reset();
        SpawnedItems.Reset();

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


void UEMRGameplayAbility_ShopPurchase::SpawnPurchasedItems(const FGameplayAbilityActorInfo* ActorInfo)
{
    if (!ActorInfo || !ActorInfo->IsNetAuthority())
    {
        return;
    }

    AActor* AvatarActor = ActorInfo->AvatarActor.Get();
    if (!AvatarActor)
    {
    	UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] Cannot spawn items: missing avatar."));
    	return;
    }

    UWorld* World = AvatarActor->GetWorld();
    if (!World)
    {
    	return;
    }

    const FVector BaseLocation   = AvatarActor->GetActorLocation();
    const FVector ForwardVector = AvatarActor->GetActorForwardVector();
    int32 SpawnIndex = 0;

    for (const FShoppingCartEntry& Entry : PendingCartEntries)
    {
        if (!Entry.Item || Entry.Quantity <= 0)
        {
        	continue;
        }

        TSubclassOf<AActor> SpawnClass = Entry.Item->GetWorldItemClass();
        if (!SpawnClass)
        {
        	UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] No WorldItemClass set for %s; skipping spawn."), *Entry.Item->GetName());
        	continue;
        }

        for (int32 Count = 0; Count < Entry.Quantity; ++Count)
        {
            const FVector SpawnOffset   = ForwardVector * 150.f + FVector(0.f, 75.f * SpawnIndex, 0.f);
            const FTransform SpawnXform(FRotator::ZeroRotator, BaseLocation + SpawnOffset);

            FActorSpawnParameters SpawnParams;
            SpawnParams.Owner      = AvatarActor;
            SpawnParams.Instigator = AvatarActor->GetInstigator();

            if (AActor* SpawnedActor = World->SpawnActor<AActor>(SpawnClass, SpawnXform, SpawnParams))
            {
                UE_LOG(LogTemp, Log, TEXT("[GA_ShopPurchase] Spawned %s for purchase."), *SpawnedActor->GetName());

                SpawnedItems.Add(SpawnedActor);
                SpawnedActor->OnDestroyed.AddDynamic(this, &UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed);

                if (AEMRClinicItemActor* ClinicItem = Cast<AEMRClinicItemActor>(SpawnedActor))
                {
                        ClinicItem->SetItemData(Entry.Item);
                        ClinicItem->SetQuantity(1);
                        ClinicItem->SetItemOwner(AvatarActor);

                        OnItemSpawned.Broadcast(AvatarActor, ClinicItem);
                }
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] Failed to spawn actor of class %s."), *SpawnClass->GetName());
            }

            ++SpawnIndex;
        }
    }
}

void UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed(AActor* DestroyedActor)
{
    SpawnedItems.Remove(DestroyedActor);

    if (AEMRClinicItemActor* ClinicItem = Cast<AEMRClinicItemActor>(DestroyedActor))
    {
            OnItemDestroyed.Broadcast(ClinicItem);
    }
}
