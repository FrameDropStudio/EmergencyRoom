#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Data/Inventory/EMRShopTypes.h"
#include "EMRGameplayAbility_ShopPurchase.generated.h"

class UGameplayEffect;
class UAbilitySystemComponent;
class AEMRClinicItemActor;
class AEMRItemBox;
class UEMRShopItemData;
struct FQueuedClinicItemSpawn;
struct FQueuedItemBoxSpawn;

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

USTRUCT()
struct FQueuedItemBoxSpawn
{
    GENERATED_BODY()

    UPROPERTY()
    FGameplayTag ItemType;

    UPROPERTY()
    FTransform SpawnTransform;

    UPROPERTY()
    int32 Capacity = 0;

    UPROPERTY()
    TArray<TWeakObjectPtr<const UEMRShopItemData>> Items;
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
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Shop")
    TSubclassOf<AEMRItemBox> ItemBoxClass;

    /** Cached collision half-extent for item boxes to avoid overlaps on spawn. */
    UPROPERTY(Transient)
    FVector ItemBoxCollisionExtent = FVector::ZeroVector;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Shop", meta = (ClampMin = 1))
    int32 DefaultBoxCapacity = 6;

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
	

    /** Pending activation queue so we can spread work across frames. */
    UPROPERTY(Transient)
    TArray<FQueuedClinicItemSpawn> SpawnQueue;

    UPROPERTY(Transient)
    TArray<FQueuedItemBoxSpawn> ItemBoxSpawnQueue;



    /** Resolve Team ASC (hosted on GameState implementing IAbilitySystemInterface). */
    UAbilitySystemComponent* GetTeamASC(const FGameplayAbilityActorInfo* ActorInfo) const;

    void SpawnPurchasedItems(const FGameplayAbilityActorInfo* ActorInfo);

    void EnqueueSpawnRequests(const AActor& AvatarActor);
    void EnqueueItemBoxRequests(const AActor& AvatarActor);
    void ActivateSpawnRequests(const FGameplayAbilityActorInfo* ActorInfo, int32 MaxToActivate);
    void ActivateItemBoxSpawns(const FGameplayAbilityActorInfo* ActorInfo, int32 MaxToActivate);

    FGameplayTag ResolveItemTypeForEntry(const UEMRShopItemData& ItemData) const;

    UFUNCTION()
    void HandleSpawnedItemDestroyed(AActor* DestroyedActor);





	/*UFUNCTION()
	void SpawnTick_Kickoff();

	UFUNCTION()
	void SpawnTick_OnDelayFinished();

	FTimerHandle SpawnBatchTimerHandle;

	UPROPERTY(EditDefaultsOnly, Category="EMR|Shop|Perf", meta = (ClampMin = 1))
	int32 MaxItemsActivatedPerTick = 5;

	UPROPERTY(EditDefaultsOnly, Category="EMR|Shop|Perf", meta = (ClampMin = 0.0f))
	float SpawnBatchInterval = 0.1f;
	
	void ProcessSpawnQueue();
	void CleanupSpawnTimer();	*/
};
