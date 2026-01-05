#include "UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h"

#include "UI/Frontend/Core/EMRFrontendCommonButtonBase.h"

void UEMRFrontendMainMenuScreenWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (CommonButton_Lobby)
    {
        CommonButton_Lobby->OnClicked().RemoveAll(this);
        CommonButton_Lobby->OnClicked().AddUObject(this, &ThisClass::HandleLobbyButtonClicked);
    }

    if (CommonButton_Options)
    {
        CommonButton_Options->OnClicked().RemoveAll(this);
        CommonButton_Options->OnClicked().AddUObject(this, &ThisClass::HandleOptionsButtonClicked);
    }

    if (CommonButton_Credits)
    {
        CommonButton_Credits->OnClicked().RemoveAll(this);
        CommonButton_Credits->OnClicked().AddUObject(this, &ThisClass::HandleCreditsButtonClicked);
    }

    if (CommonButton_ReportBug)
    {
        CommonButton_ReportBug->OnClicked().RemoveAll(this);
        CommonButton_ReportBug->OnClicked().AddUObject(this, &ThisClass::HandleReportBugButtonClicked);
    }

    if (CommonButton_Quit)
    {
        CommonButton_Quit->OnClicked().RemoveAll(this);
        CommonButton_Quit->OnClicked().AddUObject(this, &ThisClass::HandleQuitButtonClicked);
    }
}

void UEMRFrontendMainMenuScreenWidget::HandleLobbyButtonClicked()
{
}

void UEMRFrontendMainMenuScreenWidget::HandleOptionsButtonClicked()
{
}

void UEMRFrontendMainMenuScreenWidget::HandleCreditsButtonClicked()
{
}

void UEMRFrontendMainMenuScreenWidget::HandleReportBugButtonClicked()
{
}

void UEMRFrontendMainMenuScreenWidget::HandleQuitButtonClicked()
{
}
