

#include "EMRItemTooltipWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Data/Inventory/EMRShopItemData.h"


void UEMRItemTooltipWidget::SetItemToolTip(const UEMRShopItemData* Item)
{
	Image_ItemIcon->SetBrushFromTexture(Item->GetItemIcon());
	Text_ItemTitle->SetText(Item->GetItemName());
	Text_ItemDescription->SetText(Item->GetItemDescription());
	Text_ItemPrice->SetText(FText::AsNumber(Item->GetItemPrice()));
}



void UEMRItemTooltipWidget::SetPrice(const float NewPrice)
{
	Text_ItemPrice->SetText(FText::AsNumber(NewPrice));
}
