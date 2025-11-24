#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EMRGameMode.generated.h"


class UEMRNightShiftDefinition;
class AEMRRunGameState;
class AEMRPlayerController;
class UEMRRunProgressionSubsystem;
class UEMRPatientPoolSubsystem;
/**
 * Main GameMode orchestrating the whole run:
 * - cycles, nightshift, quotas
 * - transitions between hub and hospital levels
 * - nightshift selection in the hub
 */
UCLASS()
class LOD_API AEMRGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
    AEMRGameMode();

	/*-------------------------------------------------
	   Public API (server-side)
	   Typically called from PC/Blueprint to drive the flow.
	 --------------------------------------------------*/

    /**
     * Ask the GameMode to start a NightShift using the selected definition.
     * This MUST be called on the server (e.g. from a Server RPC on PlayerController).
     */
    UFUNCTION(BlueprintCallable, Category="EMR|Server")
    virtual void Server_StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift);

	
	/**
	 * Notify the GameMode that the current NightShift is finished.
	 * This should be called by the hospital-level logic (timer expired, win/lose condition, etc.).
	 */
    // Function removed until end-of-night logic is wired for Blueprints.

	

protected:
    virtual void BeginPlay() override;

    AEMRRunGameState* GetRunGameState() const;

    UEMRRunProgressionSubsystem* GetRunProgressionSubsystem() const;

    /** Sync the authoritative GameState to the persistence subsystem. */
    void SyncRunStateToSubsystem();

	
	/*-------------------------------------------------
        Data & configuration
    --------------------------------------------------*/

    /**
     * Pool of NightShift definitions (contracts) that can be offered to the players
     * in the hub. You can fill this in the default GameMode asset.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    TArray<TSoftObjectPtr<UEMRNightShiftDefinition>> NightShiftDefinitionsPool;


    // How many NightShifts are offered to the players at once.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    int32 NightShiftsOfferedPerSelection = 3;

    /**
     * Number of NightShifts that compose a cycle (e.g. 3 NightShifts per cycle by default).
     * This is used to decide when to evaluate the quota and transition to the next cycle.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    int32 NightShiftsPerCycle = 3;

    /**
     * Total number of cycles before the final mission is unlocked.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    int32 MaxCycles = 3;

	
    /**
     * Default cycle quotas for the run.
     * Provide as many entries as you have cycles (MaxCycles). Missing entries will be extrapolated.
     * Example for 3 cycles: [15000, 40000, 80000]
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    TArray<float> DefaultCycleQuotas;

	
    //This can be overridden per NightShift via UEMRNightShiftDefinition::ExpectedDurationSeconds,but acts as a fallback.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    float DefaultNightShiftDurationSeconds = 600.f;

    /**
     * Avoid immediately re-offering the same NightShifts between two consecutive selections.
     * If true, the previous selection is blacklisted when generating the next one (unless not enough
     * NightShifts exist to fill the offer).
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    bool bAvoidRepeatingLastSelection = true;

    /**
     * Initial size for the patient pool when a run begins. Can be adjusted at runtime when a NightShift starts.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Patients")
    int32 InitialPatientPoolSize = 12;

	
    /*-------------------------------------------------
        Internal helpers (server only)
    --------------------------------------------------*/

    /** Initialize a brand-new run (cycle 0, NightShift 0, quotas, etc.). */
    void StartNewRun();

    /** Initialize data for the given cycle (quota, start revenue, NightShift index). */
    void SetupCycle(int32 CycleIndex);

    /** Build the list of available NightShifts for the next selection in the hub. */
    void PrepareNextNightShiftSelection();

    void StartNightShift(UEMRNightShiftDefinition* NightShiftDefinition);

    bool TravelToNightShiftLevel(UEMRNightShiftDefinition* NightShiftDefinition);

    void NotifyControllersOfPendingTravel(const FString& TravelURL);

    void HandleNightShiftFinished();

    void EvaluateEndOfCycle();

    void HandleRunFailed();

    void HandleFinalMissionUnlocked();

    void HandleRestoredRunState();

    void StartNightShiftRuntimeSystems(UEMRNightShiftDefinition* NightShiftDefinition);

private:
    /** Cache of the last NightShift selection (not replicated). Used to avoid immediate re-rolls. */
    TArray<TWeakObjectPtr<UEMRNightShiftDefinition>> LastNightShiftSelection;
};
