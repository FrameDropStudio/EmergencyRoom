#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EMRNightShiftGameMode.generated.h"

class AEMRPatient;
class UEMRNightShiftDefinition;
class AEMRNightShiftGameState;
class UEMRRunProgressionSubsystem;
class UEMRRunRulesSubsystem;
class UEMRNightShiftSpawnSubsystem;
class UEMRPatientPoolSubsystem;
class UEMRExamQueueSubsystem;
class UEMRTreatmentSubsystem;
class AEMRPlayerController;
class UWorld;
struct FOnAttributeChangeData;

/** GameMode used during NightShifts (objectives, overtime, extraction). */
UCLASS()
class LOD_API AEMRNightShiftGameMode : public AGameModeBase
{
        GENERATED_BODY()

public:
    AEMRNightShiftGameMode();

    virtual void BeginPlay() override;
    bool ShouldUseSeamlessTravel() const;

    UFUNCTION(BlueprintCallable, Category="EMR|Server")
    void NotifyNightShiftFinished();

    void HandleNightShiftOvertimeStarted();
    void HandlePatientOutOfPatience(AEMRPatient* Patient);

    float GetPatienceReputationPenalty() const { return PatienceReputationPenalty; }

protected:
    AEMRNightShiftGameState* GetNightShiftGameState() const;
    UEMRRunProgressionSubsystem* GetRunProgressionSubsystem() const;
    UEMRRunRulesSubsystem* GetRunRulesSubsystem() const;
    void SyncRunStateToSubsystem();

    void RegisterReputationListener();
    void HandleTeamReputationChanged(const FOnAttributeChangeData& Data);
    void HandleNightShiftFailureByReputation();

    bool TravelToHubLevel();
    void NotifyControllersOfPendingTravel(const FString& TravelURL);

    void HandleNightShiftFinished();
    void HandleRestoredRunState();

    void StartNightShiftRuntimeSystems(UEMRNightShiftDefinition* NightShiftDefinition);
    void ApplyReputationPenaltyForPatientLeaving(AEMRPatient* Patient);
    void BuildAndPublishNightShiftSummary();

    /*-------------------------------------------------
        Data & configuration
    --------------------------------------------------*/

    /** Hub map to load after a NightShift ends. Falls back to GameDefaultMap when unset. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    TSoftObjectPtr<UWorld> HubLevel;

    UPROPERTY(EditDefaultsOnly, Category="EMR|Patients")
    TSubclassOf<AEMRPatient> DefaultPatientBlueprintClass;

    /** Flat reputation loss applied when a patient leaves due to zero patience. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Economy")
    float PatienceReputationPenalty = 5.f;

private:
    UPROPERTY()
    mutable TWeakObjectPtr<UEMRRunRulesSubsystem> RunRulesSubsystem;

    FDelegateHandle TeamReputationChangedHandle;
	
    bool bNightShiftEndedByReputation = false;
};
