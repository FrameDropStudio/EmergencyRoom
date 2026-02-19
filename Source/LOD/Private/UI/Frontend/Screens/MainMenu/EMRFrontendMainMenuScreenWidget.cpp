#include "UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h"

#include "GAS/EMRTags.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "LocalizationLibrary.h"
#include "Subsystems/EMRLobbySessionSubsystem.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/Core/EMRFrontendCommonButtonBase.h"

UEMRFrontendMainMenuScreenWidget::UEMRFrontendMainMenuScreenWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    OptionsScreenStackTag = EMRTags::UI::WidgetStack::Frontend;
    CreditsScreenStackTag = EMRTags::UI::WidgetStack::Frontend;
}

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
    if (UEMRLobbySessionSubsystem* LobbySessionSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLobbySessionSubsystem>() : nullptr)
    {
        const ELobbySessionState CurrentState = LobbySessionSubsystem->GetLobbySessionState();
        if (CurrentState == ELobbySessionState::Creating || CurrentState == ELobbySessionState::Hosting)
        {
            return;
        }

        if (APlayerController* OwningPlayer = GetOwningPlayer())
        {
            LobbySessionSubsystem->HostLobbySession(OwningPlayer);
        }
    }
}

void UEMRFrontendMainMenuScreenWidget::HandleOptionsButtonClicked()
{
    if (OptionsScreenWidgetClass.IsNull() || !OptionsScreenStackTag.IsValid())
    {
        return;
    }

    if (UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this))
    {
        UIManagerSubsystem->PushSoftWidgetToStackAsync(
            OptionsScreenStackTag,
            OptionsScreenWidgetClass,
            [](EAsyncPushWidgetState, UEMRFrontendCommonActivatableWidgetBase*)
            {
            });
    }
}

void UEMRFrontendMainMenuScreenWidget::HandleCreditsButtonClicked()
{
    if (CreditsScreenWidgetClass.IsNull() || !CreditsScreenStackTag.IsValid())
    {
        return;
    }

    if (UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this))
    {
        UIManagerSubsystem->PushSoftWidgetToStackAsync(
            CreditsScreenStackTag,
            CreditsScreenWidgetClass,
            [](EAsyncPushWidgetState, UEMRFrontendCommonActivatableWidgetBase*)
            {
            });
    }
}

void UEMRFrontendMainMenuScreenWidget::HandleReportBugButtonClicked()
{
}

void UEMRFrontendMainMenuScreenWidget::HandleQuitButtonClicked()
{
    if (UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this))
    {
        UIManagerSubsystem->PushConfirmScreenToModalStackAsync(
            EConfirmScreenType::YesNo,
            QuitConfirmTitle,
            QuitConfirmMessage,
            [this](EConfirmScreenButtonType ClickedButtonType)
            {
                if (ClickedButtonType == EConfirmScreenButtonType::Confirmed)
                {
                    if (APlayerController* OwningPlayer = GetOwningPlayer())
                    {
                        UKismetSystemLibrary::QuitGame(this, OwningPlayer, EQuitPreference::Quit, true);
                    }
                }
            });
    }
}
