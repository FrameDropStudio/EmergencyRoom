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

    if (HasAuthority())
    {
        // Keep subsystem cache in sync when opening the hub level.
        SyncRunStateToSubsystem();
    }
}

void AEMRHubGameMode::Server_StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift)
{
    Super::Server_StartNightShiftFromSelection(SelectedNightShift);

    if (!HasAuthority() || !SelectedNightShift)
    {
        return;
    }

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->SetPendingNightShiftForTravel(SelectedNightShift);
        ProgressionSubsystem->CacheFromGameState(GetRunGameState());
    }

    // Level travel is still handled externally (blueprint or travel helper).
}
