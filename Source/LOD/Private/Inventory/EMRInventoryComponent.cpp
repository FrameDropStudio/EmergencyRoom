

#include "EMRInventoryComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Data/EMRAbilitySystemGenerics.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Framework/EMRAssetManager.h"
#include "EMRGameplayTagsDeprecated.h"
#include "GAS/Attributes/MobaAttributeSet_Hero.h"
#include "Interfaces/EMRAbilityInterface.h"
#include "Net/UnrealNetwork.h"


UEMRInventoryComponent::UEMRInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	SetIsReplicated(true);
}


void UEMRInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
	if (OwnerASC)
	{
		OwnerASC->AbilityCommittedCallbacks.AddUObject(this, &ThisClass::ItemAbilityCommitted);	
	}
}


void UEMRInventoryComponent::ItemAbilityCommitted(UGameplayAbility* CommittedAbility)
{
	if (!CommittedAbility) { return; }
	
	float CooldownTimeRemaining = 0.f;
	float CooldownDuration = 0.f;
	CommittedAbility->GetCooldownTimeRemainingAndDuration(CommittedAbility->GetCurrentAbilitySpecHandle(), CommittedAbility->GetCurrentActorInfo(), CooldownTimeRemaining, CooldownDuration);
	
	for (TPair<FInventoryItemHandle, UEMRInventoryItem*>& ItemPair : InventoryMap)
	{
		FInventoryItemHandle ItemHandle = ItemPair.Key;
		UEMRInventoryItem* Item = ItemPair.Value;
		if (!Item) { continue; }

		if (Item->IsGrantingThisAbility(CommittedAbility->GetClass()))
		{
			OnItemAbilityCommitted.Broadcast(ItemHandle, CooldownTimeRemaining, CooldownDuration);
		}
	}
}


void UEMRInventoryComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UEMRInventoryComponent, Inventory, COND_OwnerOnly, REPNOTIFY_Always)
}



void UEMRInventoryComponent::TryPurchaseItem(const UEMRShopItemData* ItemToPurchase)
{
	if (!OwnerASC) { return; }

	Server_PurchaseItem(ItemToPurchase);
}


void UEMRInventoryComponent::TrySellingItem(const FInventoryItemHandle& ItemToSellHandle)
{
	Server_SellItem(ItemToSellHandle);
}


void UEMRInventoryComponent::TryActivateItem(const FInventoryItemHandle& ItemToActivateHandle)
{
	const UEMRInventoryItem* InventoryItem = GetInventoryItemByHandle(ItemToActivateHandle);
	if (!InventoryItem) { return; }

	Server_ActivateItem(ItemToActivateHandle);
}


void UEMRInventoryComponent::Server_ActivateItem_Implementation(FInventoryItemHandle ItemHandle)
{
	UEMRInventoryItem* InventoryItem = GetInventoryItemByHandle(ItemHandle);
	if (!InventoryItem) { return; }

	InventoryItem->TryActivateGrantedAbility();

	const UEMRShopItemData* Item = InventoryItem->GetShopItem();
	if (!Item) { return; }

	if (Item->IsItemConsumable())
	{
		ConsumeItem(InventoryItem);
	}
}


void UEMRInventoryComponent::ConsumeItem(UEMRInventoryItem* ItemToConsume)
{
	if (!GetOwner()->HasAuthority()) { return; }
	
	if (!ItemToConsume) { return; }

	ItemToConsume->ApplyItemConsumeEffect();
	ItemToConsume->ReduceStackCount();

	const int32 NewItemStackCount = ItemToConsume->GetItemStackCount();
	const FInventoryItemHandle ItemHandle = ItemToConsume->GetInventoryItemHandle();
	
	if (NewItemStackCount <= 0)
	{
		RemoveItem(ItemToConsume);
	}
	else
	{
		OnItemStackCountChanged.Broadcast(ItemHandle, NewItemStackCount);
		for (FInventoryEntry& Entry : Inventory)
		{
			if (Entry.Handle == ItemHandle)
			{
				Entry.StackCount = NewItemStackCount;
				break;
			}
		}
	}
}


void UEMRInventoryComponent::RemoveItem(UEMRInventoryItem* ItemToRemove)
{
	if (!GetOwner()->HasAuthority()) { return; }

	const FInventoryItemHandle ItemHandle = ItemToRemove->GetInventoryItemHandle();

	ItemToRemove->RemoveGASModifications();
	OnItemRemoved.Broadcast(ItemHandle);
	InventoryMap.Remove(ItemHandle);

	for (FInventoryEntry& Entry : Inventory)
	{
		if (Entry.Handle == ItemHandle)
		{
			Entry.StackCount = 0;
			break;
		}
	}
}


bool UEMRInventoryComponent::TryItemCombination(const UEMRShopItemData* ItemToCheck)
{
	if (!GetOwner()->HasAuthority()) { return false; }

	const FItemCollection* CombinationItems = UEMRAssetManager::Get().GetCombinationForItem(ItemToCheck);
	if (!CombinationItems) { return false; }

	TArray<const UEMRShopItemData*> IngredientsToIgnore;
	IngredientsToIgnore.Add(ItemToCheck);
	
	for (const UEMRShopItemData* CombinationItem : CombinationItems->GetItems())
	{
		TArray<UEMRInventoryItem*> Ingredients;
		
		if (!FindIngredientsForItem(CombinationItem, Ingredients, IngredientsToIgnore))
		{
			// Player doesn't have all the ingredients for this combination
			continue;
		}

		for (UEMRInventoryItem* Ingredient : Ingredients)
		{
			RemoveItem(Ingredient);
		}

		GrantItem(CombinationItem);
		return true;
	}

	return false;
}


void UEMRInventoryComponent::ItemSlotChanged(const FInventoryItemHandle& Handle, int32 NewSlotNumber)
{
	UEMRInventoryItem* FoundItem = GetInventoryItemByHandle(Handle);
	if (FoundItem)
	{
		FoundItem->SetItemSlotNumber(NewSlotNumber);
	}
}


UEMRInventoryItem* UEMRInventoryComponent::GetInventoryItemByHandle(const FInventoryItemHandle& Handle) const
{
	UEMRInventoryItem* const* FoundItem = InventoryMap.Find(Handle);
	if (FoundItem)
	{
		return *FoundItem;
	}
	
	return nullptr;
}


bool UEMRInventoryComponent::IsInventoryFullFor(const UEMRShopItemData* Item) const
{
	if (!Item) { return false; }

	if (IsAllSlotsOccupied())
	{
		return GetAvailableStackForItem(Item) == nullptr;
	}

	return false;
}


bool UEMRInventoryComponent::IsAllSlotsOccupied() const
{
	return InventoryMap.Num() >= InventoryCapacity;
}


UEMRInventoryItem* UEMRInventoryComponent::GetAvailableStackForItem(const UEMRShopItemData* Item) const
{
	if (!Item || !Item->IsItemStackable()) { return nullptr; }

	for (const TPair<FInventoryItemHandle, UEMRInventoryItem*>& ItemPair : InventoryMap)
	{
		if (ItemPair.Value && ItemPair.Value->IsForItem(Item) && !ItemPair.Value->IsStackFull())
		{
			return ItemPair.Value;
		}
	}

	return nullptr;
}


bool UEMRInventoryComponent::FindIngredientsForItem(const UEMRShopItemData* Item, TArray<UEMRInventoryItem*>& OutIngredients, const TArray<const UEMRShopItemData*>& IngredientsToIgnore)
{
	const FItemCollection* IngredientItems = UEMRAssetManager::Get().GetIngredientForItem(Item);
	if (!IngredientItems) { return false; }

	bool bAllFound = true;
	for (const UEMRShopItemData* Ingredient : IngredientItems->GetItems())
	{
		if (IngredientsToIgnore.Contains(Ingredient))
		{
			continue;
		}
		
		UEMRInventoryItem* FoundItem = TryGetItemForShopItem(Ingredient);
		if (!FoundItem)
		{
			bAllFound = false;
			break;
		}

		OutIngredients.Add(FoundItem);
	}

	return bAllFound;
}


UEMRInventoryItem* UEMRInventoryComponent::TryGetItemForShopItem(const UEMRShopItemData* ShopItem) const
{
	if (!ShopItem) { return nullptr; }

	for (const TPair<FInventoryItemHandle, UEMRInventoryItem*> ItemHandlePair : InventoryMap)
	{
		if (ItemHandlePair.Value && ItemHandlePair.Value->GetShopItem() == ShopItem)
		{
			return ItemHandlePair.Value;
		}
	}

	return nullptr;
}

void UEMRInventoryComponent::TryActivateItemInSlot(int32 SlotNumber)
{
	for (TPair<FInventoryItemHandle, UEMRInventoryItem*> ItemPair : InventoryMap)
	{
		if (ItemPair.Value->GetItemSlot() == SlotNumber)
		{
			UE_LOG(LogTemp, Warning, TEXT("TryActivateItemInSlot, %d"), ItemPair.Value->GetItemSlot())
			Server_ActivateItem(ItemPair.Key);
		}
	}
}


void UEMRInventoryComponent::Server_SellItem_Implementation(FInventoryItemHandle ItemToSellHandle)
{
	UEMRInventoryItem* InventoryItemToSell = GetInventoryItemByHandle(ItemToSellHandle);
	if (!InventoryItemToSell || !InventoryItemToSell->IsValid()) { return; }

	const float SellPrice = InventoryItemToSell->GetShopItem()->GetItemSellPrice();

	const IEMRAbilityInterface* OwnerAbilityInterface = Cast<IEMRAbilityInterface>(OwnerASC);
	if (!OwnerAbilityInterface) { return; }
	
	const UEMRAbilitySystemGenerics* OwnerAbilitySystemGenerics = OwnerAbilityInterface->GetAbilitySystemGenerics();
	if (!OwnerAbilitySystemGenerics) { return; }

	const TSubclassOf<UGameplayEffect> GrantGoldEffectClass = OwnerAbilitySystemGenerics->GetGrantGoldEffect();
	if (!GrantGoldEffectClass) { return; }
	
	const FGameplayEffectSpecHandle GrantGoldEffectSpecHandle = OwnerASC->MakeOutgoingSpec(GrantGoldEffectClass, 1.f, OwnerASC->MakeEffectContext());
	if (!GrantGoldEffectSpecHandle.IsValid()) { return; }
	
	const float GoldAmountToAdd = SellPrice * InventoryItemToSell->GetItemStackCount();
	GrantGoldEffectSpecHandle.Data->SetSetByCallerMagnitude(MobaDataTags::Data_Shop_Item_Cost, GoldAmountToAdd);

	OwnerASC->ApplyGameplayEffectSpecToSelf(*GrantGoldEffectSpecHandle.Data.Get());

	RemoveItem(InventoryItemToSell);
}


void UEMRInventoryComponent::Server_PurchaseItem_Implementation(const UEMRShopItemData* ItemToPurchase)
{
	if (!ItemToPurchase || !OwnerASC) { return; }

	if (GetOwnerGoldAmount() < ItemToPurchase->GetItemPrice())
	{
		UE_LOG(LogTemp, Warning, TEXT("Don't have enough gold"));
		return;
	}

	const IEMRAbilityInterface* OwnerAbilityInterface = Cast<IEMRAbilityInterface>(OwnerASC);
	if (!OwnerAbilityInterface) { return; }
	
	const UEMRAbilitySystemGenerics* OwnerAbilitySystemGenerics = OwnerAbilityInterface->GetAbilitySystemGenerics();
	if (!OwnerAbilitySystemGenerics) { return; }

	const TSubclassOf<UGameplayEffect> SpendGoldEffectClass = OwnerAbilitySystemGenerics->GetSpendGoldEffect();
	if (!SpendGoldEffectClass) { return; }
	
	const FGameplayEffectSpecHandle SpendGoldEffectSpecHandle = OwnerASC->MakeOutgoingSpec(SpendGoldEffectClass, 1.f, OwnerASC->MakeEffectContext());
	if (!SpendGoldEffectSpecHandle.IsValid()) { return; }
	
	const float GoldAmountToRemove = -ItemToPurchase->GetItemPrice();
	SpendGoldEffectSpecHandle.Data->SetSetByCallerMagnitude(MobaDataTags::Data_Shop_Item_Cost, GoldAmountToRemove);

	if (!IsInventoryFullFor(ItemToPurchase))
	{
		OwnerASC->ApplyGameplayEffectSpecToSelf(*SpendGoldEffectSpecHandle.Data.Get());
		GrantItem(ItemToPurchase);
		return;
	}

	if (TryItemCombination(ItemToPurchase))
	{
		OwnerASC->ApplyGameplayEffectSpecToSelf(*SpendGoldEffectSpecHandle.Data.Get());
	}
}



void UEMRInventoryComponent::GrantItem(const UEMRShopItemData* ItemToGrant)
{
	if (!GetOwner()->HasAuthority()) { return; }

	UEMRInventoryItem* InventoryStackItem = GetAvailableStackForItem(ItemToGrant);
	
	if (InventoryStackItem)
	{
		InventoryStackItem->AddToStackCount();
		OnItemStackCountChanged.Broadcast(InventoryStackItem->GetInventoryItemHandle(), InventoryStackItem->GetItemStackCount());

		for (FInventoryEntry& InventoryEntry : Inventory)
		{
			if (InventoryEntry.Handle == InventoryStackItem->GetInventoryItemHandle())
			{
				InventoryEntry.StackCount = InventoryStackItem->GetItemStackCount();
				break;
			}
		}
	}
	else
	{
		if (TryItemCombination(ItemToGrant))
		{
			return;
		}
		
		UEMRInventoryItem* InventoryItem = NewObject<UEMRInventoryItem>();
		FInventoryItemHandle InventoryItemHandle = FInventoryItemHandle::CreateHandle();

		InventoryItem->InitializeItem(InventoryItemHandle, ItemToGrant, OwnerASC);
		InventoryMap.Add(InventoryItemHandle, InventoryItem);
		OnItemAdded.Broadcast(InventoryItem);
		

		FInventoryEntry NewEntry;
		NewEntry.Handle = InventoryItemHandle;
		NewEntry.ShopItemData = const_cast<UEMRShopItemData*>(ItemToGrant);
		NewEntry.StackCount = 1;

		Inventory.Add(NewEntry);
	}
}



float UEMRInventoryComponent::GetOwnerGoldAmount()
{
	if (!OwnerASC) { return 0.f; }
	
	bool bFound = false;
	const float OwnerGoldAmount = OwnerASC->GetGameplayAttributeValue(UMobaAttributeSet_Hero::GetGoldAttribute(), bFound);
	if (bFound)
	{
		return OwnerGoldAmount;
	}

	return 0.f;
}



void UEMRInventoryComponent::OnRep_Inventory()
{
	for (const FInventoryEntry& InventoryEntry : Inventory)
	{
		if (!InventoryMap.Contains(InventoryEntry.Handle))
		{
			UEMRInventoryItem* LocalItem = NewObject<UEMRInventoryItem>(this);

			const UEMRShopItemData* ShopItem = InventoryEntry.ShopItemData.LoadSynchronous();

			LocalItem->InitializeItem(InventoryEntry.Handle, ShopItem, OwnerASC);

			InventoryMap.Add(InventoryEntry.Handle, LocalItem);

			OnItemAdded.Broadcast(LocalItem);
		}
		
		UEMRInventoryItem* FoundItem = InventoryMap.FindRef(InventoryEntry.Handle);
		if (FoundItem)
		{
			const int32 NewItemStackCount = InventoryEntry.StackCount;
		
			if (InventoryEntry.StackCount <= 0)
			{
				OnItemRemoved.Broadcast(InventoryEntry.Handle);
				RemoveItem(GetInventoryItemByHandle(InventoryEntry.Handle));
			}
			else
			{
				FoundItem->SetStackCount(NewItemStackCount);
				OnItemStackCountChanged.Broadcast(InventoryEntry.Handle, NewItemStackCount);
			}
		}
	}
}




