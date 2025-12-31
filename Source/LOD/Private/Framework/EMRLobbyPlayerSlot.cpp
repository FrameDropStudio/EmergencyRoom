#include "Framework/EMRLobbyPlayerSlot.h"

#include "Framework/EMRLobbyGameState.h"
#include "Characters/Player/EMRPlayerState.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "UI/Frontend/Utils/DebugHelper.h"

AEMRLobbyPlayerSlot::AEMRLobbyPlayerSlot()
{
    bReplicates = true;
    bAlwaysRelevant = true;
}


void AEMRLobbyPlayerSlot::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        if (AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr)
        {
            LobbyGameState->RegisterLobbySlot(this);
        }
    }
}


void AEMRLobbyPlayerSlot::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (HasAuthority())
    {
        if (AEMRLobbyGameState* LobbyGameState = GetWorld() ? GetWorld()->GetGameState<AEMRLobbyGameState>() : nullptr)
        {
            LobbyGameState->UnregisterLobbySlot(this);
        }
    }

    Super::EndPlay(EndPlayReason);
}


bool AEMRLobbyPlayerSlot::AssignPlayerState(APlayerState* NewPlayerState)
{
    if (!HasAuthority() || !NewPlayerState)
    {
        return false;
    }

    if (AssignedPlayerState == NewPlayerState)
    {
        return true;
    }

    if (AssignedPlayerState)
    {
        return false;
    }

    SetAssignedPlayerState(NewPlayerState);
    return true;
}

bool AEMRLobbyPlayerSlot::ClearPlayerState()
{
    if (!HasAuthority())
    {
        return false;
    }

    if (!AssignedPlayerState)
    {
        return true;
    }

    SetAssignedPlayerState(nullptr);
    return true;
}


bool AEMRLobbyPlayerSlot::IsOccupied() const
{
    return AssignedPlayerState != nullptr;
}


APlayerState* AEMRLobbyPlayerSlot::GetAssignedPlayerState() const
{
    return AssignedPlayerState;
}


int32 AEMRLobbyPlayerSlot::GetSlotIndex() const
{
    return SlotIndex;
}


bool AEMRLobbyPlayerSlot::GetLobbyPlayerInfo(FLobbyPlayerInfo& OutLobbyPlayerInfo) const
{
    const AEMRPlayerState* EMRPlayerState = GetAssignedEMRPlayerState();
    if (!EMRPlayerState)
    {
        return false;
    }

    OutLobbyPlayerInfo = EMRPlayerState->GetLobbyPlayerInfo();
    return true;
}


AEMRPlayerState* AEMRLobbyPlayerSlot::GetAssignedEMRPlayerState() const
{
    return Cast<AEMRPlayerState>(AssignedPlayerState);
}


void AEMRLobbyPlayerSlot::HandleSlotAssigned_Implementation(APlayerState* NewPlayerState)
{
}

void AEMRLobbyPlayerSlot::HandleSlotCleared_Implementation(APlayerState* OldPlayerState)
{
}


void AEMRLobbyPlayerSlot::OnRep_AssignedPlayerState(APlayerState* PreviousPlayerState)
{
    NotifyAssignmentChanged(PreviousPlayerState, AssignedPlayerState);
}


void AEMRLobbyPlayerSlot::SetAssignedPlayerState(APlayerState* NewPlayerState)
{
    APlayerState* PreviousPlayerState = AssignedPlayerState;
    AssignedPlayerState = NewPlayerState;

    if (HasAuthority())
    {
    	NotifyAssignmentChanged(PreviousPlayerState, AssignedPlayerState);
    }
}


void AEMRLobbyPlayerSlot::NotifyAssignmentChanged(APlayerState* PreviousPlayerState, APlayerState* NewPlayerState)
{
    if (PreviousPlayerState && PreviousPlayerState != NewPlayerState)
    {
        HandleSlotCleared(PreviousPlayerState);
    }

    if (NewPlayerState && PreviousPlayerState != NewPlayerState)
    {
        HandleSlotAssigned(NewPlayerState);
    }
}


void AEMRLobbyPlayerSlot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRLobbyPlayerSlot, AssignedPlayerState);
}
