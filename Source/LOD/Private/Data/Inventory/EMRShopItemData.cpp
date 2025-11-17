

#include "EMRShopItemData.h"

#include "Abilities/GameplayAbility.h"
#include "Engine/StaticMesh.h"


FItemCollection::FItemCollection()
{
	
}



FItemCollection::FItemCollection(const TArray<const UEMRShopItemData*>& InItems)
{
	Items = InItems;
}



void FItemCollection::AddItem(const UEMRShopItemData* NewItem, const bool bAddUnique)
{
	if (bAddUnique && Contains(NewItem)) { return; }

	Items.Add(NewItem);
}



bool FItemCollection::Contains(const UEMRShopItemData* Item) const
{
	return Items.Contains(Item);
}



const TArray<const UEMRShopItemData*>& FItemCollection::GetItems() const
{
	return Items;
}



FPrimaryAssetId UEMRShopItemData::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(GetShopItemAssetType(), GetFName());
}



FPrimaryAssetType UEMRShopItemData::GetShopItemAssetType()
{
	return FPrimaryAssetType("ShopItem");
}



UTexture2D* UEMRShopItemData::GetItemIcon() const
{
        return ItemIcon.LoadSynchronous();
}


UGameplayAbility* UEMRShopItemData::GetGrantedAbilityCDO() const
{
        if (ItemAbilityGranted)
        {
                return Cast<UGameplayAbility>(ItemAbilityGranted->GetDefaultObject());
        }

        return nullptr;
}


UStaticMesh* UEMRShopItemData::GetWorldItemMesh() const
{
        return WorldItemMesh.LoadSynchronous();
}
