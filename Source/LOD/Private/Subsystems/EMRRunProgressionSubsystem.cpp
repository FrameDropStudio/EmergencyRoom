#include "Subsystems/EMRRunProgressionSubsystem.h"

#include "Data/EMRNightShiftDefinition.h"

UEMRRunProgressionSubsystem::UEMRRunProgressionSubsystem()
{
}

void UEMRRunProgressionSubsystem::CacheFromGameState(const AEMRNightShiftGameState* NightShiftGameState)
{
    if (!NightShiftGameState || !NightShiftGameState->HasAuthority())
    {
        return;
    }

    CachedState.RunPhase = NightShiftGameState->GetRunPhase();
    CachedState.bRunFailed = NightShiftGameState->HasRunFailed();
    CachedState.bDirectorUnlocked = NightShiftGameState->IsFinalMissionUnlocked();
    CachedState.CurrentCycleIndex = NightShiftGameState->GetCurrentCycleIndex();
    CachedState.NightShiftIndexInCycle = NightShiftGameState->GetNightShiftIndexInCycle();
    CachedState.CurrentCycleQuota = NightShiftGameState->GetCurrentCycleQuota();
    CachedState.CurrentCycleStartRevenue = NightShiftGameState->GetCurrentCycleStartRevenue();
    CachedState.CachedTotalRevenue = NightShiftGameState->GetTotalRevenue();
    CachedState.CachedBudget = NightShiftGameState->GetBudget();
    CachedState.RemainingTimeInNightShift = NightShiftGameState->GetRemainingTimeInNightShift();
    CachedState.bIsInNightShiftOvertime = NightShiftGameState->IsInNightShiftOvertime();

    CachedState.CurrentNightShiftDefinition = NightShiftGameState->GetCurrentNightShiftDefinition();

    CachedState.NextNightShiftsAvailable.Reset();
    for (UEMRNightShiftDefinition* NightShift : NightShiftGameState->GetAvailableNextNightShifts())
    {
        CachedState.NextNightShiftsAvailable.Add(NightShift);
    }

    bHasCachedState = true;

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][Subsystem] CacheFromGameState - Phase=%d, Cycle=%d, NightShift=%d"),
        static_cast<int32>(CachedState.RunPhase), CachedState.CurrentCycleIndex, CachedState.NightShiftIndexInCycle);
}


bool UEMRRunProgressionSubsystem::ApplyToGameState(AEMRNightShiftGameState* NightShiftGameState) const
{
    if (!NightShiftGameState || !NightShiftGameState->HasAuthority() || !bHasCachedState)
    {
        return false;
    }

    NightShiftGameState->SetRunPhase(CachedState.RunPhase);
    NightShiftGameState->SetRunFailed(CachedState.bRunFailed);
    NightShiftGameState->SetFinalMissionUnlocked(CachedState.bDirectorUnlocked);

    NightShiftGameState->SetCurrentCycleInfo(CachedState.CurrentCycleIndex, CachedState.CurrentCycleQuota, CachedState.CurrentCycleStartRevenue);
    NightShiftGameState->SetNightShiftIndexInCycle(CachedState.NightShiftIndexInCycle);
    NightShiftGameState->SetTotalRevenue(CachedState.CachedTotalRevenue);
    NightShiftGameState->SetBudget(CachedState.CachedBudget);
    NightShiftGameState->SetRemainingTimeInNightShift(CachedState.RemainingTimeInNightShift);
    NightShiftGameState->SetNightShiftOvertimeActive(CachedState.bIsInNightShiftOvertime);

    UEMRNightShiftDefinition* CurrentNightShift = CachedState.CurrentNightShiftDefinition.LoadSynchronous();
    NightShiftGameState->SetCurrentNightShiftDefinition(CurrentNightShift);

    TArray<UEMRNightShiftDefinition*> NextNightShifts;
    for (const TSoftObjectPtr<UEMRNightShiftDefinition>& Entry : CachedState.NextNightShiftsAvailable)
    {
        if (UEMRNightShiftDefinition* Loaded = Entry.LoadSynchronous())
        {
            NextNightShifts.Add(Loaded);
        }
    }
    NightShiftGameState->SetAvailableNextNightShifts(NextNightShifts);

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
