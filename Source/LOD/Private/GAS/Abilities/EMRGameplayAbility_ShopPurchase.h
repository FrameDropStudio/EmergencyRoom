#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Data/Inventory/EMRShopTypes.h"
#include "EMRGameplayAbility_ShopPurchase.generated.h"

class UGameplayEffect;
class UAbilitySystemComponent;
class AEMRClinicItemActor;
class UEMRShopItemData;
struct FQueuedClinicItemSpawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnClinicItemSpawned, AActor*, OwningActor, AEMRClinicItemActor*, ItemActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnClinicItemDestroyed, AEMRClinicItemActor*, ItemActor);

USTRUCT()
struct FQueuedClinicItemSpawn
{
    GENERATED_BODY()

    UPROPERTY()
    TWeakObjectPtr<const UEMRShopItemData> ItemData;

    UPROPERTY()
    TSubclassOf<AActor> SpawnClass;

    UPROPERTY()
    FTransform SpawnTransform;

    UPROPERTY()
    int32 StackQuantity = 1;
};

/**
 * Server-only shop purchase ability with dynamic per-activation cost.
 * The cost is cached from the triggering event before CommitAbility().
 */

UCLASS()
class LOD_API UEMRGameplayAbility_ShopPurchase final : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_ShopPurchase();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const override;

	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
    /** GE that subtracts Money using a SetByCaller magnitude (we pass a NEGATIVE value). */
    UPROPERTY(EditDefaultsOnly, Category="EMR|Economy")
    TSubclassOf<UGameplayEffect> SpendMoneyEffect;

	/** SetByCaller tag read by SpendMoneyEffect (e.g., EMR.SetByCaller.Cost.Money). */
    UPROPERTY(EditDefaultsOnly, Category="EMR|Economy")
    FGameplayTag CostSetByCallerTag;

    /** Broadcast when a clinic item is spawned on behalf of this purchase. */
    UPROPERTY(BlueprintAssignable, Category = "EMR|Shop")
    FOnClinicItemSpawned OnItemSpawned;

    /** Broadcast when a previously spawned item is destroyed. */
    UPROPERTY(BlueprintAssignable, Category = "EMR|Shop")
    FOnClinicItemDestroyed OnItemDestroyed;

private:
    /** Cached purchase cost for this activation (authoritative on server). */
    UPROPERTY(Transient)
    float PurchaseCost = 0.f;

    /** True once the cost has been resolved and cached during ActivateAbility(). */
    UPROPERTY(Transient)
    bool bHasCachedCost = false;

    /** Entries pending spawn for this activation. */
    UPROPERTY(Transient)
    TArray<FShoppingCartEntry> PendingCartEntries;

    /** Track spawned actors during this activation to relay lifecycle events. */
    UPROPERTY(Transient)
    TArray<TWeakObjectPtr<AActor>> SpawnedItems;

    /** Per-frame activation cap when draining the spawn queue. */
    UPROPERTY(EditDefaultsOnly, Category="EMR|Shop|Perf", meta = (ClampMin = 1))
    int32 MaxItemsActivatedPerTick = 5;

    /** Interval between spawn batches; 0 = once per frame. */
    UPROPERTY(EditDefaultsOnly, Category="EMR|Shop|Perf", meta = (ClampMin = 0.0f))
    float SpawnBatchInterval = 0.0f;

    /** Pending activation queue so we can spread work across frames. */
    UPROPERTY(Transient)
    TArray<FQueuedClinicItemSpawn> SpawnQueue;

    /** Timer driving batched activation. */
    FTimerHandle SpawnBatchTimerHandle;

    /** Resolve Team ASC (hosted on GameState implementing IAbilitySystemInterface). */
    UAbilitySystemComponent* GetTeamASC(const FGameplayAbilityActorInfo* ActorInfo) const;

    void SpawnPurchasedItems(const FGameplayAbilityActorInfo* ActorInfo);
    void ProcessSpawnQueue();
    void CleanupSpawnTimer();
    void EnqueueSpawnRequests(const AActor& AvatarActor);
    void ActivateSpawnRequests(const FGameplayAbilityActorInfo* ActorInfo, int32 MaxToActivate);

    UFUNCTION()
    void HandleSpawnedItemDestroyed(AActor* DestroyedActor);
};
