

#include "UI/Shop/EMRShoppingCartEntryWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Shop/EMRShopTypes.h"
#include "UI/Shop/EMRShopWidget.h"

void UEMRShoppingCartEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	UEMRShoppingCartEntryObject* EntryObject = Cast<UEMRShoppingCartEntryObject>(ListItemObject);
	if (!EntryObject) { return; }

	const FShoppingCartEntry& Entry = EntryObject->Entry;

	if (Text_ItemName)
	{
		Text_ItemName->SetText(Entry.Item->GetItemName());
	}
	
	if (Text_Quantity)
	{
		Text_Quantity->SetText(FText::Format(FText::FromString("x{0}"), FText::AsNumber(Entry.Quantity)));
	}

	if (Text_TotalPrice)
	{
		Text_TotalPrice->SetText(FText::Format(FText::FromString("{0}$"), FText::AsNumber(Entry.GetTotalPrice())));

	}

	if (Button_Remove && !Button_Remove->OnClicked.IsBound())
	{
		Button_Remove->OnClicked.AddDynamic(this, &ThisClass::OnRemoveClicked);
	}
}

void UEMRShoppingCartEntryWidget::OnRemoveClicked()
{
	// TODO: Broadcast à UEMRShopWidget pour retirer du panier
	UE_LOG(LogTemp, Log, TEXT("Retirer item du panier"));
}
