#include "Subsystems/EMRRunRulesSubsystem.h"

#include "Data/EMRRunRulesData.h"
#include "Framework/EMRAssetManager.h"
#include "Framework/EMRNightShiftGameState.h"

void UEMRRunRulesSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    UEMRAssetManager::Get().LoadRunRulesData(FStreamableDelegate::CreateUObject(this, &ThisClass::OnRunRulesDataLoaded));
}


void UEMRRunRulesSubsystem::InitializeNewRun(AEMRNightShiftGameState* RunState) const
{
    if (!RunState || !RunState->HasAuthority())
    {
        return;
    }

    RunState->SetRunFailed(false);
    RunState->SetFinalMissionUnlocked(false);
    RunState->SetRunPhase(EER_RunPhase::Hub);
    RunState->SetNightShiftIndexInCycle(0);
    RunState->SetCurrentCycleInfo(0, 0.f, RunState->GetTotalRevenue());
}


void UEMRRunRulesSubsystem::ApplyRunRulesData(const UEMRRunRulesData* Data)
{
    if (!Data)
    {
        return;
    }

    NightShiftsPerCycle = FMath::Max(1, Data->NightShiftsPerCycle);
    MaxCycles = FMath::Max(1, Data->MaxCycles);
    DefaultCycleQuotas = Data->DefaultCycleQuotas;
}

void UEMRRunRulesSubsystem::OnRunRulesDataLoaded()
{
    TArray<const UEMRRunRulesData*> LoadedRunRules;
    UEMRAssetManager::Get().CollectLoadedRunRulesData(LoadedRunRules);

    if (LoadedRunRules.Num() > 0)
    {
        ApplyRunRulesData(LoadedRunRules[0]);
    }
}

void UEMRRunRulesSubsystem::SetupCycle(AEMRNightShiftGameState* RunState, int32 CycleIndex) const
{
    if (!RunState || !RunState->HasAuthority())
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunRules] SetupCycle %d"), CycleIndex);

    const float CurrentTotalRevenue = RunState->GetTotalRevenue();

    float CycleQuota = CurrentTotalRevenue + 20000.f * (CycleIndex + 1);
    if (DefaultCycleQuotas.IsValidIndex(CycleIndex))
    {
        CycleQuota = DefaultCycleQuotas[CycleIndex];
    }

    RunState->SetCurrentCycleInfo(CycleIndex, CycleQuota, CurrentTotalRevenue);
    RunState->SetNightShiftIndexInCycle(0);
}

EER_RunPhase UEMRRunRulesSubsystem::HandleNightShiftCompletion(AEMRNightShiftGameState* RunState) const
{
    if (!RunState || !RunState->HasAuthority())
    {
        return EER_RunPhase::RunFinished;
    }

    RunState->SetRunPhase(EER_RunPhase::InterNightShift);
    RunState->SetRemainingTimeInNightShift(0.f);

    const int32 PrevNightShiftIndex = RunState->GetNightShiftIndexInCycle();
    const int32 NewNightShiftIndex = PrevNightShiftIndex + 1;
    RunState->SetNightShiftIndexInCycle(NewNightShiftIndex);

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunRules] NightShift index advanced to %d"), NewNightShiftIndex);

    if (NewNightShiftIndex < NightShiftsPerCycle)
    {
        RunState->SetRunPhase(EER_RunPhase::Hub);
        return EER_RunPhase::Hub;
    }

    RunState->SetRunPhase(EER_RunPhase::EndOfCycle);
    EvaluateEndOfCycle(RunState);
    return RunState->GetRunPhase();
}

void UEMRRunRulesSubsystem::EvaluateEndOfCycle(AEMRNightShiftGameState* RunState) const
{
    if (!RunState || !RunState->HasAuthority())
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunRules] EvaluateEndOfCycle"));

    const int32 CycleIndex = RunState->GetCurrentCycleIndex();
    const float TotalRevenue = RunState->GetTotalRevenue();
    const float CurrentCycleQuota = RunState->GetCurrentCycleQuota();

    if (TotalRevenue < CurrentCycleQuota)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][RunRules] Cycle failed: revenue %.2f / quota %.2f"), TotalRevenue, CurrentCycleQuota);
        HandleRunFailed(RunState);
        return;
    }

    const int32 NextCycleIndex = CycleIndex + 1;

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunRules] Cycle success -> %d"), NextCycleIndex);

    if (NextCycleIndex >= MaxCycles)
    {
        HandleFinalMissionUnlocked(RunState);
        return;
    }

    SetupCycle(RunState, NextCycleIndex);
    RunState->SetRunPhase(EER_RunPhase::Hub);
}

void UEMRRunRulesSubsystem::HandleRunFailed(AEMRNightShiftGameState* RunState) const
{
    if (!RunState || !RunState->HasAuthority())
    {
        return;
    }

    RunState->SetRunFailed(true);
    RunState->SetRunPhase(EER_RunPhase::RunFinished);
}

void UEMRRunRulesSubsystem::HandleFinalMissionUnlocked(AEMRNightShiftGameState* RunState) const
{
    if (!RunState || !RunState->HasAuthority())
    {
        return;
    }

    RunState->SetFinalMissionUnlocked(true);
    RunState->SetRunPhase(EER_RunPhase::MissionFinal);
}

