#include "UI/Interaction/EMRInteractableNameWidget.h"

#include "Components/TextBlock.h"

void UEMRInteractableNameWidget::UpdateInteractableInfo(const FText& InteractableName, const FLinearColor& NameColor)
{
        if (InteractableNameText)
        {
                InteractableNameText->SetText(InteractableName);
                InteractableNameText->SetColorAndOpacity(NameColor);
                InteractableNameText->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
}

void UEMRInteractableNameWidget::ClearInteractableInfo()
{
        if (InteractableNameText)
        {
                InteractableNameText->SetText(FText::GetEmpty());
                InteractableNameText->SetVisibility(ESlateVisibility::Collapsed);
        }
}
