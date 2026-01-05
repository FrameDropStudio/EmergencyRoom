#include "Framework/EMRLobbyGameState.h"

#include "Framework/EMRLobbyPlayerSlot.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

AEMRLobbyGameState::AEMRLobbyGameState()
{
}

void AEMRLobbyGameState::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        RebuildSlotCache();
    }
}

void AEMRLobbyGameState::AddPlayerState(APlayerState* PlayerState)
{
    Super::AddPlayerState(PlayerState);

    if (PlayerState)
    {
        OnLobbyPlayerStateAdded.Broadcast(PlayerState);
    }
}

void AEMRLobbyGameState::RemovePlayerState(APlayerState* PlayerState)
{
    Super::RemovePlayerState(PlayerState);

    if (PlayerState)
    {
        OnLobbyPlayerStateRemoved.Broadcast(PlayerState);
    }
}

void AEMRLobbyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRLobbyGameState, LobbyInviteCode);
}

void AEMRLobbyGameState::SetLobbyInviteCode(const FString& InCode)
{
    if (!HasAuthority())
    {
        return;
    }

    if (LobbyInviteCode == InCode)
    {
        return;
    }

    LobbyInviteCode = InCode;
    OnRep_LobbyInviteCode();
}

void AEMRLobbyGameState::OnRep_LobbyInviteCode()
{
    OnLobbyInviteCodeChanged.Broadcast(LobbyInviteCode);
}

void AEMRLobbyGameState::RegisterLobbySlot(AEMRLobbyPlayerSlot* SlotActor)
{
    if (!SlotActor)
    {
        return;
    }

    if (!LobbySlots.Contains(SlotActor))
    {
        LobbySlots.Add(SlotActor);
        SortSlotCache();
        OnLobbySlotRegistered.Broadcast(SlotActor);
    }
}

void AEMRLobbyGameState::UnregisterLobbySlot(AEMRLobbyPlayerSlot* SlotActor)
{
    if (!SlotActor)
    {
        return;
    }

    LobbySlots.Remove(SlotActor);
}


bool AEMRLobbyGameState::AssignSlotToPlayer(APlayerState* PlayerState)
{
    if (!HasAuthority() || !PlayerState)
    {
        return false;
    }

    if (AEMRLobbyPlayerSlot* ExistingSlot = FindSlotForPlayer(PlayerState))
    {
        return true;
    }

    for (const TWeakObjectPtr<AEMRLobbyPlayerSlot>& SlotPtr : LobbySlots)
    {
        AEMRLobbyPlayerSlot* SlotActor = SlotPtr.Get();
        if (!SlotActor || SlotActor->IsOccupied())
        {
            continue;
        }

        return SlotActor->AssignPlayerState(PlayerState);
    }

    UE_LOG(LogTemp, Warning, TEXT("[LobbyGameState] No available lobby slots for %s"), *GetNameSafe(PlayerState));
    return false;
}

bool AEMRLobbyGameState::ClearSlotForPlayer(APlayerState* PlayerState)
{
    if (!HasAuthority() || !PlayerState)
    {
        return false;
    }

    if (AEMRLobbyPlayerSlot* SlotActor = FindSlotForPlayer(PlayerState))
    {
        return SlotActor->ClearPlayerState();
    }

    return false;
}

AEMRLobbyPlayerSlot* AEMRLobbyGameState::FindSlotForPlayer(APlayerState* PlayerState) const
{
    if (!PlayerState)
    {
        return nullptr;
    }

    for (const TWeakObjectPtr<AEMRLobbyPlayerSlot>& SlotPtr : LobbySlots)
    {
        AEMRLobbyPlayerSlot* SlotActor = SlotPtr.Get();
        if (SlotActor && SlotActor->GetAssignedPlayerState() == PlayerState)
        {
            return SlotActor;
        }
    }

    return nullptr;
}

int32 AEMRLobbyGameState::GetRegisteredSlotCount() const
{
    return LobbySlots.Num();
}

void AEMRLobbyGameState::RebuildSlotCache()
{
    LobbySlots.Reset();

    if (!GetWorld())
    {
        return;
    }

    for (TActorIterator<AEMRLobbyPlayerSlot> It(GetWorld()); It; ++It)
    {
        LobbySlots.Add(*It);
    }

    SortSlotCache();
}

void AEMRLobbyGameState::SortSlotCache()
{
    LobbySlots.Sort([](const TWeakObjectPtr<AEMRLobbyPlayerSlot>& A, const TWeakObjectPtr<AEMRLobbyPlayerSlot>& B)
    {
        const AEMRLobbyPlayerSlot* SlotA = A.Get();
        const AEMRLobbyPlayerSlot* SlotB = B.Get();

        if (!SlotA || !SlotB)
        {
            return SlotA != nullptr;
        }

        return SlotA->GetSlotIndex() < SlotB->GetSlotIndex();
    });
}
