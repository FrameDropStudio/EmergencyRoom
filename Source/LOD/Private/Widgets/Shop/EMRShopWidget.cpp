

#include "EMRShopWidget.h"

#include "EMRShopItemSlotWidget.h"
#include "Components/TileView.h"
#include "Framework/EMRAssetManager.h"
#include "Inventory/EMRInventoryComponent.h"
#include "Widgets/EMRTreeWidget.h"

void UEMRShopWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	SetIsFocusable(true);
	LoadShopItems();
	
	// This is called whenever the TileView creates a visual row widget for an item.
	TileView_ShopItemList->OnEntryWidgetGenerated().AddUObject(this, &UEMRShopWidget::OnShopItemWidgetGenerated);

	if (GetOwningPlayerPawn())
	{
		OwnerInventoryComponent = GetOwningPlayerPawn()->GetComponentByClass<UEMRInventoryComponent>();
	}
}



void UEMRShopWidget::LoadShopItems()
{
	UEMRAssetManager::Get().LoadShopItems(FStreamableDelegate::CreateUObject(this, &UEMRShopWidget::OnShopItemsLoadFinished));
}



void UEMRShopWidget::OnShopItemsLoadFinished()
{
	TArray<const UEMRShopItemData*> LoadedShopItems;
	UEMRAssetManager::Get().CollectLoadedShopItems(LoadedShopItems);

	for (const UEMRShopItemData* ShopItem : LoadedShopItems)
	{
		// Populate the TileView with the loaded items.
		if (TileView_ShopItemList)
		{
			TileView_ShopItemList->AddItem(const_cast<UEMRShopItemData*>(ShopItem));	
		}
	}
}



void UEMRShopWidget::OnShopItemWidgetGenerated(UUserWidget& NewWidget)
{
	UEMRShopItemSlotWidget* ShopItemWidget = Cast<UEMRShopItemSlotWidget>(&NewWidget);
	if (ShopItemWidget)
	{
		ShopItemsMap.Add(ShopItemWidget->GetShopItem(), ShopItemWidget);
		ShopItemWidget->OnItemSelected.AddUObject(this, &ThisClass::ShowItemCombination);
		
		if (OwnerInventoryComponent)
		{
			ShopItemWidget->OnItemPurchasedIssued.AddUObject(OwnerInventoryComponent, &UEMRInventoryComponent::TryPurchaseItem);
		}
	}
}


void UEMRShopWidget::ShowItemCombination(const UEMRShopItemSlotWidget* SelectedItemWidget)
{
	if (!Widget_CombinationTree) { return; }

	Widget_CombinationTree->DrawTreeFromNode(SelectedItemWidget);
}