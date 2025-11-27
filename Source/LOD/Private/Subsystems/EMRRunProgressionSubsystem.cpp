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
    CachedState.CachedTotalRevenue = RunGameState->GetTotalRevenue();
    CachedState.CachedBudget = RunGameState->GetBudget();
    CachedState.RemainingTimeInNightShift = RunGameState->GetRemainingTimeInNightShift();
    CachedState.bIsInNightShiftOvertime = RunGameState->IsInNightShiftOvertime();

    CachedState.CurrentNightShiftDefinition = RunGameState->GetCurrentNightShiftDefinition();

    CachedState.NextNightShiftsAvailable.Reset();
    const TArray<UEMRNightShiftDefinition*> AvailableNightShifts = RunGameState->GetAvailableNextNightShifts();
    for (UEMRNightShiftDefinition* NightShift : AvailableNightShifts)
    {
        CachedState.NextNightShiftsAvailable.Add(NightShift);
    }

    bHasCachedState = true;

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][Subsystem] CacheFromGameState - Phase=%d, Cycle=%d, NightShift=%d"),
        static_cast<int32>(CachedState.RunPhase), CachedState.CurrentCycleIndex, CachedState.NightShiftIndexInCycle);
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
    RunGameState->SetTotalRevenue(CachedState.CachedTotalRevenue);
    RunGameState->SetBudget(CachedState.CachedBudget);
    RunGameState->SetRemainingTimeInNightShift(CachedState.RemainingTimeInNightShift);
    RunGameState->SetNightShiftOvertimeActive(CachedState.bIsInNightShiftOvertime);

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

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][Subsystem] ApplyToGameState - Restoring Phase=%d"), static_cast<int32>(CachedState.RunPhase));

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

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][Subsystem] PendingNightShift set to %s"), NightShift ? *NightShift->GetName() : TEXT("nullptr"));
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
