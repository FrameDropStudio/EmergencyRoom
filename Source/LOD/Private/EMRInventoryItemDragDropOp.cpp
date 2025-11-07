

#include "EMRInventoryItemDragDropOp.h"

#include "Widgets/Inventory/EMRInventoryItemSlotWidget.h"
#include "Widgets/EMRItemWidget.h"



void UEMRInventoryItemDragDropOp::SetDraggedItem(UEMRInventoryItemSlotWidget* DraggedItem)
{
	Payload = DraggedItem;

	if (DragVisualClass)
	{
		UEMRItemWidget* DragItemWidget = CreateWidget<UEMRItemWidget>(GetWorld(), DragVisualClass);
		if (DragItemWidget)
		{
			DragItemWidget->SetItemIconTexture(DraggedItem->GetIconTexture());
			DefaultDragVisual = DragItemWidget;
		}
	}
}
