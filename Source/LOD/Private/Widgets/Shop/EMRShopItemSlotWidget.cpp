

#include "EMRShopItemSlotWidget.h"

#include "Components/ListView.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Framework/EMRAssetManager.h"


void UEMRShopItemSlotWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	InitWithShopItem(Cast<UEMRShopItemData>(ListItemObject));

	ParentNodeListView = Cast<UListView>(IUserListEntry::GetOwningListView());
}


UUserWidget* UEMRShopItemSlotWidget::CreateTreeNodeWidget() const
{
	UEMRShopItemSlotWidget* Copy = CreateWidget<UEMRShopItemSlotWidget>(GetOwningPlayer(), GetClass(), NAME_None);
	Copy->CopyFromSource(this);
	return Copy;
}


TArray<const IEMRTreeNodeInterface*> UEMRShopItemSlotWidget::GetParentNodes() const
{
	if (!ShopItem)
	{
		return TArray<const IEMRTreeNodeInterface*>();
	}
	
	const FItemCollection* ParentItemsCollection = UEMRAssetManager::Get().GetCombinationForItem(ShopItem);
	if (!ParentItemsCollection)
	{
		return TArray<const IEMRTreeNodeInterface*>();
	}

	return ConvertItemsToInterfaces(ParentItemsCollection->GetItems());
}


TArray<const IEMRTreeNodeInterface*> UEMRShopItemSlotWidget::ConvertItemsToInterfaces(const TArray<const UEMRShopItemData*>& Items) const
{
	TArray<const IEMRTreeNodeInterface*> ReturnInterfaces;
	if (!ParentNodeListView) { return ReturnInterfaces; }

	 for (const UEMRShopItemData* Item : Items)
	 {
	 	const UEMRShopItemSlotWidget* ItemSlotWidget = Cast<UEMRShopItemSlotWidget>(ParentNodeListView->GetEntryWidgetFromItem(Item));
	 	if (ItemSlotWidget)
	 	{
	 		ReturnInterfaces.Add(ItemSlotWidget);
	 	}
	 }

	return ReturnInterfaces;
}


TArray<const IEMRTreeNodeInterface*> UEMRShopItemSlotWidget::GetChildNodes() const
{
	if (!ShopItem)
	{
		return TArray<const IEMRTreeNodeInterface*>();
	}
	
	const FItemCollection* IngredientItemsCollection = UEMRAssetManager::Get().GetIngredientForItem(ShopItem);
	if (!IngredientItemsCollection)
	{
		return TArray<const IEMRTreeNodeInterface*>();
	}

	return ConvertItemsToInterfaces(IngredientItemsCollection->GetItems());
}


UObject* UEMRShopItemSlotWidget::GetNodeObject() const
{
	if (!ShopItem) return nullptr;
	
	return ShopItem;
}


TObjectPtr<UEMRShopItemData> UEMRShopItemSlotWidget::GetShopItem() const
{
	if (!ShopItem) return nullptr;
	
	return ShopItem;
}


void UEMRShopItemSlotWidget::CopyFromSource(const UEMRShopItemSlotWidget* SourceWidget)
{
	OnItemPurchasedIssued = SourceWidget->OnItemPurchasedIssued;
	OnItemSelected = SourceWidget->OnItemSelected;
	InitWithShopItem(SourceWidget->GetShopItem());
	ParentNodeListView = SourceWidget->ParentNodeListView;
}


void UEMRShopItemSlotWidget::InitWithShopItem(UEMRShopItemData* InShopItem)
{
	ShopItem = InShopItem;
	if (!ShopItem) { return; }
	
	SetItemIconTexture(ShopItem->GetItemIcon());

	SetupItemTooltipWidget(ShopItem);
}


void UEMRShopItemSlotWidget::LeftButtonClicked()
{
	Super::LeftButtonClicked();

	OnItemSelected.Broadcast(this);
}



void UEMRShopItemSlotWidget::RightButtonClicked()
{
	Super::RightButtonClicked();

	OnItemPurchasedIssued.Broadcast(GetShopItem());
}
