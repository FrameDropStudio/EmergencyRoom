#include "UI/Interaction/EMRItemDispenserSlotWidget.h"

#include "Components/TextBlock.h"

void UEMRItemDispenserSlotWidget::SetProductCodeText(const FText& InText)
{
    if (ProductCodeText)
    {
        ProductCodeText->SetText(InText);
    }
}

void UEMRItemDispenserSlotWidget::SetCostText(const FText& InText)
{
    if (CostText)
    {
        CostText->SetText(InText);
    }
}
