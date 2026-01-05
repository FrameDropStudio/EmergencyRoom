#include "UI/Frontend/Screens/Lobby/EMRFrontendPlayerSlotInfosWidget.h"

#include "CommonTextBlock.h"

void UEMRFrontendPlayerSlotInfosWidget::SetPlayerInfo(const FText& PlayerName, bool bIsReady)
{
    if (CommonTextBlock_PlayerName)
    {
        CommonTextBlock_PlayerName->SetText(PlayerName);
    }

    if (CommonTextBlock_ReadyStatus)
    {
        CommonTextBlock_ReadyStatus->SetText(bIsReady ? ReadyText : NotReadyText);
    }
}

void UEMRFrontendPlayerSlotInfosWidget::ClearPlayerInfo()
{
    if (CommonTextBlock_PlayerName)
    {
        CommonTextBlock_PlayerName->SetText(FText::GetEmpty());
    }

    if (CommonTextBlock_ReadyStatus)
    {
        CommonTextBlock_ReadyStatus->SetText(FText::GetEmpty());
    }
}
