#include "Framework/EMRLobbyGameMode.h"

#include "Framework/EMRLobbyGameState.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h"

AEMRLobbyGameMode::AEMRLobbyGameMode()
{
    GameStateClass = AEMRLobbyGameState::StaticClass();
    bUseSeamlessTravel = true;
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
        AssignSlotsForExistingPlayers();
        TryAssignPendingPlayers();
    }

    // Invite code generation now happens in the lobby session subsystem after session creation.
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

bool AEMRLobbyGameMode::StartLobbyGame()
{
    if (!HasAuthority())
    {
        return false;
    }

    return TravelToHubLevel();
}

bool AEMRLobbyGameMode::KickLobbyPlayer(APlayerState* TargetPlayerState)
{
    if (!HasAuthority() || !TargetPlayerState)
    {
        return false;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    APlayerController* TargetController = nullptr;
    for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
    {
        APlayerController* Controller = It->Get();
        if (Controller && Controller->PlayerState == TargetPlayerState)
        {
            TargetController = Controller;
            break;
        }
    }

    if (!TargetController)
    {
        return false;
    }

    if (AEMRFrontendLobbyPlayerController* LobbyController = Cast<AEMRFrontendLobbyPlayerController>(TargetController))
    {
        if (AEMRLobbyGameState* LobbyGameState = GetLobbyGameState())
        {
            LobbyGameState->ClearSlotForPlayer(TargetPlayerState);
        }

        if (APawn* TargetPawn = TargetController->GetPawn())
        {
            TargetController->UnPossess();
            TargetPawn->Destroy();
        }

        LobbyController->Client_HandleKickedFromLobby();
        return true;
    }

    return false;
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

void AEMRLobbyGameMode::AssignSlotsForExistingPlayers()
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

    for (APlayerState* PlayerState : LobbyGameState->PlayerArray)
    {
        if (!PlayerState)
        {
            continue;
        }

        if (LobbyGameState->FindSlotForPlayer(PlayerState))
        {
            RemovePendingPlayerState(PlayerState);
            continue;
        }

        if (!LobbyGameState->AssignSlotToPlayer(PlayerState))
        {
            PendingPlayerStates.AddUnique(PlayerState);
            continue;
        }

        RemovePendingPlayerState(PlayerState);
    }
}

bool AEMRLobbyGameMode::TravelToHubLevel()
{
    if (HubLevel.IsNull())
    {
        UE_LOG(LogTemp, Warning, TEXT("[LobbyGameMode] TravelToHubLevel aborted: HubLevel is null"));
        return false;
    }

    const FSoftObjectPath LevelPath = HubLevel.ToSoftObjectPath();
    const FString LevelLongName = LevelPath.GetLongPackageName();
    if (LevelLongName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[LobbyGameMode] TravelToHubLevel aborted: invalid HubLevel"));
        return false;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    const FString SanitizedLevelLongName = UWorld::RemovePIEPrefix(LevelLongName);
    const FString ClientTravelURL = SanitizedLevelLongName;
    const FString ServerTravelURL = SanitizedLevelLongName.Contains(TEXT("?"))
        ? SanitizedLevelLongName + TEXT("&listen")
        : SanitizedLevelLongName + TEXT("?listen");

    // NOTE: Do not call ClientTravel on connected clients here. ServerTravel will migrate them automatically.
    // Calling ClientTravel in parallel can cause net driver/world teardown issues (Fatal World Leaks).

    const bool bWasSeamless = bUseSeamlessTravel;
    if (World->WorldType == EWorldType::PIE)
    {
        bUseSeamlessTravel = false;
    }

    World->ServerTravel(ServerTravelURL, true);
    bUseSeamlessTravel = bWasSeamless;
    return true;
}

void AEMRLobbyGameMode::NotifyControllersOfPendingTravel(const FString& TravelURL)
{
    // Deprecated: Travel is driven by ServerTravel. Kept as a hook for future UI-only notifications.
    // Intentionally does not call ClientTravel.
    (void)TravelURL;
}
