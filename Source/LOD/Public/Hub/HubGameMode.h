#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HubGameMode.generated.h"

class AEMRPatient;
class UEMRNightShiftDefinition;
class AEMRRunGameState;
class UEMRRunProgressionSubsystem;
class UEMRPatientPoolSubsystem;
class AEMRPlayerController;
class UWorld;

/**
 * GameMode used in the Hub level to manage the run loop (cycle setup, mission selection,
 * travel to NightShift levels).
 */
UCLASS()
class LOD_API AHubGameMode : public AGameModeBase
{
        GENERATED_BODY()

public:
        AHubGameMode();

        virtual void BeginPlay() override;

        /** Ask the GameMode to start a NightShift using the selected definition. */
        UFUNCTION(BlueprintCallable, Category="EMR|Server")
        void StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift);

protected:
        AEMRRunGameState* GetRunGameState() const;
        UEMRRunProgressionSubsystem* GetRunProgressionSubsystem() const;
        void SyncRunStateToSubsystem();

        void StartNewRun();
        void SetupCycle(int32 CycleIndex);

        /** Build the list of available NightShifts for the next selection in the hub. */
        void PrepareNextNightShiftSelection();

        void StartNightShift(UEMRNightShiftDefinition* NightShiftDefinition);
        bool TravelToNightShiftLevel(UEMRNightShiftDefinition* NightShiftDefinition);
        void NotifyControllersOfPendingTravel(const FString& TravelURL);

        void HandleRestoredRunState();

        /*-------------------------------------------------
            Data & configuration
        --------------------------------------------------*/

        /** Pool of NightShift definitions (contracts) that can be offered to the players in the hub. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        TArray<TSoftObjectPtr<UEMRNightShiftDefinition>> NightShiftDefinitionsPool;

        /** Hub offers this many NightShifts per selection. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        int32 NightShiftsOfferedPerSelection = 3;

        /** Number of NightShifts that compose a cycle. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        int32 NightShiftsPerCycle = 3;

        /** Total number of cycles before the final mission is unlocked. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        int32 MaxCycles = 3;

        /** Default cycle quotas for the run. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        TArray<float> DefaultCycleQuotas;

        /** Default NightShift duration when not specified on the definition. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        float DefaultNightShiftDurationSeconds = 600.f;

        /** Avoid immediately re-offering the same NightShifts between two consecutive selections. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        bool bAvoidRepeatingLastSelection = true;

        /** Initial size for the patient pool when a run begins. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Patients")
        int32 InitialPatientPoolSize = 12;

        UPROPERTY(EditDefaultsOnly, Category="EMR|Patients")
        TSubclassOf<AEMRPatient> DefaultPatientBlueprintClass;

private:
        /** Cache of the last NightShift selection (not replicated). Used to avoid immediate re-rolls. */
        TArray<TWeakObjectPtr<UEMRNightShiftDefinition>> LastNightShiftSelection;
};

