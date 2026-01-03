#include "Framework/EMRLobbyGameMode.h"

#include "Framework/EMRLobbyGameState.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Subsystems/EMRLobbyInviteCodeSubsystem.h"

AEMRLobbyGameMode::AEMRLobbyGameMode()
{
    GameStateClass = AEMRLobbyGameState::StaticClass();
}

void AEMRLobbyGameMode::BeginPlay()
{
    Super::BeginPlay();

    if (!HasAuthority())
    {
        return;
    }

    if (AEMRLobbyGameState* LobbyGameState = GetLobbyGameState())
    {
        LobbyGameState->OnLobbySlotRegistered.AddUObject(this, &AEMRLobbyGameMode::HandleLobbySlotRegistered);
    }

    if (UEMRLobbyInviteCodeSubsystem* InviteCodeSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRLobbyInviteCodeSubsystem>() : nullptr)
    {
        const FString NewCode = InviteCodeSubsystem->GenerateInviteCode();
        if (!NewCode.IsEmpty() && InviteCodeSubsystem->UpdateSessionInviteCode(NewCode))
        {
            if (AEMRLobbyGameState* LobbyGameState = GetLobbyGameState())
            {
                LobbyGameState->SetLobbyInviteCode(NewCode);
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[LobbyGameMode] Failed to generate or update invite code."));
        }
    }
}

void AEMRLobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    if (!HasAuthority() || !NewPlayer)
    {
        return;
    }

    APlayerState* PlayerState = NewPlayer->PlayerState;
    if (!PlayerState)
    {
        UE_LOG(LogTemp, Warning, TEXT("[LobbyGameMode] PostLogin - PlayerState missing for %s"), *GetNameSafe(NewPlayer));
        return;
    }

    if (AEMRLobbyGameState* LobbyGameState = GetLobbyGameState())
    {
        if (!LobbyGameState->AssignSlotToPlayer(PlayerState))
        {
            PendingPlayerStates.AddUnique(PlayerState);
        }
    }
}

void AEMRLobbyGameMode::Logout(AController* Exiting)
{
    APlayerState* PlayerState = Exiting ? Exiting->PlayerState : nullptr;

    if (HasAuthority() && PlayerState)
    {
        RemovePendingPlayerState(PlayerState);
        if (AEMRLobbyGameState* LobbyGameState = GetLobbyGameState())
        {
            LobbyGameState->ClearSlotForPlayer(PlayerState);
        }
    }

    Super::Logout(Exiting);
}

AEMRLobbyGameState* AEMRLobbyGameMode::GetLobbyGameState() const
{
    return GetGameState<AEMRLobbyGameState>();
}

void AEMRLobbyGameMode::HandleLobbySlotRegistered(AEMRLobbyPlayerSlot* SlotActor)
{
    if (!HasAuthority() || !SlotActor)
    {
        return;
    }

    TryAssignPendingPlayers();
}

void AEMRLobbyGameMode::RemovePendingPlayerState(APlayerState* PlayerState)
{
    if (!PlayerState)
    {
        return;
    }

    PendingPlayerStates.Remove(PlayerState);
}

void AEMRLobbyGameMode::TryAssignPendingPlayers()
{
    if (!HasAuthority())
    {
        return;
    }

    AEMRLobbyGameState* LobbyGameState = GetLobbyGameState();
    if (!LobbyGameState)
    {
        return;
    }

    for (int32 Index = PendingPlayerStates.Num() - 1; Index >= 0; --Index)
    {
        APlayerState* PlayerState = PendingPlayerStates[Index].Get();
        if (!PlayerState)
        {
            PendingPlayerStates.RemoveAt(Index);
            continue;
        }

        if (LobbyGameState->AssignSlotToPlayer(PlayerState))
        {
            PendingPlayerStates.RemoveAt(Index);
        }
    }
}
