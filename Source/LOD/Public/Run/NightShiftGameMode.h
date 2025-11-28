#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NightShiftGameMode.generated.h"

class AEMRPatient;
class UEMRNightShiftDefinition;
class AEMRRunGameState;
class UEMRRunProgressionSubsystem;
class UEMRNightShiftSpawnSubsystem;
class UEMRPatientPoolSubsystem;
class UEMRExamQueueSubsystem;
class UEMRTreatmentSubsystem;
class AEMRPlayerController;
class UWorld;

/** GameMode used during NightShifts (objectives, overtime, extraction). */
UCLASS()
class LOD_API ANightShiftGameMode : public AGameModeBase
{
        GENERATED_BODY()

public:
        ANightShiftGameMode();

        virtual void BeginPlay() override;

        UFUNCTION(BlueprintCallable, Category="EMR|Server")
        void NotifyNightShiftFinished();

        void HandleNightShiftOvertimeStarted();
        void HandlePatientOutOfPatience(AEMRPatient* Patient);

        float GetPatienceReputationPenalty() const { return PatienceReputationPenalty; }

protected:
        AEMRRunGameState* GetRunGameState() const;
        UEMRRunProgressionSubsystem* GetRunProgressionSubsystem() const;
        void SyncRunStateToSubsystem();

        bool TravelToHubLevel();
        void NotifyControllersOfPendingTravel(const FString& TravelURL);

        void HandleNightShiftFinished();
        void EvaluateEndOfCycle();
        void HandleRunFailed();
        void HandleFinalMissionUnlocked();
        void HandleRestoredRunState();

        void StartNightShiftRuntimeSystems(UEMRNightShiftDefinition* NightShiftDefinition);
        void ApplyReputationPenaltyForPatientLeaving(AEMRPatient* Patient);

        void SetupCycle(int32 CycleIndex);

        /*-------------------------------------------------
            Data & configuration
        --------------------------------------------------*/

        /** Hub map to load after a NightShift ends. Falls back to GameDefaultMap when unset. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        TSoftObjectPtr<UWorld> HubLevel;

        UPROPERTY(EditDefaultsOnly, Category="EMR|Patients")
        TSubclassOf<AEMRPatient> DefaultPatientBlueprintClass;

        /** Number of NightShifts that compose a cycle. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        int32 NightShiftsPerCycle = 3;

        /** Total number of cycles before the final mission is unlocked. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        int32 MaxCycles = 3;

        /** Default cycle quotas for the run. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
        TArray<float> DefaultCycleQuotas;

        /** Flat reputation loss applied when a patient leaves due to zero patience. */
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Economy")
        float PatienceReputationPenalty = 5.f;
};

