#include "Automation/EMRGauntletController.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"

UEMRGauntletController::UEMRGauntletController()
    : bIssuedSelection(false)
    , bRequestedFinish(false)
{
}

void UEMRGauntletController::OnClientStarted(uint32 ClientId)
{
    Super::OnClientStarted(ClientId);

    UE_LOG(LogTemp, Log, TEXT("[Gauntlet] Client %u started"), ClientId);
}

void UEMRGauntletController::TickTest(float DeltaTime)
{
    Super::TickTest(DeltaTime);

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    // Trigger NightShift selection once the hub is loaded
    if (!bIssuedSelection)
    {
        if (World->Exec(World, TEXT("EMR_Test_SelectNightShiftByIndex 0")))
        {
            bIssuedSelection = true;
            UE_LOG(LogTemp, Log, TEXT("[Gauntlet] Selection command issued"));
        }
    }

    // Ask the GameMode to finish the NightShift once we are inside it
    if (bIssuedSelection && !bRequestedFinish)
    {
        if (World->Exec(World, TEXT("EMR_Test_LogRunState")))
        {
            // Use a follow-up command to finish the shift once runtime systems are active
            World->Exec(World, TEXT("EMR_Test_FinishNightShift"));
            bRequestedFinish = true;
            UE_LOG(LogTemp, Log, TEXT("[Gauntlet] Finish command issued"));
        }
    }
}
#endif
