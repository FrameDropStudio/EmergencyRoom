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
class UEMRDifficultyTuningData;
class UWorld;
struct FOnAttributeChangeData;
class UEMRLobbyCharacterCatalog;

/** GameMode used during NightShifts (objectives, overtime, extraction). */
UCLASS()
class LOD_API AEMRNightShiftGameMode : public AGameModeBase
{
        GENERATED_BODY()

public:
    AEMRNightShiftGameMode();

    virtual void BeginPlay() override;
    bool ShouldUseSeamlessTravel() const;

    virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;

    UFUNCTION(BlueprintCallable, Category="EMR|Server")
    void NotifyNightShiftFinished();

    void HandleNightShiftOvertimeStarted();
    void HandlePatientOutOfPatience(AEMRPatient* Patient);

    float GetPatienceReputationPenalty() const;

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
    const UEMRDifficultyTuningData* GetDifficultyTuning() const;
    void BuildAndPublishNightShiftSummary();

    /*-------------------------------------------------
        Data & configuration
    --------------------------------------------------*/

    /** Hub map to load after a NightShift ends. Falls back to GameDefaultMap when unset. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    TSoftObjectPtr<UWorld> HubLevel;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Players")
    TSoftObjectPtr<UEMRLobbyCharacterCatalog> PlayerCharacterCatalog;

    UPROPERTY(EditDefaultsOnly, Category="EMR|Patients")
    TSubclassOf<AEMRPatient> DefaultPatientBlueprintClass;

private:
    UPROPERTY()
    mutable TWeakObjectPtr<UEMRRunRulesSubsystem> RunRulesSubsystem;

    UPROPERTY()
    mutable TWeakObjectPtr<const UEMRDifficultyTuningData> CachedDifficultyTuning;

    FDelegateHandle TeamReputationChangedHandle;
	
    bool bNightShiftEndedByReputation = false;
};
