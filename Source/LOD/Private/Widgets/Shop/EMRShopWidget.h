
#pragma once

#include "CoreMinimal.h"
#include "EMRShopItemSlotWidget.h"
#include "Blueprint/UserWidget.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "EMRShopWidget.generated.h"


class UTextBlock;
class UEMRTreeWidget;
class UEMRInventoryComponent;
class UEMRShopItemSlotWidget;
class UEMRShopItemData;
class UTileView;


USTRUCT(BlueprintType)
struct FShoppingCartEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UEMRShopItemData> Item;

	UPROPERTY()
	int32 Quantity = 1;

	int32 GetTotalPrice() const
	{
		return Item ? Item->GetItemPrice() * Quantity : 0;
	}
};


UCLASS()
class UEMRShoppingCartEntryObject : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FShoppingCartEntry Entry;

	void Init(const FShoppingCartEntry& InEntry)
	{
		Entry = InEntry;
	}
};


UCLASS()
class LOD_API UEMRShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	
private:
	void LoadShopItems();
	void OnShopItemsLoadFinished();
	void OnShopItemWidgetGenerated(UUserWidget& NewWidget);

	void OnItemAddedToCart(const UEMRShopItemData* Item, const int32 Quantity);
	void UpdateCartDisplay();
	int32 GetTotalCartCost() const;

	UFUNCTION()
	void OnCheckoutClicked();

	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTileView> TileView_ShopItemList;
	
	UPROPERTY(meta = (BindWidget))
	UListView* ListView_ShoppingCart;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_TotalCost;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* Text_TeamBudget;

	UPROPERTY(meta = (BindWidget))
	UButton* Button_Checkout;

	UPROPERTY()
	TArray<FShoppingCartEntry> ShoppingCart;
	
	UPROPERTY()
	TMap<TObjectPtr<UEMRShopItemData>, TObjectPtr<UEMRShopItemSlotWidget>> ShopItemsMap;
};
