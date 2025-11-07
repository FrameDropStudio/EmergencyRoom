
#pragma once

#include "CoreMinimal.h"
#include "EMRShopItemSlotWidget.h"
#include "Blueprint/UserWidget.h"
#include "EMRShopWidget.generated.h"


class UEMRTreeWidget;
class UEMRInventoryComponent;
class UEMRShopItemSlotWidget;
class UEMRShopItemData;
class UTileView;

UCLASS()
class LOD_API UEMRShopWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	
private:
	void LoadShopItems();
	void ShowItemCombination(const UEMRShopItemSlotWidget* SelectedItemWidget);
	void OnShopItemsLoadFinished();
	void OnShopItemWidgetGenerated(UUserWidget& NewWidget);
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTileView> TileView_ShopItemList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRTreeWidget> Widget_CombinationTree;

	UPROPERTY()
	TMap<TObjectPtr<UEMRShopItemData>, TObjectPtr<UEMRShopItemSlotWidget>> ShopItemsMap;

	UPROPERTY()
	TObjectPtr<UEMRInventoryComponent> OwnerInventoryComponent;
};
