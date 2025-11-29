#include "EMRLobbyPlayerState.h"

#include "Net/UnrealNetwork.h"

AEMRLobbyPlayerState::AEMRLobbyPlayerState()
{
    bReady = false;
}

void AEMRLobbyPlayerState::SetIsReady(bool bNewReady)
{
    if (HasAuthority())
    {
        bReady = bNewReady;
        OnReadyStateChanged.Broadcast(bReady);
    }
}

void AEMRLobbyPlayerState::OnRep_ReadyState()
{
    OnReadyStateChanged.Broadcast(bReady);
}

void AEMRLobbyPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRLobbyPlayerState, bReady);
}
