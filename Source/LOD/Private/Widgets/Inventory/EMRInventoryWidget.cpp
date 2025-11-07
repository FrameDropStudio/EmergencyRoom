

#include "EMRInventoryWidget.h"

#include "EMRInventoryContextMenuWidget.h"
#include "EMRInventoryItemSlotWidget.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Inventory/EMRInventoryComponent.h"

void UEMRInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	const APawn* OwnerPawn = GetOwningPlayerPawn();
	if (OwnerPawn)
	{
		InventoryComponent = OwnerPawn->GetComponentByClass<UEMRInventoryComponent>();
		if (InventoryComponent)
		{
			InventoryComponent->OnItemAdded.AddUObject(this, &ThisClass::ItemAdded);
			InventoryComponent->OnItemRemoved.AddUObject(this, &ThisClass::ItemRemoved);
			InventoryComponent->OnItemStackCountChanged.AddUObject(this, &ThisClass::ItemStackCountChanged);
			InventoryComponent->OnItemAbilityCommitted.AddUObject(this, &ThisClass::ItemAbilityCommitted);
			
			const int32 Capacity = InventoryComponent->GetCapacity();

			WrapBox_ItemList->ClearChildren();
			for (int32 WidgetSlotNumber = 0; WidgetSlotNumber < Capacity; ++WidgetSlotNumber)
			{
				UEMRInventoryItemSlotWidget* NewEmptyWidget = CreateWidget<UEMRInventoryItemSlotWidget>(GetOwningPlayer(), InventoryItemWidgetClass);
				if (NewEmptyWidget)
				{
					NewEmptyWidget->SetSlotNumber(WidgetSlotNumber);
					
					UWrapBoxSlot* NewItemSlot = WrapBox_ItemList->AddChildToWrapBox(NewEmptyWidget);
					NewItemSlot->SetPadding(FMargin(2.f));
					InventoryItemWidgets.Add(NewEmptyWidget);

					NewEmptyWidget->OnInventoryItemDropped.AddUObject(this, &ThisClass::HandleItemDragDrop);
					NewEmptyWidget->OnLeftButtonClicked.AddUObject(InventoryComponent, &UEMRInventoryComponent::TryActivateItem);
					NewEmptyWidget->OnRightButtonClicked.AddUObject(this, &ThisClass::ToggleContextMenu);
				}
			}

			SpawnContextMenu();
		}
	}
}


void UEMRInventoryWidget::NativeOnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent)
{
	Super::NativeOnFocusChanging(PreviousFocusPath, NewWidgetPath, InFocusEvent);

	if (!NewWidgetPath.ContainsWidget(ContextMenuWidget->GetCachedWidget().Get()))
	{
		ClearContextMenu();
	}
}


void UEMRInventoryWidget::ItemAdded(const UEMRInventoryItem* InventoryItem)
{
	if (!InventoryItem) { return; }

	UEMRInventoryItemSlotWidget* NextAvailableSlot = GetNextAvailableSlot();
	if (NextAvailableSlot)
	{
		NextAvailableSlot->UpdateInventoryItem(InventoryItem);
		PopulatedItemEntryWidgets.Add(InventoryItem->GetInventoryItemHandle(), NextAvailableSlot);

		if (InventoryComponent)
		{
			InventoryComponent->ItemSlotChanged(InventoryItem->GetInventoryItemHandle(), NextAvailableSlot->GetSlotNumber());
		}
	}
}


void UEMRInventoryWidget::ItemRemoved(const FInventoryItemHandle& ItemHandle)
{
	UEMRInventoryItemSlotWidget** FoundWidget = PopulatedItemEntryWidgets.Find(ItemHandle);
	if (FoundWidget && *FoundWidget)
	{
		(*FoundWidget)->EmptySlot();
		PopulatedItemEntryWidgets.Remove(ItemHandle);
	}
}


void UEMRInventoryWidget::ItemStackCountChanged(const FInventoryItemHandle& InventoryItemHandle, int32 NewStackCount)
{
	UEMRInventoryItemSlotWidget** FoundWidget = PopulatedItemEntryWidgets.Find(InventoryItemHandle);
	if (FoundWidget)
	{
		(*FoundWidget)->UpdateStackCount();
	}
}


void UEMRInventoryWidget::ItemAbilityCommitted(const FInventoryItemHandle& InventoryItemHandle, float CooldownTimeRemaining, float CooldownDuration)
{
	UEMRInventoryItemSlotWidget** FoundWidget = PopulatedItemEntryWidgets.Find(InventoryItemHandle);
	if (FoundWidget && *FoundWidget)
	{
		(*FoundWidget)->StartCooldown(CooldownTimeRemaining, CooldownDuration);
	}
}


UEMRInventoryItemSlotWidget* UEMRInventoryWidget::GetNextAvailableSlot() const
{
	for (UEMRInventoryItemSlotWidget* Widget : InventoryItemWidgets)
	{
		if (Widget->IsSlotEmpty())
		{
			return Widget;
		}
	}

	return nullptr;
}


void UEMRInventoryWidget::HandleItemDragDrop(UEMRInventoryItemSlotWidget* DestinationWidget, UEMRInventoryItemSlotWidget* SourceWidget)
{
	const UEMRInventoryItem* SourceItem = SourceWidget->GetInventoryItem();
	const UEMRInventoryItem* DestinationItem = DestinationWidget->GetInventoryItem();

	DestinationWidget->UpdateInventoryItem(SourceItem);
	SourceWidget->UpdateInventoryItem(DestinationItem);

	PopulatedItemEntryWidgets[DestinationWidget->GetInventoryItemHandle()] = DestinationWidget;

	if (InventoryComponent)
	{
		InventoryComponent->ItemSlotChanged(DestinationWidget->GetInventoryItemHandle(), DestinationWidget->GetSlotNumber());
	}

	if (!SourceWidget->IsSlotEmpty())
	{
		PopulatedItemEntryWidgets[SourceWidget->GetInventoryItemHandle()] = SourceWidget;
		
		if (InventoryComponent)
		{
			InventoryComponent->ItemSlotChanged(SourceWidget->GetInventoryItemHandle(), SourceWidget->GetSlotNumber());
		}
	}
}


void UEMRInventoryWidget::SpawnContextMenu()
{
	if (!ContextMenuWidgetClass)  { return; }
	
	ContextMenuWidget = CreateWidget<UEMRInventoryContextMenuWidget>(this, ContextMenuWidgetClass);
	if (!ContextMenuWidget) { return; }

	ContextMenuWidget->GetUseButtonClickedEvent().AddDynamic(this, &ThisClass::UseFocusedItem);
	ContextMenuWidget->GetSellButtonClickedEvent().AddDynamic(this, &ThisClass::SellFocusedItem);
	ContextMenuWidget->AddToViewport(1);
	SetContextMenuVisible(false);
}


void UEMRInventoryWidget::UseFocusedItem()
{
	InventoryComponent->TryActivateItem(CurrentFocusedItemHandle);
	SetContextMenuVisible(false);
}


void UEMRInventoryWidget::SellFocusedItem()
{
	InventoryComponent->TrySellingItem(CurrentFocusedItemHandle);
	SetContextMenuVisible(false);
}


void UEMRInventoryWidget::SetContextMenuVisible(const bool bIsContextMenuVisible)
{
	if (!ContextMenuWidget) { return; }

	if (bIsContextMenuVisible)
	{
		ContextMenuWidget->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		ContextMenuWidget->SetVisibility(ESlateVisibility::Hidden);
	}
}


void UEMRInventoryWidget::ToggleContextMenu(const FInventoryItemHandle& ItemHandle)
{
	if (CurrentFocusedItemHandle == ItemHandle)
	{
		// When ContextMenu is already open
		ClearContextMenu();
		return;
	}
	
	CurrentFocusedItemHandle = ItemHandle;
	UEMRInventoryItemSlotWidget** ItemSlotWidgetPtr = PopulatedItemEntryWidgets.Find(ItemHandle);
	if (!ItemSlotWidgetPtr) { return; }

	UEMRInventoryItemSlotWidget* ItemSlotWidget = *ItemSlotWidgetPtr;
	if (!ItemSlotWidget) { return; }

	SetContextMenuVisible(true);
	
	const FVector2D ItemWidgetAbsPosition = ItemSlotWidget->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2D{1.f, 0.5f});
	FVector2D ItemWidgetPixelPosition = FVector2D::ZeroVector;
	FVector2D ItemWidgetViewportPosition = FVector2D::ZeroVector;

	// Convert ScreenPosition to Pixel/Viewport positions
	USlateBlueprintLibrary::AbsoluteToViewport(this, ItemWidgetAbsPosition, ItemWidgetPixelPosition, ItemWidgetViewportPosition);

	
	// Make sure the Context Menu doesn't go over the bottom screen
	const APlayerController* OwningPlayerController = GetOwningPlayer();
	if (OwningPlayerController)
	{
		int32 ViewportSizeX = 0;
		int32 ViewportSizeY = 0;
		OwningPlayerController->GetViewportSize(ViewportSizeX, ViewportSizeY);

		const float ViewportScale = UWidgetLayoutLibrary::GetViewportScale(this);
		
		const int32 OvershootInY = ItemWidgetPixelPosition.Y + ContextMenuWidget->GetDesiredSize().Y * ViewportScale - ViewportSizeY;
		if (OvershootInY > 0)
		{
			ItemWidgetPixelPosition.Y -= OvershootInY;
		}
	}
	
	ContextMenuWidget->SetPositionInViewport(ItemWidgetPixelPosition);
}


void UEMRInventoryWidget::ClearContextMenu()
{
	if (ContextMenuWidget)
	{
		ContextMenuWidget->SetVisibility(ESlateVisibility::Hidden);
	}

	CurrentFocusedItemHandle = FInventoryItemHandle::GetInvalidHandle();
}
