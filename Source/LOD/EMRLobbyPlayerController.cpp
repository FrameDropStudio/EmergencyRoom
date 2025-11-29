#include "EMRLobbyPlayerController.h"

#include "EMRLobbyGameMode.h"
#include "EMRLobbyPlayerState.h"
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
        // Always start unready when entering the lobby.
        ServerSetReadyState(false);
    }
}
