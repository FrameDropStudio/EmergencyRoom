
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "UI/EMRItemWidget.h"
#include "EMRShopItemSlotWidget.generated.h"


class UButton;
class USpinBox;
class UListView;
class UEMRShopItemSlotWidget;
class UEMRItemData;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnShopItemSelected, const UEMRShopItemSlotWidget*);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnItemAddedToCart, const UEMRItemData*, int32);


UCLASS()
class LOD_API UEMRShopItemSlotWidget : public UEMRItemWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
	TObjectPtr<UEMRItemData> GetShopItem() const;
	
	FOnShopItemSelected OnItemSelected;
	FOnItemAddedToCart OnItemAddedToCart;
	
private:
	UFUNCTION()
	void OnAddToCartClicked();

	int32 GetQuantity() const;
	
	void InitWithShopItem(UEMRItemData* InShopItem);

	virtual void LeftButtonClicked() override;
	virtual void RightButtonClicked() override;
	
	UPROPERTY()
	TObjectPtr<UEMRItemData> ShopItem;

	UPROPERTY(meta = (BindWidget))
	USpinBox* SpinBox_Quantity;

	UPROPERTY(meta = (BindWidget))
	UButton* Button_AddToCart;
};

