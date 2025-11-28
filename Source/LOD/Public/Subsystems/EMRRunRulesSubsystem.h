#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Framework/EMRNightShiftGameState.h"
#include "EMRRunRulesSubsystem.generated.h"

class AEMRNightShiftGameState;
class UEMRRunRulesData;

/**
 * Authority-only subsystem that centralizes the run rules shared across Hub and NightShift maps.
 * Lives for the lifetime of the GameInstance so GameModes can query the same rule owner after travels.
 */
UCLASS()
class LOD_API UEMRRunRulesSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    /** Prepare a new run with clean state. */
    void InitializeNewRun(AEMRNightShiftGameState* RunState) const;

    /** Configure quotas and indices for a given cycle. */
    void SetupCycle(AEMRNightShiftGameState* RunState, int32 CycleIndex) const;

    /**
     * Handle state transitions after a NightShift ends.
     * Returns the resulting run phase to help callers decide what to do next.
     */
    EER_RunPhase HandleNightShiftCompletion(AEMRNightShiftGameState* RunState) const;

    /** Evaluate if the current cycle succeeds or fails and update the run state accordingly. */
    void EvaluateEndOfCycle(AEMRNightShiftGameState* RunState) const;

    int32 GetNightShiftsPerCycle() const { return NightShiftsPerCycle; }
    int32 GetMaxCycles() const { return MaxCycles; }

private:
    void ApplyRunRulesData(const UEMRRunRulesData* Data);
    void OnRunRulesDataLoaded();

    void HandleRunFailed(AEMRNightShiftGameState* RunState) const;
    void HandleFinalMissionUnlocked(AEMRNightShiftGameState* RunState) const;

private:
    /** Optional data asset providing designer-editable run rules. */
    UPROPERTY(EditDefaultsOnly, Category="EMR|Config")
    TSoftObjectPtr<UEMRRunRulesData> RunRulesData;

    /** Number of NightShifts that compose a cycle. */
    UPROPERTY(VisibleDefaultsOnly, Category="EMR|Config")
    int32 NightShiftsPerCycle = 1;

    /** Total number of cycles before the final mission is unlocked. */
    UPROPERTY(VisibleDefaultsOnly, Category="EMR|Config")
    int32 MaxCycles = 3;

    /** Default cycle quotas for the run. */
    UPROPERTY(VisibleDefaultsOnly, Category="EMR|Config")
    TArray<float> DefaultCycleQuotas;
};

