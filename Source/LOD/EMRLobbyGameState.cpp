#include "EMRLobbyGameState.h"

#include "EMRLobbyPlayerState.h"
#include "Net/UnrealNetwork.h"

AEMRLobbyGameState::AEMRLobbyGameState()
{
    ReadyPlayerCount = 0;
    ConnectedPlayers = 0;
}


void AEMRLobbyGameState::HandlePlayerReadyStateChanged(AEMRLobbyPlayerState* PlayerState)
{
    if (!HasAuthority())
    {
        return;
    }

    ReadyPlayerCount = 0;
    for (APlayerState* PS : PlayerArray)
    {
        if (const AEMRLobbyPlayerState* LobbyPS = Cast<AEMRLobbyPlayerState>(PS))
        {
            ReadyPlayerCount += LobbyPS->IsReady() ? 1 : 0;
        }
    }

    OnLobbyReadinessChanged.Broadcast(ReadyPlayerCount, ConnectedPlayers);
}

void AEMRLobbyGameState::HandlePlayerAdded(APlayerState* PlayerState)
{
    if (!HasAuthority())
    {
        return;
    }

    ++ConnectedPlayers;
    if (AEMRLobbyPlayerState* LobbyPS = Cast<AEMRLobbyPlayerState>(PlayerState))
    {
        LobbyPS->OnReadyStateChanged.AddDynamic(this, &AEMRLobbyGameState::HandlePlayerReadyStateChanged);
    }

    HandlePlayerReadyStateChanged(nullptr);
}

void AEMRLobbyGameState::HandlePlayerRemoved(APlayerState* PlayerState)
{
    if (!HasAuthority())
    {
        return;
    }

    ConnectedPlayers = FMath::Max(0, ConnectedPlayers - 1);
    if (AEMRLobbyPlayerState* LobbyPS = Cast<AEMRLobbyPlayerState>(PlayerState))
    {
        LobbyPS->OnReadyStateChanged.RemoveDynamic(this, &AEMRLobbyGameState::HandlePlayerReadyStateChanged);
    }

    HandlePlayerReadyStateChanged(nullptr);
}

void AEMRLobbyGameState::OnRep_LobbyCounts()
{
    OnLobbyReadinessChanged.Broadcast(ReadyPlayerCount, ConnectedPlayers);
}

void AEMRLobbyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRLobbyGameState, ReadyPlayerCount);
    DOREPLIFETIME(AEMRLobbyGameState, ConnectedPlayers);
}
