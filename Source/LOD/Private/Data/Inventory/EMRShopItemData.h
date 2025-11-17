
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "EMRShopItemData.generated.h"

class UEMRShopItemData;
class UStaticMesh;
class UGameplayAbility;
class UGameplayEffect;
class AActor;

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


UENUM(BlueprintType)
enum class EShopItemCategory : uint8
{
	PhysicalCare,       // Bandage, Suture, Cast, Splint, Sling
	InjectableMeds,     // IV : Thrombolysis, Antibiotic, Insulin, Adrenaline
	OralMeds,           // Pills : Analgesic, Aspirin, Corticosteroid
	LifeSupport,        // Oxygen, Hydration, Observation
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
        int32 GetItemPrice() const { return ItemPrice; }
        TSubclassOf<UGameplayAbility> GetGrantedAbility() const { return ItemAbilityGranted; }
        UGameplayAbility* GetGrantedAbilityCDO() const;
        TSubclassOf<AActor> GetWorldItemClass() const { return WorldItemClass; }
        UStaticMesh* GetWorldItemMesh() const;
	
private:
	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	TSoftObjectPtr<UTexture2D> ItemIcon = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	FText ItemName = FText();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	FText ItemDescription = FText();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem", meta = (InlineEditConditionToggle))
	bool bItemConsumable = false;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
	int32 ItemPrice = 0.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem", meta = (EditCondition = "bItemConsumable"))
	TSubclassOf<UGameplayEffect> ItemConsumedEffect = nullptr;
	
	
        UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
        TSubclassOf<UGameplayAbility> ItemAbilityGranted = nullptr;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
        TSubclassOf<AActor> WorldItemClass = nullptr;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem")
        TSoftObjectPtr<UStaticMesh> WorldItemMesh = nullptr;
};
