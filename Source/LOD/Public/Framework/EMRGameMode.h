
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EMRGameMode.generated.h"


class UEMRNightShiftDefinition;
class AEMRRunGameState;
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
	UFUNCTION(BlueprintCallable, Category="Run|Server")
	void Server_StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift);

	
	/**
	 * Notify the GameMode that the current NightShift is finished.
	 * This should be called by the hospital-level logic (timer expired, win/lose condition, etc.).
	 */
	UFUNCTION(BlueprintCallable, Category="Run|Server")
	void Server_NotifyNightShiftFinished();

	

protected:
	virtual void BeginPlay() override;

	AEMRRunGameState* GetRunGameState() const;

	
	/*-------------------------------------------------
        Data & configuration
    --------------------------------------------------*/

    /**
     * Pool of NightShift definitions (contracts) that can be offered to the players
     * in the hub. You can fill this in the default GameMode asset.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Run|Config")
    TArray<TSoftObjectPtr<UEMRNightShiftDefinition>> NightShiftDefinitionsPool;

	
    // How many NightShifts are offered to the players at once.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Run|Config")
    int32 NightShiftsOfferedPerSelection = 3;

	
    /**
     * Default cycle quotas for the run.
     * For a 3-cycle run, you typically want 3 entries.
     * Example: [15000, 40000, 80000]
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Run|Config")
    TArray<float> DefaultCycleQuotas;

	
    //This can be overridden per NightShift via UEMRNightShiftDefinition::ExpectedDurationSeconds,but acts as a fallback.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Run|Config")
    float DefaultNightShiftDurationSeconds = 600.f;

	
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

	
    // Called when a NightShift has finished (time elapsed or custom condition).
    void HandleNightShiftFinished();

    /**
     * Evaluate end of cycle:
     * - check TotalRevenue vs CurrentCycleQuota
     * - either fail run or advance to next cycle / mission final
     */
    void EvaluateEndOfCycle();

    void HandleRunFailed();

    /** Handle the moment when 3 cycles are completed and the final mission is unlocked. */
    void HandleFinalMissionUnlocked();
	
};

