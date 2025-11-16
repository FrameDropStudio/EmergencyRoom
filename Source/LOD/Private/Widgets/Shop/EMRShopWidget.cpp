

#include "EMRShopWidget.h"

#include "EMRShopItemSlotWidget.h"
#include "EMRTags.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/TileView.h"
#include "Framework/EMRAssetManager.h"
#include "Interfaces/EMRGameplayEventInterface.h"


void UEMRShopWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	SetIsFocusable(true);
	LoadShopItems();
	
	// This is called whenever the TileView creates a visual row widget for an item.
	if (TileView_ShopItemList)
	{
		TileView_ShopItemList->OnEntryWidgetGenerated().AddUObject(this, &ThisClass::OnShopItemWidgetGenerated);
	}


	if (Button_Checkout && !Button_Checkout->OnClicked.IsBound())
	{
		Button_Checkout->OnClicked.AddDynamic(this, &ThisClass::OnCheckoutClicked);
	}

	UpdateCartDisplay();
}


void UEMRShopWidget::LoadShopItems()
{
	UEMRAssetManager::Get().LoadShopItems(FStreamableDelegate::CreateUObject(this, &UEMRShopWidget::OnShopItemsLoadFinished));
}


void UEMRShopWidget::OnShopItemsLoadFinished()
{
	TArray<const UEMRShopItemData*> LoadedShopItems;
	UEMRAssetManager::Get().CollectLoadedShopItems(LoadedShopItems);

	if (!TileView_ShopItemList) { return; }
	
	for (const UEMRShopItemData* ShopItem : LoadedShopItems)
	{
		// Populate the TileView with the loaded items.
		TileView_ShopItemList->AddItem(const_cast<UEMRShopItemData*>(ShopItem));	
	}
}


void UEMRShopWidget::OnShopItemWidgetGenerated(UUserWidget& NewWidget)
{
	UEMRShopItemSlotWidget* ShopItemWidget = Cast<UEMRShopItemSlotWidget>(&NewWidget);
	if (!ShopItemWidget) { return; }

	// Bind for when this ShopItem is added to cart
	ShopItemWidget->OnItemAddedToCart.AddUObject(this, &ThisClass::OnItemAddedToCart);

	ShopItemsMap.Add(ShopItemWidget->GetShopItem(), ShopItemWidget);
}


void UEMRShopWidget::OnItemAddedToCart(const UEMRShopItemData* Item, const int32 Quantity)
{
	if (!Item || Quantity <= 0) { return; }

	// Search if Item is already in cart
	FShoppingCartEntry* ExistingEntry = ShoppingCart.FindByPredicate(
		[Item](const FShoppingCartEntry& Entry)
		{
			return Entry.Item == Item;
		}
	);

	if (ExistingEntry)
	{
		ExistingEntry->Quantity += Quantity;
	}
	else
	{
		FShoppingCartEntry NewEntry;
		NewEntry.Item = const_cast<UEMRShopItemData*>(Item);
		NewEntry.Quantity = Quantity;
		ShoppingCart.Add(NewEntry);
	}

	UpdateCartDisplay();

	UE_LOG(LogTemp, Log, TEXT("Panier mis à jour : %s x%d (Total: %d$)"),
		*Item->GetItemName().ToString(), Quantity, GetTotalCartCost());
}


void UEMRShopWidget::UpdateCartDisplay()
{
	if (ListView_ShoppingCart)
	{
		ListView_ShoppingCart->ClearListItems();

		for (const FShoppingCartEntry& Entry : ShoppingCart)
		{
			UEMRShoppingCartEntryObject* EntryObject = NewObject<UEMRShoppingCartEntryObject>(this);
			EntryObject->Init(Entry);
			ListView_ShoppingCart->AddItem(EntryObject);		}

		ListView_ShoppingCart->RegenerateAllEntries();
	}

	
	if (Text_TotalCost)
	{
		const int32 TotalCost = GetTotalCartCost();
		
		Text_TotalCost->SetText(FText::Format(FText::FromString("{0}$"), FText::AsNumber(TotalCost)));
	}

	if (Text_TeamBudget)
	{
		// TODO: Récupérer depuis HospitalStorageComponent
		const int32 TeamBudget = 5000;
		Text_TeamBudget->SetText(FText::Format(FText::FromString("Budget: {0}$"),FText::AsNumber(TeamBudget)));
	}
}


int32 UEMRShopWidget::GetTotalCartCost() const
{
	int32 Total = 0;
	for (const FShoppingCartEntry& Entry : ShoppingCart)
	{
		Total += Entry.GetTotalPrice();
	}
	return Total;
}


void UEMRShopWidget::OnCheckoutClicked()
{
	if (ShoppingCart.IsEmpty())
	{

		UE_LOG(LogTemp, Warning, TEXT("Cart is empty."));
		return;
	}

	const int32 TotalPurchaseCost = GetTotalCartCost();

	UE_LOG(LogTemp, Log, TEXT("[ShopWidget] --- CHECKOUT ---"));
	UE_LOG(LogTemp, Log, TEXT("[ShopWidget] Cart contents (%d items):"), ShoppingCart.Num());
	for (const FShoppingCartEntry& Entry : ShoppingCart)
	{
		UE_LOG(LogTemp, Log, TEXT("  - %s x%d = %d$"),
			*Entry.Item->GetItemName().ToString(),
			Entry.Quantity,
			Entry.GetTotalPrice()
		);
	}
	UE_LOG(LogTemp, Log, TEXT("[ShopWidget] Total cost: %d$"), TotalPurchaseCost);


	FGameplayEventData Payload;
    Payload.Instigator = GetOwningPlayer()->GetPawn();
	Payload.EventMagnitude = TotalPurchaseCost;
	
	if (IEMRGameplayEventInterface* PlayerControllerGEI = Cast<IEMRGameplayEventInterface>(GetOwningPlayer()))
	{
		UE_LOG(LogTemp, Log, TEXT("[ShopWidget] Sending ShopPurchase event (Cost: %d)"), TotalPurchaseCost);
		const bool bSuccess = PlayerControllerGEI->SendGameplayEvent(EMRTags::Abilities::Player::ShopPurchase, Payload);

		if (bSuccess)
		{
			UE_LOG(LogTemp, Log, TEXT("[ShopWidget] Purchase validated by server"));
			ShoppingCart.Empty();
			UpdateCartDisplay();
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[ShopWidget] Purchase FAILED (no abilities triggered)"));
		}
	}

	
	ShoppingCart.Empty();
	UpdateCartDisplay();
}
