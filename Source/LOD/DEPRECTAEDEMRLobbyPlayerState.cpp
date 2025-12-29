#include "DEPRECTAEDEMRLobbyPlayerState.h"

#include "Net/UnrealNetwork.h"

ADEPRECTAEDEMRLobbyPlayerState::ADEPRECTAEDEMRLobbyPlayerState()
{
    bReady = false;
}

void ADEPRECTAEDEMRLobbyPlayerState::SetIsReady(bool bNewReady)
{
    if (HasAuthority())
    {
        bReady = bNewReady;
        OnReadyStateChanged.Broadcast(bReady);
    }
}

void ADEPRECTAEDEMRLobbyPlayerState::OnRep_ReadyState()
{
    OnReadyStateChanged.Broadcast(bReady);
}

void ADEPRECTAEDEMRLobbyPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ADEPRECTAEDEMRLobbyPlayerState, bReady);
}
