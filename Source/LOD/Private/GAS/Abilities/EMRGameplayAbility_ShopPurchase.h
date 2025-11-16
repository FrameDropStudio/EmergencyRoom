#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Data/Inventory/EMRShopTypes.h"
#include "EMRGameplayAbility_ShopPurchase.generated.h"

class UGameplayEffect;
class UAbilitySystemComponent;
class AEMRClinicItemActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnClinicItemSpawned, AActor*, OwningActor, AEMRClinicItemActor*, ItemActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnClinicItemDestroyed, AEMRClinicItemActor*, ItemActor);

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

        /** Resolve Team ASC (hosted on GameState implementing IAbilitySystemInterface). */
        UAbilitySystemComponent* GetTeamASC(const FGameplayAbilityActorInfo* ActorInfo) const;

        void SpawnPurchasedItems(const FGameplayAbilityActorInfo* ActorInfo);

        UFUNCTION()
        void HandleSpawnedItemDestroyed(AActor* DestroyedActor);
};
