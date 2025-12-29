#include "EMRLobbyGameMode.h"

#include "EMRLobbyGameState.h"
#include "EMRLobbyPlayerController.h"
#include "EMRLobbyPlayerState.h"
#include "EMRSessionSubsystem.h"
#include "Kismet/GameplayStatics.h"

AEMRLobbyGameMode::AEMRLobbyGameMode()
{
    GameStateClass = AEMRLobbyGameState::StaticClass();
    PlayerControllerClass = AEMRLobbyPlayerController::StaticClass();
    PlayerStateClass = AEMRLobbyPlayerState::StaticClass();

    bUseSeamlessTravel = true;
    HubMapPath = TEXT("/Game/EmergencyRoom/Maps/HubMap");
}

void AEMRLobbyGameMode::AttemptStartGame()
{
    if (!HasAuthority())
    {
        return;
    }

    if (!AreAllPlayersReady())
    {
        return;
    }

    if (UEMRSessionSubsystem* SessionSubsystem = GetGameInstance()->GetSubsystem<UEMRSessionSubsystem>())
    {
        SessionSubsystem->StartActiveSession();
    }

    TravelToHub();
}

void AEMRLobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    if (AEMRLobbyGameState* LobbyGameState = GetGameState<AEMRLobbyGameState>())
    {
        LobbyGameState->HandlePlayerAdded(NewPlayer->PlayerState);
    }
}

void AEMRLobbyGameMode::Logout(AController* Exiting)
{
    if (AEMRLobbyGameState* LobbyGameState = GetGameState<AEMRLobbyGameState>())
    {
        LobbyGameState->HandlePlayerRemoved(Exiting->PlayerState);
    }

    Super::Logout(Exiting);
}

bool AEMRLobbyGameMode::ShouldUseSeamlessTravel() const
{
    return true;
}

bool AEMRLobbyGameMode::AreAllPlayersReady() const
{
    const AEMRLobbyGameState* LobbyGameState = GetGameState<AEMRLobbyGameState>();
    if (LobbyGameState == nullptr)
    {
        return false;
    }

    return LobbyGameState->GetConnectedPlayerCount() > 0 && LobbyGameState->GetReadyPlayerCount() == LobbyGameState->GetConnectedPlayerCount();
}

void AEMRLobbyGameMode::TravelToHub()
{
    FString TravelURL = HubMapPath;
    if (!TravelURL.Contains(TEXT("?")))
    {
        TravelURL += TEXT("?listen");
    }

    if (UWorld* World = GetWorld())
    {
        World->ServerTravel(TravelURL, true);
    }
}
