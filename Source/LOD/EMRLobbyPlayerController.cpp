#include "EMRLobbyPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "EMRLobbyGameMode.h"
#include "EMRLobbyPlayerState.h"
#include "GAS/EMRTags.h"
#include "UI/Lobby/EMRLobbyMenuWidget.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "GameFramework/GameModeBase.h"
#include "UI/Frontend/Core/EMRCommonPrimaryLayoutWidget.h"

void AEMRLobbyPlayerController::ServerSetReadyState_Implementation(bool bIsReady)
{
    if (AEMRLobbyPlayerState* LobbyPS = GetPlayerState<AEMRLobbyPlayerState>())
    {
        LobbyPS->SetIsReady(bIsReady);
    }
}

void AEMRLobbyPlayerController::ServerRequestStartMatch_Implementation()
{
    if (HasAuthority())
    {
        if (AEMRLobbyGameMode* LobbyGameMode = Cast<AEMRLobbyGameMode>(GetWorld()->GetAuthGameMode()))
        {
            LobbyGameMode->AttemptStartGame();
        }
    }
}

void AEMRLobbyPlayerController::BeginPlayingState()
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

void AEMRLobbyPlayerController::PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel)
{
    bIsTraveling = true;
    CleanupLobbyUI();

    Super::PreClientTravel(PendingURL, TravelType, bIsSeamlessTravel);
}

void AEMRLobbyPlayerController::ShowLobbyWidget()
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

                    if (bIsTraveling)
                    {
                        if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
                        {
                            UISubsystem->RemoveWidgetFromStack(WidgetStackTag, CreatedWidget);
                        }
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

void AEMRLobbyPlayerController::CleanupLobbyUI()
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

        if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
        {
            UISubsystem->RemoveWidgetFromStack(WidgetStackTag, LobbyMenuWidget);
        }

        LobbyMenuWidget = nullptr;
    }
}

void AEMRLobbyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CleanupLobbyUI();

    Super::EndPlay(EndPlayReason);
}
