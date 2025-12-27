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
        ShowLobbyWidget();

        // Always start unready when entering the lobby.
        ServerSetReadyState(false);
    }
}

void AEMRLobbyPlayerController::PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel)
{
    if (LobbyMenuWidget)
    {
        if (LobbyMenuWidget->IsActivated())
        {
            LobbyMenuWidget->DeactivateWidget();
        }

        LobbyMenuWidget->RemoveFromParent();
        LobbyMenuWidget = nullptr;
    }

    Super::PreClientTravel(PendingURL, TravelType, bIsSeamlessTravel);
}

void AEMRLobbyPlayerController::ShowLobbyWidget()
{
    if (!IsLocalController())
    {
        return;
    }

    if (LobbyMenuWidgetClass.IsNull())
    {
        UE_LOG(LogTemp, Warning, TEXT("LobbyMenuWidgetClass is not set on %s."), *GetName());
        return;
    }

    if (PrimaryLayoutWidgetClass.IsValid())
    {
        if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
        {
            UISubsystem->CreatePrimaryLayoutWidget(PrimaryLayoutWidgetClass.Get());
        }
    }

    if (!LobbyMenuWidget)
    {
        if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
        {
            UISubsystem->PushSoftWidgetToStackAsync(
                WidgetStackTag,
                LobbyMenuWidgetClass,
                [this](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
                {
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

                    FInputModeUIOnly InputMode;
                    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
                    InputMode.SetWidgetToFocus(CreatedWidget->TakeWidget());
                    SetInputMode(InputMode);

                    bShowMouseCursor = true;
                });
        }
        return;
    }

    FInputModeUIOnly InputMode;
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    InputMode.SetWidgetToFocus(LobbyMenuWidget->TakeWidget());
    SetInputMode(InputMode);

    bShowMouseCursor = true;
}

void AEMRLobbyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (LobbyMenuWidget)
    {
        if (LobbyMenuWidget->IsActivated())
        {
            LobbyMenuWidget->DeactivateWidget();
        }

        LobbyMenuWidget->RemoveFromParent();
        LobbyMenuWidget = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}
