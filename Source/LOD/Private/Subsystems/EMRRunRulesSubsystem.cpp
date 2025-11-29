#include "Subsystems/EMRRunRulesSubsystem.h"

#include "Data/EMRRunRulesData.h"
#include "Framework/EMRAssetManager.h"
#include "Framework/EMRNightShiftGameState.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"


void UEMRRunRulesSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

	UEMRAssetManager& AssetManager = UEMRAssetManager::Get();
	AssetManager.LoadPatients(FStreamableDelegate());
	AssetManager.LoadShopItems(FStreamableDelegate());
	AssetManager.LoadEconomySystemGenerics(FStreamableDelegate());
	AssetManager.LoadRunRulesData(FStreamableDelegate());
	AssetManager.LoadSubsystemConfig(FStreamableDelegate());
	
    const TCHAR* NetModeString = TEXT("Unknown");
    if (UWorld* World = GetWorld())
    {
        switch (World->GetNetMode())
        {
        case NM_Client:
            NetModeString = TEXT("Client");
            break;
        case NM_DedicatedServer:
            NetModeString = TEXT("DedicatedServer");
            break;
        case NM_ListenServer:
            NetModeString = TEXT("ListenServer");
            break;
        case NM_Standalone:
            NetModeString = TEXT("Standalone");
            break;
        default:
            break;
        }
    }
	

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunRules] Initialize - NetMode=%s"), NetModeString);
}


void UEMRRunRulesSubsystem::InitializeNewRun(AEMRNightShiftGameState* RunState)
{
    if (!RunState || !RunState->HasAuthority())
    {
        return;
    }

	ApplyRunRulesData();
	
    RunState->SetRunFailed(false);
    RunState->SetFinalMissionUnlocked(false);
    RunState->SetRunPhase(EER_RunPhase::Hub);
    RunState->SetNightShiftIndexInCycle(0);
    RunState->SetCurrentCycleInfo(0, 0.f, RunState->GetTotalRevenue());
}


void UEMRRunRulesSubsystem::ApplyRunRulesData()
{
    TArray<const UEMRRunRulesData*> LoadedRunRules;
    const bool bHadLoadedAssets = UEMRAssetManager::Get().CollectLoadedRunRulesData(LoadedRunRules);

    const UEMRRunRulesData* RunRulesData = nullptr;
    if (LoadedRunRules.Num() > 0)
    {
        RunRulesData = LoadedRunRules[0];
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[NightShiftFlow][RunRules] ApplyRunRulesData - Loaded=%d bHadLoadedAssets=%s"),
        LoadedRunRules.Num(),
        bHadLoadedAssets ? TEXT("true") : TEXT("false"));

    if (RunRulesData)
    {
        NightShiftsPerCycle = FMath::Max(1, RunRulesData->NightShiftsPerCycle);
        MaxCycles = FMath::Max(1, RunRulesData->MaxCycles);
        DefaultCycleQuotas = RunRulesData->DefaultCycleQuotas;

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[NightShiftFlow][RunRules] Loaded data asset %s - NightShiftsPerCycle=%d MaxCycles=%d DefaultQuotas=%d"),
            *RunRulesData->GetName(),
            NightShiftsPerCycle,
            MaxCycles,
            DefaultCycleQuotas.Num());
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[NightShiftFlow][RunRules] No RunRulesData loaded yet - keeping defaults (Quotas=%d)"),
            DefaultCycleQuotas.Num());
    }
}


void UEMRRunRulesSubsystem::SetupCycle(AEMRNightShiftGameState* RunState, int32 CycleIndex) const
{
    if (!RunState || !RunState->HasAuthority())
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunRules] SetupCycle %d"), CycleIndex);

    const int32 PreviousCycleIndex = RunState->GetCurrentCycleIndex();
    const bool bCycleChanged = PreviousCycleIndex != CycleIndex;

    if (bCycleChanged)
    {
        UE_LOG(
            LogTemp,
            Log,
            TEXT("[NightShiftFlow][RunRules] Cycle index changed from %d to %d"),
            PreviousCycleIndex,
            CycleIndex);
    }

    const float CurrentTotalRevenue = RunState->GetTotalRevenue();

    float CycleQuota = CurrentTotalRevenue + 20000.f * (CycleIndex + 1);
    if (DefaultCycleQuotas.IsValidIndex(CycleIndex))
    {
        CycleQuota = DefaultCycleQuotas[CycleIndex];
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[NightShiftFlow][RunRules] SetupCycle %d using quota %.2f (HasDefault=%s)"),
        CycleIndex,
        CycleQuota,
        DefaultCycleQuotas.IsValidIndex(CycleIndex) ? TEXT("true") : TEXT("false"));

    UEMRRunProgressionSubsystem* ProgressionSubsystem = nullptr;
    if (UWorld* World = RunState->GetWorld())
    {
        if (UGameInstance* GameInstance = World->GetGameInstance())
        {
            ProgressionSubsystem = GameInstance->GetSubsystem<UEMRRunProgressionSubsystem>();
        }
    }

    if (ProgressionSubsystem)
    {
        ProgressionSubsystem->CommitCycleSetup(RunState, CycleIndex, CycleQuota);
        return;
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
