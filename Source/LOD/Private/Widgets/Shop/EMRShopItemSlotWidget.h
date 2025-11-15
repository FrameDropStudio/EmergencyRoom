
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Interfaces/EMRTreeNodeInterface.h"
#include "Widgets/EMRItemWidget.h"
#include "EMRShopItemSlotWidget.generated.h"


class UButton;
class USpinBox;
class UListView;
class UEMRShopItemSlotWidget;
class UEMRShopItemData;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemSelected, const UEMRShopItemSlotWidget*)
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnItemAddedToCart, const UEMRShopItemData*, int32)


UCLASS()
class LOD_API UEMRShopItemSlotWidget : public UEMRItemWidget, public IUserObjectListEntry, public IEMRTreeNodeInterface
{
	GENERATED_BODY()

public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	
	TObjectPtr<UEMRShopItemData> GetShopItem() const;
	
	FOnItemSelected OnItemSelected;
	FOnItemAddedToCart OnItemAddedToCart;
	
private:
	UFUNCTION()
	void OnAddToCartClicked();

	int32 GetQuantity() const;
	
	void InitWithShopItem(UEMRShopItemData* InShopItem);

	virtual void LeftButtonClicked() override;
	virtual void RightButtonClicked() override;
	
	UPROPERTY()
	TObjectPtr<UEMRShopItemData> ShopItem;

	UPROPERTY(meta = (BindWidget))
	USpinBox* SpinBox_Quantity;

	UPROPERTY(meta = (BindWidget))
	UButton* Button_AddToCart;
};

