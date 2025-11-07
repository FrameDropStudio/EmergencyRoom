
#pragma once

#include "CoreMinimal.h"
#include "EMRInventoryItem.h"
#include "Components/ActorComponent.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "EMRInventoryComponent.generated.h"


class UEMRShopItemData;
class UAbilitySystemComponent;


USTRUCT(BlueprintType)
struct FInventoryEntry
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FInventoryItemHandle Handle;
	
	UPROPERTY()
	TSoftObjectPtr<UEMRShopItemData> ShopItemData;
	
	UPROPERTY()
	int32 StackCount = 1;
};


DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemAddedDelegate, const UEMRInventoryItem* /* NewInventoryItemAdded */)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemRemovedDelegate, const FInventoryItemHandle& /* ItemHandle */)
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnItemStackCountChangedDelegate, const FInventoryItemHandle&, int32 /* NewStackCount */)
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnItemAbilityCommitted, const FInventoryItemHandle&, float /* CooldownTimeRemaining*/, float /* CooldownDuration */)

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LOD_API UEMRInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEMRInventoryComponent();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	void TryPurchaseItem(const UEMRShopItemData* ItemToPurchase);
	void TrySellingItem(const FInventoryItemHandle& ItemToSellHandle);
	void TryActivateItem(const FInventoryItemHandle& ItemToActivateHandle);

	int32 GetCapacity() const { return InventoryCapacity; }
	FOnItemAddedDelegate OnItemAdded;
	FOnItemRemovedDelegate OnItemRemoved;
	FOnItemStackCountChangedDelegate OnItemStackCountChanged;
	FOnItemAbilityCommitted OnItemAbilityCommitted;

	void ItemSlotChanged(const FInventoryItemHandle& Handle, int32 NewSlotNumber);
	UEMRInventoryItem* GetInventoryItemByHandle(const FInventoryItemHandle& Handle) const;

	bool IsInventoryFullFor(const UEMRShopItemData* Item) const;

	bool IsAllSlotsOccupied() const;
	UEMRInventoryItem* GetAvailableStackForItem(const UEMRShopItemData* Item) const;

	bool FindIngredientsForItem(const UEMRShopItemData* Item, TArray<UEMRInventoryItem*>& OutIngredients, const TArray<const UEMRShopItemData*>& IngredientsToIgnore);
	UEMRInventoryItem* TryGetItemForShopItem(const UEMRShopItemData* ShopItem) const;

	void TryActivateItemInSlot(int32 SlotNumber);

protected:
	virtual void BeginPlay() override;

private:
	void ItemAbilityCommitted(UGameplayAbility* CommittedAbility);

	
	UFUNCTION(Server, Reliable)
	void Server_PurchaseItem(const UEMRShopItemData* ItemToPurchase);

	UFUNCTION(Server, Reliable)
	void Server_SellItem(FInventoryItemHandle ItemToSellHandle);
	
	UFUNCTION(Server, Reliable)
	void Server_ActivateItem(FInventoryItemHandle ItemHandle);

	void GrantItem(const UEMRShopItemData* ItemToGrant);
	void ConsumeItem(UEMRInventoryItem* ItemToConsume);
	void RemoveItem(UEMRInventoryItem* ItemToRemove);
	bool TryItemCombination(const UEMRShopItemData* ItemToCheck);

	float GetOwnerGoldAmount();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Inventory")
	int32 InventoryCapacity = 6;
	
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> OwnerASC;

	UPROPERTY()
	TMap<FInventoryItemHandle, UEMRInventoryItem*> InventoryMap;

	UFUNCTION()
	void OnRep_Inventory();
	
	UPROPERTY(ReplicatedUsing = OnRep_Inventory)
	TArray<FInventoryEntry> Inventory;
};
