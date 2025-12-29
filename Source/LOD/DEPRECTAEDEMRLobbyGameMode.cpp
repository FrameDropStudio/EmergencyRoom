#include "DEPRECTAEDEMRLobbyGameMode.h"

#include "DEPRECTAEDEMRLobbyGameState.h"
#include "DEPRECTAEDEMRLobbyPlayerController.h"
#include "DEPRECTAEDEMRLobbyPlayerState.h"
#include "DEPRECTAEDEMRSessionSubsystem.h"
#include "Kismet/GameplayStatics.h"

ADEPRECTAEDEMRLobbyGameMode::ADEPRECTAEDEMRLobbyGameMode()
{
    GameStateClass = ADEPRECTAEDEMRLobbyGameState::StaticClass();
    PlayerControllerClass = ADEPRECTAEDEMRLobbyPlayerController::StaticClass();
    PlayerStateClass = ADEPRECTAEDEMRLobbyPlayerState::StaticClass();

    bUseSeamlessTravel = true;
    HubMapPath = TEXT("/Game/EmergencyRoom/Maps/HubMap");
}

void ADEPRECTAEDEMRLobbyGameMode::AttemptStartGame()
{
    if (!HasAuthority())
    {
        return;
    }

    if (!AreAllPlayersReady())
    {
        return;
    }

    if (UDEPRECTAEDEMRSessionSubsystem* SessionSubsystem = GetGameInstance()->GetSubsystem<UDEPRECTAEDEMRSessionSubsystem>())
    {
        SessionSubsystem->StartActiveSession();
    }

    TravelToHub();
}

void ADEPRECTAEDEMRLobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    if (ADEPRECTAEDEMRLobbyGameState* LobbyGameState = GetGameState<ADEPRECTAEDEMRLobbyGameState>())
    {
        LobbyGameState->HandlePlayerAdded(NewPlayer->PlayerState);
    }
}

void ADEPRECTAEDEMRLobbyGameMode::Logout(AController* Exiting)
{
    if (ADEPRECTAEDEMRLobbyGameState* LobbyGameState = GetGameState<ADEPRECTAEDEMRLobbyGameState>())
    {
        LobbyGameState->HandlePlayerRemoved(Exiting->PlayerState);
    }

    Super::Logout(Exiting);
}


bool ADEPRECTAEDEMRLobbyGameMode::AreAllPlayersReady() const
{
    const ADEPRECTAEDEMRLobbyGameState* LobbyGameState = GetGameState<ADEPRECTAEDEMRLobbyGameState>();
    if (LobbyGameState == nullptr)
    {
        return false;
    }

    return LobbyGameState->GetConnectedPlayerCount() > 0 && LobbyGameState->GetReadyPlayerCount() == LobbyGameState->GetConnectedPlayerCount();
}

void ADEPRECTAEDEMRLobbyGameMode::TravelToHub()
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
