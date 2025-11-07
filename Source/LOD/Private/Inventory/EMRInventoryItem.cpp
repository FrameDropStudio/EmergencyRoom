

#include "EMRInventoryItem.h"

#include "AbilitySystemComponent.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "GAS/EMRAbilitySystemStatics.h"
#include "GAS/Attributes/MobaAttributeSet.h"


FInventoryItemHandle::FInventoryItemHandle()
{
	HandleID = GetInvalidID();
}


FInventoryItemHandle FInventoryItemHandle::CreateHandle()
{
	return FInventoryItemHandle(GenerateNextUniqueID());
}


FInventoryItemHandle::FInventoryItemHandle(const uint32 ID)
{
	HandleID = ID;
}


uint32 FInventoryItemHandle::GenerateNextUniqueID()
{
	static uint32 StaticID = 1;
	// return StaticID then increment for the next item
	return StaticID++;
}


FInventoryItemHandle FInventoryItemHandle::GetInvalidHandle()
{
	static FInventoryItemHandle InvalidHandle = FInventoryItemHandle();
	return InvalidHandle;
}


bool FInventoryItemHandle::IsValid() const
{
	return HandleID != GetInvalidID();
}






void UEMRInventoryItem::InitializeItem(const FInventoryItemHandle& InItemHandle, const UEMRShopItemData* InShopItem, UAbilitySystemComponent* InAbilitySystemComponent)
{
	ItemHandle = InItemHandle;
	ShopItem = const_cast<UEMRShopItemData*>(InShopItem);
	OwnerASC = InAbilitySystemComponent;
	
	
	if (OwnerASC)
	{
		OwnerASC->GetGameplayAttributeValueChangeDelegate(UMobaAttributeSet::GetManaAttribute()).AddUObject(this, &ThisClass::GrantedAbilityManaUpdated);
	}

	ApplyGASModifications();
}


bool UEMRInventoryItem::IsValid() const
{
	return ShopItem != nullptr;
}


uint32 FInventoryItemHandle::GetInvalidID()
{
	return 0;
}


bool operator==(const FInventoryItemHandle& LeftHandSide, const FInventoryItemHandle& RightHandSide)
{
	return LeftHandSide.GetHandleID() == RightHandSide.GetHandleID();
}


uint32 GetTypeHash(const FInventoryItemHandle& ItemKey)
{
	return ItemKey.GetHandleID();
}


void UEMRInventoryItem::AddToStackCount()
{
	if (!IsStackFull())
	{
		++InventoryItemStackCount;
	}
}


void UEMRInventoryItem::ReduceStackCount()
{
	if (InventoryItemStackCount > 0)
	{
		--InventoryItemStackCount;
	}
}


void UEMRInventoryItem::SetStackCount(const int32 NewStackCount)
{
	if (NewStackCount > 0 && NewStackCount <= GetShopItem()->GetItemMaxStackCount())
	{
		InventoryItemStackCount = NewStackCount;	
	}
}


bool UEMRInventoryItem::IsStackFull() const
{
	return InventoryItemStackCount >= GetShopItem()->GetItemMaxStackCount();
}


bool UEMRInventoryItem::IsForItem(const UEMRShopItemData* Item) const
{
	if (!Item) { return false; }

	return GetShopItem() == Item;
}


bool UEMRInventoryItem::IsGrantingThisAbility(TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!ShopItem) { return false; }

	const TSubclassOf<UGameplayAbility> GrantedAbility = ShopItem->GetGrantedAbility();
	if (GrantedAbility == AbilityClass)
	{
		return true;
	}

	return false;
}


bool UEMRInventoryItem::IsGrantingAnyAbility() const
{
	if (!ShopItem) { return false; }

	const TSubclassOf<UGameplayAbility> GrantedAbility = ShopItem->GetGrantedAbility();
	if (GrantedAbility)
	{
		return true;
	}

	return false;
}


void UEMRInventoryItem::SetItemSlotNumber(const int32 NewSlot)
{
	ItemSlotNumber = NewSlot;
}


void UEMRInventoryItem::ApplyGASModifications()
{
	if (!OwnerASC || !ShopItem) { return; }

	if (!OwnerASC->GetOwner() || !OwnerASC->GetOwner()->HasAuthority()) { return; }
	
	const TSubclassOf<UGameplayEffect> EquipEffectClass = GetShopItem()->GetEquippedEffect();
	if (EquipEffectClass)
	{
		const FGameplayEffectSpecHandle EquipEffectSpecHandle = OwnerASC->MakeOutgoingSpec(EquipEffectClass, 1, OwnerASC->MakeEffectContext());
		if (!EquipEffectSpecHandle.IsValid()) { return; }
		
		FGameplayEffectSpec* EquipEffectSpec = EquipEffectSpecHandle.Data.Get();

		const TMap<FGameplayTag, float>& ItemEquipEffectChange = GetShopItem()->GetItemEquipEffectChangeMap();
		for (const TPair<FGameplayTag, float>& AttributeChange : ItemEquipEffectChange)
		{
			if (AttributeChange.Key.IsValid())
			{
				EquipEffectSpec->SetSetByCallerMagnitude(AttributeChange.Key, AttributeChange.Value);
			}
		}
	
		AppliedEquipEffectHandle = OwnerASC->ApplyGameplayEffectSpecToSelf(*EquipEffectSpec);
	}

	
	TSubclassOf<UGameplayAbility> GrantedAbilityClass = GetShopItem()->GetGrantedAbility();
	if (!GrantedAbilityClass) { return; }
	
	GrantedAbilitySpecHandle = OwnerASC->GiveAbility(FGameplayAbilitySpec(GrantedAbilityClass));
}


void UEMRInventoryItem::GrantedAbilityManaUpdated(const FOnAttributeChangeData& ManaData)
{
	OnGrantedAbilityCanCastUpdated.Broadcast(CanCastGrantedAbility());
}


bool UEMRInventoryItem::TryActivateGrantedAbility()
{
	if (!GrantedAbilitySpecHandle.IsValid()) { return false; }
	
	if (OwnerASC && OwnerASC->TryActivateAbility(GrantedAbilitySpecHandle))
	{
		return true;
	}

	return false;
}


void UEMRInventoryItem::ApplyItemConsumeEffect()
{
	if (!ShopItem) { return; }
	
	const TSubclassOf<UGameplayEffect> ConsumeEffectClass = GetShopItem()->GetItemConsumedEffect();
	if (ConsumeEffectClass)
	{
		const FGameplayEffectSpecHandle ConsumeEffectSpecHandle = OwnerASC->MakeOutgoingSpec(ConsumeEffectClass, 1, OwnerASC->MakeEffectContext());
		if (!ConsumeEffectSpecHandle.IsValid()) { return; }
		
		FGameplayEffectSpec* ConsumeEffectSpec = ConsumeEffectSpecHandle.Data.Get();

		const TMap<FGameplayTag, float>& ItemConsumeEffectChangeMap = GetShopItem()->GetItemConsumeEffectChangeMap();
		for (const TPair<FGameplayTag, float>& AttributeChange : ItemConsumeEffectChangeMap)
		{
			if (AttributeChange.Key.IsValid())
			{
				ConsumeEffectSpec->SetSetByCallerMagnitude(AttributeChange.Key, AttributeChange.Value);
			}
		}
	
		AppliedConsumeEffectHandle = OwnerASC->ApplyGameplayEffectSpecToSelf(*ConsumeEffectSpec);
	}
}


void UEMRInventoryItem::RemoveGASModifications()
{
	if (!OwnerASC) { return; }

	OwnerASC->GetGameplayAttributeValueChangeDelegate(UMobaAttributeSet::GetManaAttribute()).RemoveAll(this);

	if (OwnerASC->GetOwner()->HasAuthority())
	{
		if (GrantedAbilitySpecHandle.IsValid())
		{
			OwnerASC->SetRemoveAbilityOnEnd(GrantedAbilitySpecHandle);
		}
	
		if (AppliedEquipEffectHandle.IsValid())
		{
			OwnerASC->RemoveActiveGameplayEffect(AppliedEquipEffectHandle);
		}	
	}
}


float UEMRInventoryItem::GetGrantedAbilityCooldownTimeRemaining() const
{
	if (!IsGrantingAnyAbility() || !GetShopItem()) { return 0.f; }

	return UEMRAbilitySystemStatics::GetCooldownRemainingForAbility(GetShopItem()->GetGrantedAbilityCDO(), *OwnerASC);
}


float UEMRInventoryItem::GetGrantedAbilityCooldownDuration() const
{
	if (!IsGrantingAnyAbility() || !GetShopItem()) { return 0.f; }

	return UEMRAbilitySystemStatics::GetCooldownDurationForAbility(GetShopItem()->GetGrantedAbilityCDO(), *OwnerASC, 1);
}


float UEMRInventoryItem::GetGrantedAbilityCost() const
{
	if (!IsGrantingAnyAbility() || !GetShopItem()) { return 0.f; }

	return UEMRAbilitySystemStatics::GetManaCostForAbility(GetShopItem()->GetGrantedAbilityCDO(), *OwnerASC, 1);
}


bool UEMRInventoryItem::CanCastGrantedAbility() const
{
	if (!IsGrantingAnyAbility() || !OwnerASC) { return false; }

	if (OwnerASC->GetOwner() && OwnerASC->GetOwner()->HasAuthority())
	{
		FGameplayAbilitySpec* AbilitySpec = OwnerASC->FindAbilitySpecFromHandle(GrantedAbilitySpecHandle);
		if (AbilitySpec)
		{
			return UEMRAbilitySystemStatics::HasEnoughResourceToCastAbility(*AbilitySpec, *OwnerASC);	
		}	
	}

	// On Client
	return UEMRAbilitySystemStatics::HasEnoughResourceToCastAbilityStatic(GetShopItem()->GetGrantedAbilityCDO(), *OwnerASC);
}

