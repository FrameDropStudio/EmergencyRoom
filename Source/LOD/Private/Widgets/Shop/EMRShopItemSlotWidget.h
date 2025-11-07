
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Interfaces/EMRTreeNodeInterface.h"
#include "Widgets/EMRItemWidget.h"
#include "EMRShopItemSlotWidget.generated.h"


class UListView;
class UEMRShopItemSlotWidget;
class UEMRShopItemData;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemPurchasedIssued, const UEMRShopItemData*)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnItemSelected, const UEMRShopItemSlotWidget*)

UCLASS()
class LOD_API UEMRShopItemSlotWidget : public UEMRItemWidget, public IUserObjectListEntry, public IEMRTreeNodeInterface
{
	GENERATED_BODY()

public:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

	// IEMRTreeNodeInterface
	virtual UUserWidget* CreateTreeNodeWidget() const override;
	virtual TArray<const IEMRTreeNodeInterface*> GetParentNodes() const override;
	virtual TArray<const IEMRTreeNodeInterface*> GetChildNodes() const override;
	virtual UObject* GetNodeObject() const override;

	
	TObjectPtr<UEMRShopItemData> GetShopItem() const;
	
	FOnItemPurchasedIssued OnItemPurchasedIssued;
	FOnItemSelected OnItemSelected;
	
private:
	void CopyFromSource(const UEMRShopItemSlotWidget* SourceWidget);
	void InitWithShopItem(UEMRShopItemData* InShopItem);
	TArray<const IEMRTreeNodeInterface*> ConvertItemsToInterfaces(const TArray<const UEMRShopItemData*>& Items) const;
	
	virtual void LeftButtonClicked() override;
	virtual void RightButtonClicked() override;
	
	UPROPERTY()
	TObjectPtr<UEMRShopItemData> ShopItem;

	UPROPERTY()
	TObjectPtr<UListView> ParentNodeListView;
};

