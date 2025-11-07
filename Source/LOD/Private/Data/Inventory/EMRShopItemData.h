
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "EMRShopItemData.generated.h"

class UEMRShopItemData;
class UGameplayAbility;
class UGameplayEffect;

USTRUCT()
struct FItemCollection
{
	GENERATED_BODY()
public:
	FItemCollection();
	FItemCollection(const TArray<const UEMRShopItemData*>& InItem);
	void AddItem(const UEMRShopItemData* NewItem, const bool bAddUnique = false);
	bool Contains(const UEMRShopItemData* Item) const;
	const TArray<const UEMRShopItemData*>& GetItems() const;
	
private:
	UPROPERTY()
	TArray<const UEMRShopItemData*> Items;
};


UCLASS()
class LOD_API UEMRShopItemData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	static FPrimaryAssetType GetShopItemAssetType();

	UTexture2D* GetItemIcon() const;
	FText GetItemName() const { return ItemName; }
	FText GetItemDescription() const { return ItemDescription; }
	bool IsItemConsumable() const { return bItemConsumable; }
	TSubclassOf<UGameplayEffect> GetItemConsumedEffect() const { return ItemConsumedEffect; }
	bool IsItemStackable() const { return bItemStackable; }
	int32 GetItemMaxStackCount() const { return ItemMaxStackCount; }
	int32 GetItemPrice() const { return ItemPrice; }
	int32 GetItemSellPrice() const { return ItemPrice / 2; }
	TSubclassOf<UGameplayEffect> GetEquippedEffect() const { return ItemEquippedEffect; }
	TSubclassOf<UGameplayAbility> GetGrantedAbility() const { return ItemAbilityGranted; }
	const TArray<TSoftObjectPtr<UEMRShopItemData>>& GetIngredientItems() const { return IngredientItems; }
	TMap<FGameplayTag, float> GetItemEquipEffectChangeMap() const { return ItemEquipEffectChangeMap; }
	TMap<FGameplayTag, float> GetItemConsumeEffectChangeMap() const { return ItemConsumeEffectChangeMap; }

	UGameplayAbility* GetGrantedAbilityCDO() const;
	
private:
	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	TSoftObjectPtr<UTexture2D> ItemIcon = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	FText ItemName = FText();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	FText ItemDescription = FText();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem", meta = (InlineEditConditionToggle))
	bool bItemConsumable = false;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem", meta = (EditCondition = "bItemConsumable"))
	TSubclassOf<UGameplayEffect> ItemConsumedEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem", meta = (InlineEditConditionToggle))
	bool bItemStackable = false;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem", meta = (EditCondition = "bItemStackable"))
	int32 ItemMaxStackCount = 0;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	int32 ItemPrice = 0.f;
	
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	TSubclassOf<UGameplayEffect> ItemEquippedEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	TMap<FGameplayTag, float> ItemEquipEffectChangeMap;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	TMap<FGameplayTag, float> ItemConsumeEffectChangeMap;

	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	TSubclassOf<UGameplayAbility> ItemAbilityGranted = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	TArray<TSoftObjectPtr<UEMRShopItemData>> IngredientItems;
};
