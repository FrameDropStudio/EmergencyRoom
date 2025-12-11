#include "EMRLobbyPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "EMRLobbyGameMode.h"
#include "EMRLobbyPlayerState.h"
#include "UI/Lobby/EMRLobbyMenuWidget.h"
#include "GameFramework/GameModeBase.h"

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

void AEMRLobbyPlayerController::ShowLobbyWidget()
{
    if (!IsLocalController())
    {
        return;
    }

    if (!LobbyMenuWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("LobbyMenuWidgetClass is not set on %s."), *GetName());
        return;
    }

    if (!LobbyMenuWidget)
    {
        LobbyMenuWidget = CreateWidget<UEMRLobbyMenuWidget>(this, LobbyMenuWidgetClass);
    }

    if (!LobbyMenuWidget)
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to create LobbyMenuWidget for %s."), *GetName());
        return;
    }

    LobbyMenuWidget->AddToViewport();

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
        LobbyMenuWidget->RemoveFromParent();
        LobbyMenuWidget = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}
