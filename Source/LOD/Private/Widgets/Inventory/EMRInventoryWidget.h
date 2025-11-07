
#pragma once

#include "CoreMinimal.h"
#include "EMRInventoryItemSlotWidget.h"
#include "Blueprint/UserWidget.h"
#include "Inventory/EMRInventoryItem.h"
#include "EMRInventoryWidget.generated.h"


class UEMRInventoryContextMenuWidget;
class UEMRInventoryComponent;
class UEMRInventoryItemSlotWidget;
class UWrapBox;
class UEMRInventoryItem;
class UTextBlock;

UCLASS()
class LOD_API UEMRInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeOnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override;
	
private:
	void ItemAdded(const UEMRInventoryItem* InventoryItem);
	void ItemRemoved(const FInventoryItemHandle& ItemHandle);
	void ItemStackCountChanged(const FInventoryItemHandle& InventoryItemHandle, int32 NewStackCount);
	void ItemAbilityCommitted(const FInventoryItemHandle& InventoryItemHandle, float CooldownTimeRemaining, float CooldownDuration);
	
	UEMRInventoryItemSlotWidget* GetNextAvailableSlot() const;
	void HandleItemDragDrop(UEMRInventoryItemSlotWidget* DestinationWidget, UEMRInventoryItemSlotWidget* SourceWidget);

	UFUNCTION()
	void UseFocusedItem();

	UFUNCTION()
	void SellFocusedItem();
	
	void SpawnContextMenu();
	void SetContextMenuVisible(const bool bIsContextMenuVisible);
	void ToggleContextMenu(const FInventoryItemHandle& ItemHandle);
	void ClearContextMenu();

	UPROPERTY()
	FInventoryItemHandle CurrentFocusedItemHandle;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWrapBox> WrapBox_ItemList;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Inventory")
	TSubclassOf<UEMRInventoryItemSlotWidget> InventoryItemWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Inventory")
	TSubclassOf<UEMRInventoryContextMenuWidget> ContextMenuWidgetClass;

	UPROPERTY()
	TObjectPtr<UEMRInventoryContextMenuWidget> ContextMenuWidget;

	UPROPERTY()
	TObjectPtr<UEMRInventoryComponent> InventoryComponent;

	UPROPERTY()
	TArray<UEMRInventoryItemSlotWidget*> InventoryItemWidgets;

	UPROPERTY()
	TMap<FInventoryItemHandle, UEMRInventoryItemSlotWidget*> PopulatedItemEntryWidgets;
	
};
