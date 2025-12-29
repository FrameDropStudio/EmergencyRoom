#include "DEPRECTAEDEMRLobbyGameState.h"

#include "DEPRECTAEDEMRLobbyPlayerState.h"
#include "Net/UnrealNetwork.h"

ADEPRECTAEDEMRLobbyGameState::ADEPRECTAEDEMRLobbyGameState()
{
    ReadyPlayerCount = 0;
    ConnectedPlayers = 0;
}


void ADEPRECTAEDEMRLobbyGameState::HandlePlayerReadyStateChanged(bool bIsReady)
{
    if (!HasAuthority())
    {
        return;
    }

    ReadyPlayerCount = 0;
    for (APlayerState* PS : PlayerArray)
    {
        if (const ADEPRECTAEDEMRLobbyPlayerState* LobbyPS = Cast<ADEPRECTAEDEMRLobbyPlayerState>(PS))
        {
            ReadyPlayerCount += LobbyPS->IsReady() ? 1 : 0;
        }
    }

    OnLobbyReadinessChanged.Broadcast(ReadyPlayerCount, ConnectedPlayers);
}

void ADEPRECTAEDEMRLobbyGameState::HandlePlayerAdded(APlayerState* PlayerState)
{
    if (!HasAuthority())
    {
        return;
    }

    ++ConnectedPlayers;
    if (ADEPRECTAEDEMRLobbyPlayerState* LobbyPS = Cast<ADEPRECTAEDEMRLobbyPlayerState>(PlayerState))
    {
        LobbyPS->OnReadyStateChanged.AddDynamic(this, &ADEPRECTAEDEMRLobbyGameState::HandlePlayerReadyStateChanged);
    }

    HandlePlayerReadyStateChanged(false);
}

void ADEPRECTAEDEMRLobbyGameState::HandlePlayerRemoved(APlayerState* PlayerState)
{
    if (!HasAuthority())
    {
        return;
    }

    ConnectedPlayers = FMath::Max(0, ConnectedPlayers - 1);
    if (ADEPRECTAEDEMRLobbyPlayerState* LobbyPS = Cast<ADEPRECTAEDEMRLobbyPlayerState>(PlayerState))
    {
        LobbyPS->OnReadyStateChanged.RemoveDynamic(this, &ADEPRECTAEDEMRLobbyGameState::HandlePlayerReadyStateChanged);
    }

    HandlePlayerReadyStateChanged(false);
}

void ADEPRECTAEDEMRLobbyGameState::OnRep_LobbyCounts()
{
    OnLobbyReadinessChanged.Broadcast(ReadyPlayerCount, ConnectedPlayers);
}

void ADEPRECTAEDEMRLobbyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ADEPRECTAEDEMRLobbyGameState, ReadyPlayerCount);
    DOREPLIFETIME(ADEPRECTAEDEMRLobbyGameState, ConnectedPlayers);
}
