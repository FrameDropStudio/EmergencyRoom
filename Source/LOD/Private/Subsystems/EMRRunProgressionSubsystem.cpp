#include "Subsystems/EMRRunProgressionSubsystem.h"

#include "Data/EMRNightShiftDefinition.h"

UEMRRunProgressionSubsystem::UEMRRunProgressionSubsystem()
{
}

void UEMRRunProgressionSubsystem::CacheFromGameState(const AEMRRunGameState* RunGameState)
{
    if (!RunGameState || !RunGameState->HasAuthority())
    {
        return;
    }

    CachedState.RunPhase = RunGameState->GetRunPhase();
    CachedState.bRunFailed = RunGameState->HasRunFailed();
    CachedState.bDirectorUnlocked = RunGameState->IsFinalMissionUnlocked();
    CachedState.CurrentCycleIndex = RunGameState->GetCurrentCycleIndex();
    CachedState.NightShiftIndexInCycle = RunGameState->GetNightShiftIndexInCycle();
    CachedState.CurrentCycleQuota = RunGameState->GetCurrentCycleQuota();
    CachedState.CurrentCycleStartRevenue = RunGameState->GetCurrentCycleStartRevenue();
    CachedState.RemainingTimeInNightShift = RunGameState->GetRemainingTimeInNightShift();

    CachedState.CurrentNightShiftDefinition = RunGameState->GetCurrentNightShiftDefinition();

    CachedState.NextNightShiftsAvailable.Reset();
    for (UEMRNightShiftDefinition* NightShift : RunGameState->GetAvailableNextNightShifts())
    {
        CachedState.NextNightShiftsAvailable.Add(NightShift);
    }

    bHasCachedState = true;
}


bool UEMRRunProgressionSubsystem::ApplyToGameState(AEMRRunGameState* RunGameState) const
{
    if (!RunGameState || !RunGameState->HasAuthority() || !bHasCachedState)
    {
        return false;
    }

    RunGameState->SetRunPhase(CachedState.RunPhase);
    RunGameState->SetRunFailed(CachedState.bRunFailed);
    RunGameState->SetFinalMissionUnlocked(CachedState.bDirectorUnlocked);

    RunGameState->SetCurrentCycleInfo(CachedState.CurrentCycleIndex, CachedState.CurrentCycleQuota, CachedState.CurrentCycleStartRevenue);
    RunGameState->SetNightShiftIndexInCycle(CachedState.NightShiftIndexInCycle);
    RunGameState->SetRemainingTimeInNightShift(CachedState.RemainingTimeInNightShift);

    UEMRNightShiftDefinition* CurrentNightShift = CachedState.CurrentNightShiftDefinition.LoadSynchronous();
    RunGameState->SetCurrentNightShiftDefinition(CurrentNightShift);

    TArray<UEMRNightShiftDefinition*> NextNightShifts;
    for (const TSoftObjectPtr<UEMRNightShiftDefinition>& Entry : CachedState.NextNightShiftsAvailable)
    {
        if (UEMRNightShiftDefinition* Loaded = Entry.LoadSynchronous())
        {
            NextNightShifts.Add(Loaded);
        }
    }
    RunGameState->SetAvailableNextNightShifts(NextNightShifts);

    return true;
}


void UEMRRunProgressionSubsystem::ResetCachedState()
{
    CachedState = FEMRRunProgressionState();
    bHasCachedState = false;
    PendingNightShiftForTravel.Reset();
}


void UEMRRunProgressionSubsystem::SetPendingNightShiftForTravel(UEMRNightShiftDefinition* NightShift)
{
    PendingNightShiftForTravel = NightShift;
}


void UEMRRunProgressionSubsystem::ClearPendingNightShiftForTravel()
{
    PendingNightShiftForTravel.Reset();
}


void UEMRRunProgressionSubsystem::GetCachedNextNightShifts(TArray<UEMRNightShiftDefinition*>& OutNightShifts) const
{
    OutNightShifts.Reset();

    if (!bHasCachedState)
    {
        return;
    }

    for (const TSoftObjectPtr<UEMRNightShiftDefinition>& Entry : CachedState.NextNightShiftsAvailable)
    {
        if (UEMRNightShiftDefinition* Loaded = Entry.LoadSynchronous())
        {
            OutNightShifts.Add(Loaded);
        }
    }
}
