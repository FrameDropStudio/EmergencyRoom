

#include "EMRShopItemSlotWidget.h"

#include "Components/Button.h"
#include "Components/ListView.h"
#include "Components/SpinBox.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Framework/EMRAssetManager.h"


void UEMRShopItemSlotWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	InitWithShopItem(Cast<UEMRShopItemData>(ListItemObject));
}


TObjectPtr<UEMRShopItemData> UEMRShopItemSlotWidget::GetShopItem() const
{
	if (!ShopItem) return nullptr;
	
	return ShopItem;
}


void UEMRShopItemSlotWidget::OnAddToCartClicked()
{
	if (!ShopItem) { return; }

	const int32 Quantity = GetQuantity();
	if (Quantity <= 0) { return; }

	// Broadcast to ShopWidget
	OnItemAddedToCart.Broadcast(ShopItem, Quantity);

	UE_LOG(LogTemp, Log, TEXT("Added %s x%d to cart"), *ShopItem->GetItemName().ToString(), Quantity);
}


int32 UEMRShopItemSlotWidget::GetQuantity() const
{
	return SpinBox_Quantity ? FMath::Max(1, static_cast<int32>(SpinBox_Quantity->GetValue())) : 1;
}


void UEMRShopItemSlotWidget::InitWithShopItem(UEMRShopItemData* InShopItem)
{
	ShopItem = InShopItem;
	if (!ShopItem) { return; }
	
	SetItemIconTexture(ShopItem->GetItemIcon());
	SetupItemTooltipWidget(ShopItem);

	if (Button_AddToCart && !Button_AddToCart->OnClicked.IsBound())
	{
		Button_AddToCart->OnClicked.AddDynamic(this, &ThisClass::OnAddToCartClicked);
	}

	if (SpinBox_Quantity)
	{
		SpinBox_Quantity->SetMinValue(1);
		SpinBox_Quantity->SetMaxValue(99);
		SpinBox_Quantity->SetValue(1);
	}
}


void UEMRShopItemSlotWidget::LeftButtonClicked()
{
	Super::LeftButtonClicked();

	OnItemSelected.Broadcast(this);
}



void UEMRShopItemSlotWidget::RightButtonClicked()
{
	Super::RightButtonClicked();
}
