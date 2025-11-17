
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
#include "Interaction/EMRClinicItemPoolSubsystem.h"
#include "Interaction/EMRItemBox.h"
#include "EMRTags.h"
#include "TimerManager.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"


UEMRGameplayAbility_ShopPurchase::UEMRGameplayAbility_ShopPurchase()
{
        InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
        NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag   = EMRTags::Abilities::Player::ShopPurchase;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}

namespace
{
FVector ResolveItemBoxExtent(const TSubclassOf<AEMRItemBox>& ItemBoxClass)
{
    if (!ItemBoxClass)
    {
        return FVector::ZeroVector;
    }

    const AEMRItemBox* DefaultBox = ItemBoxClass->GetDefaultObject<AEMRItemBox>();
    if (!DefaultBox)
    {
        return FVector::ZeroVector;
    }

    if (const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(DefaultBox->GetComponentByClass(UStaticMeshComponent::StaticClass())))
    {
        return Mesh->Bounds.BoxExtent;
    }

    return FVector::ZeroVector;
}

bool FindClearItemBoxSpawn(const UWorld& World,
                           const FTransform& DesiredTransform,
                           const FVector& HalfExtent,
                           const AActor* ActorToIgnore,
                           FTransform& OutTransform)
{
    const FVector ExtentToUse = HalfExtent.IsNearlyZero() ? FVector(50.f) : HalfExtent;
    const FCollisionShape BoxShape = FCollisionShape::MakeBox(ExtentToUse);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ItemBoxSpawn), false, ActorToIgnore);

    const FVector DesiredLocation = DesiredTransform.GetLocation();
    const FQuat DesiredRotation   = DesiredTransform.GetRotation();

    if (!World.OverlapBlockingTestByChannel(DesiredLocation, DesiredRotation, ECC_WorldDynamic, BoxShape, QueryParams))
    {
        OutTransform = DesiredTransform;
        return true;
    }

    const FVector Forward     = DesiredRotation.GetForwardVector();
    const FVector PerpRight   = FVector::CrossProduct(FVector::UpVector, Forward).GetSafeNormal();
    const float StepDistance  = ExtentToUse.Size() * 1.5f;
    const TArray<float> Steps = {1.f, -1.f, 2.f, -2.f, 3.f, -3.f};

    for (float Step : Steps)
    {
        const FVector CandidateLocation = DesiredLocation + PerpRight * (Step * StepDistance);
        if (!World.OverlapBlockingTestByChannel(CandidateLocation, DesiredRotation, ECC_WorldDynamic, BoxShape, QueryParams))
        {
            OutTransform = FTransform(DesiredRotation, CandidateLocation, DesiredTransform.GetScale3D());
            return true;
        }
    }

    return false;
}
} // namespace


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
    ItemBoxSpawnQueue.Reset();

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
    SpawnQueue.Reset();
    ItemBoxSpawnQueue.Reset();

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
    	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
        return;
    }

    AActor* AvatarActor = ActorInfo->AvatarActor.Get();
    if (!AvatarActor)
    {
        UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] Cannot spawn items: missing avatar."));
    	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
        return;
    }


    SpawnQueue.Reset();
    ItemBoxSpawnQueue.Reset();

    EnqueueItemBoxRequests(*AvatarActor);
    ActivateItemBoxSpawns(ActorInfo, ItemBoxSpawnQueue.Num());

        EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}


void UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed(AActor* DestroyedActor)
{
    SpawnedItems.Remove(DestroyedActor);

    if (AEMRClinicItemActor* ClinicItem = Cast<AEMRClinicItemActor>(DestroyedActor))
    {
        OnItemDestroyed.Broadcast(ClinicItem);
    }
}


void UEMRGameplayAbility_ShopPurchase::EnqueueSpawnRequests(const AActor& AvatarActor)
{
    const FVector BaseLocation  = AvatarActor.GetActorLocation();
    const FVector ForwardVector = AvatarActor.GetActorForwardVector();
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
            UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] No WorldItemClass set for %s; skipping spawn."),
                   *Entry.Item->GetName());
            continue;
        }

        const int32 NumUnits = Entry.Quantity;

        for (int32 Count = 0; Count < NumUnits; ++Count)
        {
            const FVector SpawnOffset   = ForwardVector * 150.f + FVector(0.f, 75.f * SpawnIndex, 0.f);
            const FTransform SpawnXform(FRotator::ZeroRotator, BaseLocation + SpawnOffset);

            FQueuedClinicItemSpawn Request;
            Request.ItemData      = Entry.Item;
            Request.SpawnClass    = SpawnClass;
            Request.SpawnTransform = SpawnXform;
            Request.StackQuantity = 1;

            SpawnQueue.Add(MoveTemp(Request));
            ++SpawnIndex;
        }
    }
}

void UEMRGameplayAbility_ShopPurchase::EnqueueItemBoxRequests(const AActor& AvatarActor)
{
    const FVector BaseLocation  = AvatarActor.GetActorLocation();
    const FVector ForwardVector = AvatarActor.GetActorForwardVector();
    int32 SpawnIndex            = 0;

    if (!ItemBoxClass)
    {
        UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] No ItemBoxClass configured; cannot spawn boxes."));
        return;
    }

    TMap<FGameplayTag, TArray<const UEMRShopItemData*>> ItemsByType;

    for (const FShoppingCartEntry& Entry : PendingCartEntries)
    {
        if (!Entry.Item || Entry.Quantity <= 0)
        {
            continue;
        }

        const FGameplayTag ItemType = ResolveItemTypeForEntry(*Entry.Item);
        if (!ItemType.IsValid())
        {
            UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] Could not resolve item type for %s; defaulting to PhysicalCare."),
                   *Entry.Item->GetName());
        }

        TArray<const UEMRShopItemData*>& Bucket = ItemsByType.FindOrAdd(ItemType);
        for (int32 Count = 0; Count < Entry.Quantity; ++Count)
        {
            Bucket.Add(Entry.Item);
        }
    }

    for (const TPair<FGameplayTag, TArray<const UEMRShopItemData*>>& Bucket : ItemsByType)
    {
        const TArray<const UEMRShopItemData*>& Items = Bucket.Value;
        int32 Processed = 0;

        while (Processed < Items.Num())
        {
            const FVector SpawnOffset   = ForwardVector * 150.f + FVector(0.f, 125.f * SpawnIndex, 0.f);
            const FTransform SpawnXform(FRotator::ZeroRotator, BaseLocation + SpawnOffset);

            FQueuedItemBoxSpawn Request;
            Request.ItemType      = Bucket.Key;
            Request.SpawnTransform = SpawnXform;
            Request.Capacity       = DefaultBoxCapacity;

            const int32 ItemsForBox = FMath::Min(DefaultBoxCapacity, Items.Num() - Processed);
            for (int32 i = 0; i < ItemsForBox; ++i)
            {
                Request.Items.Add(Items[Processed + i]);
            }

            Processed += ItemsForBox;
            ++SpawnIndex;

            ItemBoxSpawnQueue.Add(MoveTemp(Request));
        }
    }
}


void UEMRGameplayAbility_ShopPurchase::ActivateSpawnRequests(const FGameplayAbilityActorInfo* ActorInfo, int32 MaxToActivate)
{
    if (!ActorInfo || !ActorInfo->IsNetAuthority() || MaxToActivate <= 0)
    {
        return;
    }

    AActor* AvatarActor = ActorInfo->AvatarActor.Get();
    if (!AvatarActor)
    {
        return;
    }

    UWorld* World = AvatarActor->GetWorld();
    if (!World)
    {
        return;
    }
	

    while (!SpawnQueue.IsEmpty())
    {
        FQueuedClinicItemSpawn Request = SpawnQueue[0];
        SpawnQueue.RemoveAt(0);

        if (!Request.ItemData.IsValid() || !Request.SpawnClass)
        {
            continue;
        }

        AActor* SpawnedActor = nullptr;

        if (Request.SpawnClass->IsChildOf(AEMRClinicItemActor::StaticClass()))
        {
            UEMRClinicItemPoolSubsystem* PoolSubsystem = World->GetSubsystem<UEMRClinicItemPoolSubsystem>();
            if (PoolSubsystem)
            {
                AActor* PooledActor = PoolSubsystem->Acquire(Request.SpawnClass.Get(), Request.SpawnTransform, AvatarActor);
                const bool bAlreadyActive = PooledActor && SpawnedItems.Contains(PooledActor);

                if (bAlreadyActive)
                {
                    UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] Pool returned an already active item; spawning fresh instance."));
                }
                else if (PooledActor)
                {
                    SpawnedActor = PooledActor;
                }
            }
        }

        if (!SpawnedActor)
        {
            FActorSpawnParameters SpawnParams;
            SpawnParams.Owner      = AvatarActor;
            SpawnParams.Instigator = AvatarActor->GetInstigator();
            SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

            SpawnedActor = World->SpawnActor<AActor>(Request.SpawnClass, Request.SpawnTransform, SpawnParams);
        }

        if (!SpawnedActor)
        {
            UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] Failed to spawn actor of class %s."),
                   *Request.SpawnClass->GetName());
            continue;
        }

        UE_LOG(LogTemp, Verbose, TEXT("[GA_ShopPurchase] Activated spawn for %s."), *SpawnedActor->GetName());

        SpawnedItems.Add(SpawnedActor);
        if (!SpawnedActor->OnDestroyed.IsAlreadyBound(this, &UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed))
        {
            SpawnedActor->OnDestroyed.AddDynamic(this, &UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed);
        }

        if (AEMRClinicItemActor* ClinicItem = Cast<AEMRClinicItemActor>(SpawnedActor))
        {
            ClinicItem->SetItemData(Request.ItemData.Get());
            ClinicItem->SetQuantity(Request.StackQuantity);
            ClinicItem->SetItemOwner(AvatarActor);
            ClinicItem->ForceNetUpdate();

            OnItemSpawned.Broadcast(AvatarActor, ClinicItem);
        }
    }
}

void UEMRGameplayAbility_ShopPurchase::ActivateItemBoxSpawns(const FGameplayAbilityActorInfo* ActorInfo, int32 MaxToActivate)
{
    if (!ActorInfo || !ActorInfo->IsNetAuthority() || MaxToActivate <= 0 || ItemBoxSpawnQueue.IsEmpty())
    {
        return;
    }

    AActor* AvatarActor = ActorInfo->AvatarActor.Get();
    if (!AvatarActor)
    {
        return;
    }

    UWorld* World = AvatarActor->GetWorld();
    if (!World)
    {
        return;
    }

    if (ItemBoxCollisionExtent.IsNearlyZero())
    {
        ItemBoxCollisionExtent = ResolveItemBoxExtent(ItemBoxClass);
    }

    while (!ItemBoxSpawnQueue.IsEmpty())
    {
        FQueuedItemBoxSpawn Request = ItemBoxSpawnQueue[0];
        ItemBoxSpawnQueue.RemoveAt(0);

        FTransform ResolvedTransform;
        if (!FindClearItemBoxSpawn(*World, Request.SpawnTransform, ItemBoxCollisionExtent, AvatarActor, ResolvedTransform))
        {
            UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] Could not find non-overlapping spawn for item box; skipping."));
            continue;
        }

        FActorSpawnParameters SpawnParams;
        SpawnParams.Owner      = AvatarActor;
        SpawnParams.Instigator = AvatarActor->GetInstigator();
        SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

        AEMRItemBox* ItemBox = World->SpawnActor<AEMRItemBox>(ItemBoxClass, ResolvedTransform, SpawnParams);
        if (!ItemBox)
        {
            UE_LOG(LogTemp, Error, TEXT("[GA_ShopPurchase] Failed to spawn ItemBox."));
            continue;
        }

        SpawnedItems.Add(ItemBox);
        if (!ItemBox->OnDestroyed.IsAlreadyBound(this, &UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed))
        {
            ItemBox->OnDestroyed.AddDynamic(this, &UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed);
        }

        if (Request.Capacity > 0)
        {
            ItemBox->SetMaxCapacity(Request.Capacity);
        }

        ItemBox->SetItemType(Request.ItemType);

        for (const TWeakObjectPtr<const UEMRShopItemData>& ItemData : Request.Items)
        {
            if (!ItemData.IsValid())
            {
                continue;
            }

            const TSubclassOf<AActor> SpawnClass = ItemData->GetWorldItemClass();
            if (!SpawnClass)
            {
                UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] No WorldItemClass set for %s; skipping."), *ItemData->GetName());
                continue;
            }

            FTransform ItemTransform = Request.SpawnTransform;
            AActor* SpawnedActor     = nullptr;

            if (SpawnClass->IsChildOf(AEMRClinicItemActor::StaticClass()))
            {
                if (UEMRClinicItemPoolSubsystem* PoolSubsystem = World->GetSubsystem<UEMRClinicItemPoolSubsystem>())
                {
                    AActor* PooledActor = PoolSubsystem->Acquire(SpawnClass.Get(), ItemTransform, AvatarActor);
                    const bool bAlreadyActive = PooledActor && SpawnedItems.Contains(PooledActor);
                    if (!bAlreadyActive)
                    {
                        SpawnedActor = PooledActor;
                    }
                }
            }

            if (!SpawnedActor)
            {
                SpawnedActor = World->SpawnActor<AActor>(SpawnClass, ItemTransform, SpawnParams);
            }

            if (!SpawnedActor)
            {
                UE_LOG(LogTemp, Warning, TEXT("[GA_ShopPurchase] Failed to spawn actor of class %s."), *SpawnClass->GetName());
                continue;
            }

            SpawnedItems.Add(SpawnedActor);
            if (!SpawnedActor->OnDestroyed.IsAlreadyBound(this, &UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed))
            {
                SpawnedActor->OnDestroyed.AddDynamic(this, &UEMRGameplayAbility_ShopPurchase::HandleSpawnedItemDestroyed);
            }

            if (AEMRClinicItemActor* ClinicItem = Cast<AEMRClinicItemActor>(SpawnedActor))
            {
                ClinicItem->SetItemData(ItemData.Get());
                ClinicItem->SetQuantity(1);
                ClinicItem->SetItemOwner(AvatarActor);
                ClinicItem->ForceNetUpdate();

                ItemBox->AddItem(*ClinicItem);
                OnItemSpawned.Broadcast(AvatarActor, ClinicItem);
            }
        }
    }
}

FGameplayTag UEMRGameplayAbility_ShopPurchase::ResolveItemTypeForEntry(const UEMRShopItemData& ItemData) const
{
    const FGameplayTag ExplicitType = ItemData.GetItemType();
    if (ExplicitType.IsValid())
    {
        return ExplicitType;
    }

    return EMRTags::Items::Type::PhysicalCare;
}



/*
void UEMRGameplayAbility_ShopPurchase::SpawnTick_Kickoff()
{
	ProcessSpawnQueue();

	if (!SpawnQueue.IsEmpty())
	{
		if (UAbilityTask_WaitDelay* DelayTask = UAbilityTask_WaitDelay::WaitDelay(this, 1.0f))
		{
			DelayTask->OnFinish.AddDynamic(this, &UEMRGameplayAbility_ShopPurchase::SpawnTick_OnDelayFinished);
			DelayTask->ReadyForActivation();
		}
		return;
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	UE_LOG(LogTemp, Log, TEXT("[GA_ShopPurchase] Purchase committed with pooled, batched spawns."));
}




void UEMRGameplayAbility_ShopPurchase::SpawnTick_OnDelayFinished()
{
	SpawnTick_Kickoff();
}


void UEMRGameplayAbility_ShopPurchase::ProcessSpawnQueue()
{
	const FGameplayAbilityActorInfo* ActorInfo = CurrentActorInfo;
	if (!ActorInfo || !ActorInfo->IsNetAuthority())
	{
		CleanupSpawnTimer();
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		return;
	}

	ActivateSpawnRequests(ActorInfo, MaxItemsActivatedPerTick);

	if (SpawnQueue.IsEmpty())
	{
		CleanupSpawnTimer();
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		UE_LOG(LogTemp, Log, TEXT("[GA_ShopPurchase] Purchase committed with pooled, batched spawns."));
	}
}


void UEMRGameplayAbility_ShopPurchase::CleanupSpawnTimer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpawnBatchTimerHandle);
	}
}*/
