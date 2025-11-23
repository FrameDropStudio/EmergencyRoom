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
    if (!HasAuthority())
    {
        return;
    }

    if (!SelectedNightShift)
    {
        UE_LOG(LogTemp, Warning, TEXT("[HubGameMode] Selection rejetée : NightShiftDefinition invalide."));
        return;
    }

    AEMRRunGameState* RunGameState = GetRunGameState();
    if (!RunGameState)
    {
        return;
    }

    const TArray<UEMRNightShiftDefinition*>& OfferedNightShifts = RunGameState->GetAvailableNextNightShifts();
    if (!OfferedNightShifts.Contains(SelectedNightShift))
    {
        UE_LOG(LogTemp, Warning, TEXT("[HubGameMode] Selection rejetée : %s n'est pas dans l'offre courante."), *SelectedNightShift->GetName());
        return;
    }

    RunGameState->SetCurrentNightShiftDefinition(SelectedNightShift);

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->SetPendingNightShiftForTravel(SelectedNightShift);
        ProgressionSubsystem->CacheFromGameState(GetRunGameState());
    }

    // Level travel is still handled externally (blueprint or travel helper).
}
