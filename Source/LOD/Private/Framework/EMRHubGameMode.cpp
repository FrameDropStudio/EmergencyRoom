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
        // Log the current state for debugging (no need to sync again, already done before travel)
        if (AEMRRunGameState* RunGS = GetRunGameState())
        {
            const TArray<UEMRNightShiftDefinition*> AvailableNightShifts = RunGS->GetAvailableNextNightShifts();
            UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] BeginPlay - GameState has %d available NightShifts"),
                AvailableNightShifts.Num());
        }
    }
}
