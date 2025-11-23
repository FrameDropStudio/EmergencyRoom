#include "Framework/EMRHubGameMode.h"

#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRHubGameState.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"

AEMRHubGameMode::AEMRHubGameMode()
{
    GameStateClass = AEMRHubGameState::StaticClass();
}

void AEMRHubGameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Log, TEXT("[HubGameMode] BeginPlay - HasAuthority: %s"), HasAuthority() ? TEXT("YES") : TEXT("NO"));

    if (HasAuthority())
    {
        // Keep subsystem cache in sync when opening the hub level.
        SyncRunStateToSubsystem();

        // Log the current state for debugging
        if (AEMRRunGameState* RunGS = GetRunGameState())
        {
            UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] BeginPlay - GameState has %d available NightShifts"),
                RunGS->GetAvailableNextNightShifts().Num());
        }
    }
}

void AEMRHubGameMode::Server_StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift)
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] Server_StartNightShiftFromSelection called"));

    if (!HasAuthority())
    {
        return;
    }

    if (!SelectedNightShift)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][HubGameMode] Selection rejected: null definition"));
        return;
    }

    AEMRRunGameState* RunGameState = GetRunGameState();
    if (!RunGameState)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][HubGameMode] No RunGameState"));
        return;
    }

    const TArray<UEMRNightShiftDefinition*>& OfferedNightShifts = RunGameState->GetAvailableNextNightShifts();
    if (!OfferedNightShifts.Contains(SelectedNightShift))
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][HubGameMode] Selection rejected: %s not in offers"), *SelectedNightShift->GetName());
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] Selection accepted: %s"), *SelectedNightShift->GetName());
    RunGameState->SetCurrentNightShiftDefinition(SelectedNightShift);

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] Caching state before travel"));
        ProgressionSubsystem->SetPendingNightShiftForTravel(SelectedNightShift);
        ProgressionSubsystem->CacheFromGameState(GetRunGameState());
    }

    const bool bTravelTriggered = TravelToNightShiftLevel(SelectedNightShift);
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] TravelToNightShiftLevel result: %s"), bTravelTriggered ? TEXT("Success") : TEXT("Failed"));
}
