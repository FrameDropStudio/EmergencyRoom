

#include "EMRInventoryContextMenuWidget.h"



FOnButtonClickedEvent& UEMRInventoryContextMenuWidget::GetSellButtonClickedEvent() const
{
	return Button_SellButton->OnClicked;
}


FOnButtonClickedEvent& UEMRInventoryContextMenuWidget::GetUseButtonClickedEvent() const
{
	return Button_UseButton->OnClicked;
}
