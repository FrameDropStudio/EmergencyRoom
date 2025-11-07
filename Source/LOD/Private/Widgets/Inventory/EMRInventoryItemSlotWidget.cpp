

#include "EMRInventoryItemSlotWidget.h"

#include "EMRInventoryItemDragDropOp.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Inventory/EMRInventoryItem.h"
#include "Widgets/EMRItemTooltipWidget.h"


void UEMRInventoryItemSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	EmptySlot();
}


void UEMRInventoryItemSlotWidget::LeftButtonClicked()
{
	Super::LeftButtonClicked();

	if (!IsSlotEmpty())
	{
		OnLeftButtonClicked.Broadcast(GetInventoryItemHandle());
	}
}

void UEMRInventoryItemSlotWidget::RightButtonClicked()
{
	Super::RightButtonClicked();

	if (!IsSlotEmpty())
	{
		OnRightButtonClicked.Broadcast(GetInventoryItemHandle());
	}
}


void UEMRInventoryItemSlotWidget::UpdateInventoryItem(const UEMRInventoryItem* NewItem)
{
	UnbindCanCastGrantedAbilityDelegate();
	
	InventoryItem = const_cast<UEMRInventoryItem*>(NewItem);

	if (!InventoryItem || !InventoryItem->IsValid() || InventoryItem->GetItemStackCount() <= 0)
	{
		EmptySlot();
		return;
	}

	const UEMRShopItemData* NewInventoryItem = InventoryItem->GetShopItem();

	SetItemIconTexture(NewInventoryItem->GetItemIcon());
	UEMRItemTooltipWidget* ItemToolTip = SetupItemTooltipWidget(NewInventoryItem);

	if (ItemToolTip)
	{
		ItemToolTip->SetPrice(NewInventoryItem->GetItemSellPrice());
	}

	
	if (NewInventoryItem->IsItemStackable())
	{
		Text_StackCount->SetVisibility(ESlateVisibility::Visible);
		UpdateStackCount();
	}
	else
	{
		Text_StackCount->SetVisibility(ESlateVisibility::Hidden);
	}

	ClearCooldown();

	if (InventoryItem->IsGrantingAnyAbility())
	{
		UpdateCanCastDisplay(InventoryItem->CanCastGrantedAbility());
		
		const float GrantedAbilityCooldownRemaining = InventoryItem->GetGrantedAbilityCooldownTimeRemaining();
		const float GrantedAbilityCooldownDuration = InventoryItem->GetGrantedAbilityCooldownDuration();

		Text_CooldownDuration->SetVisibility(GrantedAbilityCooldownDuration == 0.f ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
		Text_CooldownDuration->SetText(FText::AsNumber(GrantedAbilityCooldownDuration));
		
		if (GrantedAbilityCooldownRemaining > 0.f)
		{
			StartCooldown(GrantedAbilityCooldownRemaining, GrantedAbilityCooldownDuration);
		}
		
		const float GrantedAbilityCost = InventoryItem->GetGrantedAbilityCost();
		Text_ManaCost->SetVisibility(GrantedAbilityCost == 0.f ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
		Text_ManaCost->SetText(FText::AsNumber(GrantedAbilityCost));
		BindCanCastGrantedAbilityDelegate();
	}
	else
	{
		UpdateCanCastDisplay(true);
		
		Text_CooldownDuration->SetVisibility(ESlateVisibility::Hidden);
		Text_ManaCost->SetVisibility(ESlateVisibility::Hidden);
		Text_CooldownCounter->SetVisibility(ESlateVisibility::Hidden);
	}
}


bool UEMRInventoryItemSlotWidget::IsSlotEmpty() const
{
	return !InventoryItem || !InventoryItem->IsValid();
}


void UEMRInventoryItemSlotWidget::EmptySlot()
{
	ClearCooldown();
	UnbindCanCastGrantedAbilityDelegate();
	
	InventoryItem = nullptr;
	SetItemIconTexture(EmptyTexture);

	Text_StackCount->SetVisibility(ESlateVisibility::Hidden);
	Text_CooldownCounter->SetVisibility(ESlateVisibility::Hidden);
	Text_CooldownDuration->SetVisibility(ESlateVisibility::Hidden);
	Text_ManaCost->SetVisibility(ESlateVisibility::Hidden);
}


void UEMRInventoryItemSlotWidget::SetSlotNumber(const int32 NewSlotNumber)
{
	SlotNumber = NewSlotNumber;
}


UTexture2D* UEMRInventoryItemSlotWidget::GetIconTexture() const
{
	if (InventoryItem && InventoryItem->GetShopItem())
	{
		return InventoryItem->GetShopItem()->GetItemIcon();
	}

	return nullptr;
}


void UEMRInventoryItemSlotWidget::UpdateStackCount()
{
	if (InventoryItem)
	{
		Text_StackCount->SetText(FText::AsNumber(InventoryItem->GetItemStackCount()));
	}
}


FInventoryItemHandle UEMRInventoryItemSlotWidget::GetInventoryItemHandle() const
{
	if (!IsSlotEmpty())
	{
		return InventoryItem->GetInventoryItemHandle();	
	}

	return FInventoryItemHandle::GetInvalidHandle();
}


void UEMRInventoryItemSlotWidget::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	Super::NativeOnDragDetected(InGeometry, InMouseEvent, OutOperation);

	if (!IsSlotEmpty() && DragDropOperationClass)
	{
		UEMRInventoryItemDragDropOp* DragDropOp = NewObject<UEMRInventoryItemDragDropOp>(this, DragDropOperationClass);
		if (DragDropOp)
		{
			DragDropOp->SetDraggedItem(this);
			OutOperation = DragDropOp;
		}
	}
}


bool UEMRInventoryItemSlotWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	UEMRInventoryItemSlotWidget* OtherWidget = Cast<UEMRInventoryItemSlotWidget>(InOperation->Payload);
	if (OtherWidget && !OtherWidget->IsSlotEmpty())
	{
		OnInventoryItemDropped.Broadcast(this, OtherWidget);
		return true;
	}

	return Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);
}


void UEMRInventoryItemSlotWidget::SetItemIconTexture(UTexture2D* ItemIconTexture)
{
	if (GetItemIcon())
	{
		GetItemIcon()->GetDynamicMaterial()->SetTextureParameterValue(IconMaterialParamName, ItemIconTexture);
		return;
	}

	Super::SetItemIconTexture(ItemIconTexture);
}


void UEMRInventoryItemSlotWidget::UpdateCanCastDisplay(const bool bCanCast)
{
	GetItemIcon()->GetDynamicMaterial()->SetScalarParameterValue(CanCastAbilityParamName, bCanCast ? 1.f : 0.f);
}


void UEMRInventoryItemSlotWidget::BindCanCastGrantedAbilityDelegate()
{
	if (InventoryItem)
	{
		InventoryItem->OnGrantedAbilityCanCastUpdated.AddUObject(this, &ThisClass::UpdateCanCastDisplay);
	}
}


void UEMRInventoryItemSlotWidget::UnbindCanCastGrantedAbilityDelegate()
{
	if (InventoryItem)
	{
		InventoryItem->OnGrantedAbilityCanCastUpdated.RemoveAll(this);
	}
}


void UEMRInventoryItemSlotWidget::StartCooldown(float CooldownTimeRemaining, float CooldownDuration)
{
	UE_LOG(LogTemp, Warning, TEXT("Starting Cooldown"))

	if (!GetWorld()) { return; }
	
	Text_CooldownDuration->SetText(FText::AsNumber(CooldownDuration));
	CachedCooldownDuration = CooldownDuration;
	CachedCooldownTimeRemaining = CooldownTimeRemaining;
	
	Text_CooldownCounter->SetVisibility(ESlateVisibility::Visible);
	
	GetWorld()->GetTimerManager().ClearTimer(CooldownDurationTimerHandle);
	GetWorld()->GetTimerManager().SetTimer(CooldownDurationTimerHandle, this, &ThisClass::CooldownFinished, CooldownTimeRemaining, false);

	GetWorld()->GetTimerManager().ClearTimer(CooldownUpdateTimerHandle);
	GetWorld()->GetTimerManager().SetTimer(CooldownUpdateTimerHandle, this, &UEMRInventoryItemSlotWidget::UpdateCooldown, CooldownUpdateFrequency, true, 0.f);


}


void UEMRInventoryItemSlotWidget::CooldownFinished()
{
	if (!GetWorld()) { return; }

	if (GetItemIcon())
	{
		GetItemIcon()->GetDynamicMaterial()->SetScalarParameterValue(CooldownPercentParamName, 0.f);
		GetItemIcon()->GetDynamicMaterial()->SetScalarParameterValue(CanCastAbilityParamName, 1.f);
	}
	
	CachedCooldownDuration = 0.f;
	CachedCooldownTimeRemaining = 0.f;
	GetWorld()->GetTimerManager().ClearTimer(CooldownUpdateTimerHandle);
	GetWorld()->GetTimerManager().ClearTimer(CooldownDurationTimerHandle);
	Text_CooldownCounter->SetVisibility(ESlateVisibility::Hidden);
}


void UEMRInventoryItemSlotWidget::UpdateCooldown()
{
	CachedCooldownTimeRemaining -= CooldownUpdateFrequency;

	const FNumberFormattingOptions* FormattingOptions = bIsCooldownTwoDigit ? &TwoDigitNumberFormattingOptions : &WholeNumberFormattingOptions;
	
	Text_CooldownCounter->SetText(FText::AsNumber(CachedCooldownTimeRemaining, FormattingOptions));

	const float CooldownPercent = CachedCooldownTimeRemaining / CachedCooldownDuration;
	GetItemIcon()->GetDynamicMaterial()->SetScalarParameterValue(CooldownPercentParamName, CooldownPercent);
}


void UEMRInventoryItemSlotWidget::ClearCooldown()
{
	CooldownFinished();
}
