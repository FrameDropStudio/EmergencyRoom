#include "DEPRECTAEDEMRLobbyPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "DEPRECTAEDEMRLobbyGameMode.h"
#include "DEPRECTAEDEMRLobbyPlayerState.h"
#include "GAS/EMRTags.h"
#include "UI/Lobby/EMRLobbyMenuWidget.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "GameFramework/GameModeBase.h"
#include "UI/Frontend/Core/EMRCommonPrimaryLayoutWidget.h"

void ADEPRECTAEDEMRLobbyPlayerController::ServerSetReadyState_Implementation(bool bIsReady)
{
    if (ADEPRECTAEDEMRLobbyPlayerState* LobbyPS = GetPlayerState<ADEPRECTAEDEMRLobbyPlayerState>())
    {
        LobbyPS->SetIsReady(bIsReady);
    }
}

void ADEPRECTAEDEMRLobbyPlayerController::ServerRequestStartMatch_Implementation()
{
    if (HasAuthority())
    {
        if (ADEPRECTAEDEMRLobbyGameMode* LobbyGameMode = Cast<ADEPRECTAEDEMRLobbyGameMode>(GetWorld()->GetAuthGameMode()))
        {
            LobbyGameMode->AttemptStartGame();
        }
    }
}

void ADEPRECTAEDEMRLobbyPlayerController::BeginPlayingState()
{
    Super::BeginPlayingState();

    if (IsLocalController())
    {
        bIsTraveling = false;
        UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] Lobby BeginPlayingState on local controller."));
        ShowLobbyWidget();

        // Always start unready when entering the lobby.
        ServerSetReadyState(false);
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] Lobby BeginPlayingState on non-local controller."));
    }
}

void ADEPRECTAEDEMRLobbyPlayerController::PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel)
{
    bIsTraveling = true;
    CleanupLobbyUI();

    Super::PreClientTravel(PendingURL, TravelType, bIsSeamlessTravel);
}

void ADEPRECTAEDEMRLobbyPlayerController::ShowLobbyWidget()
{
    if (!IsLocalController())
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] Lobby ShowLobbyWidget aborted: not local controller."));
        return;
    }

    if (bIsTraveling)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] Lobby ShowLobbyWidget aborted: traveling."));
        return;
    }

    if (LobbyMenuWidgetClass.IsNull())
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] Lobby ShowLobbyWidget aborted: LobbyMenuWidgetClass is null on %s."), *GetName());
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] Lobby ShowLobbyWidget start. LobbyMenuWidget=%s PrimaryLayoutClassValid=%s"),
        LobbyMenuWidget ? *LobbyMenuWidget->GetName() : TEXT("None"),
        PrimaryLayoutWidgetClass.IsValid() ? TEXT("true") : TEXT("false"));

    if (PrimaryLayoutWidgetClass.IsValid())
    {
        if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
        {
            UISubsystem->EnsurePrimaryLayout(this, PrimaryLayoutWidgetClass.Get());
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] Lobby ShowLobbyWidget: UI subsystem missing."));
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] Lobby ShowLobbyWidget: PrimaryLayoutWidgetClass is not loaded/valid."));
    }

    if (!LobbyMenuWidget)
    {
        if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
        {
            UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] Lobby pushing widget to stack. StackTag=%s Class=%s"),
                *WidgetStackTag.ToString(),
                *LobbyMenuWidgetClass.ToSoftObjectPath().ToString());
            UISubsystem->PushSoftWidgetToStackAsync(
                WidgetStackTag,
                LobbyMenuWidgetClass,
                [this](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
                {
                    UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] Lobby push callback state=%d Widget=%s"),
                        static_cast<int32>(PushState),
                        PushedWidget ? *PushedWidget->GetName() : TEXT("None"));
                    UEMRLobbyMenuWidget* CreatedWidget = Cast<UEMRLobbyMenuWidget>(PushedWidget);
                    if (!CreatedWidget)
                    {
                        return;
                    }

                    if (PushState == EAsyncPushWidgetState::OnCreatedBeforePush)
                    {
                        LobbyMenuWidget = CreatedWidget;
                        return;
                    }

                    if (PushState != EAsyncPushWidgetState::AfterPush)
                    {
                        return;
                    }
                	

                    if (!CreatedWidget->IsActivated())
                    {
                        CreatedWidget->ActivateWidget();
                    }
                });
        }
    }
}

void ADEPRECTAEDEMRLobbyPlayerController::CleanupLobbyUI()
{
    if (!IsLocalController())
    {
        return;
    }

    if (LobbyMenuWidget)
    {
        if (LobbyMenuWidget->IsActivated())
        {
            LobbyMenuWidget->DeactivateWidget();
        }

        LobbyMenuWidget = nullptr;
    }
}

void ADEPRECTAEDEMRLobbyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CleanupLobbyUI();

    Super::EndPlay(EndPlayReason);
}
