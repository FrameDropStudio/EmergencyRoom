#pragma once

#include "CoreMinimal.h"
#include "Data/EMRNightShiftDefinition.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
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
class UEMRSpecialEventDefinition;
class UWorld;
struct FOnAttributeChangeData;
class UEMRLobbyCharacterCatalog;

USTRUCT()
struct FEMRSpecialEventRuntimeState
{
    GENERATED_BODY()

    bool bScheduled = false;
    bool bHasAlertStarted = false;
    bool bHasEventStarted = false;
    bool bHasEventEnded = false;

    FName EventId = NAME_None;
    float AlertStartSeconds = 0.0f;
    float EventStartSeconds = 0.0f;
    float EventEndSeconds = 0.0f;

    float EffectiveSpawnRateMultiplier = 1.0f;

    FTimerHandle AlertTimerHandle;
    FTimerHandle StartTimerHandle;
    FTimerHandle EndTimerHandle;
};

/** GameMode used during NightShifts (objectives, overtime, extraction). */
UCLASS()
class LOD_API AEMRNightShiftGameMode : public AGameModeBase
{
        GENERATED_BODY()

public:
    AEMRNightShiftGameMode();

    virtual void BeginPlay() override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    bool ShouldUseSeamlessTravel() const;

    virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;

    UFUNCTION(BlueprintCallable, Category="EMR|Server")
    void NotifyNightShiftFinished();

    /** Test hook used by automation/MCP scenarios to deterministically trigger the reputation-failure branch. */
    UFUNCTION(BlueprintCallable, Category="EMR|Tests")
    void ForceNightShiftFailureByReputationForTests();

    /** Test hook used by automation/MCP scenarios to remove long finish delays. */
    UFUNCTION(BlueprintCallable, Category="EMR|Tests")
    void SetNightShiftEndDelayForTests(float NewDelaySeconds);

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

    void BeginNightShiftFinish();
    void CompleteNightShiftFinish();
    void HandleNightShiftFinished();
    void HandleRestoredRunState();

    void StartNightShiftRuntimeSystems(UEMRNightShiftDefinition* NightShiftDefinition);
    void ApplyReputationPenaltyForPatientLeaving(AEMRPatient* Patient);
    const UEMRDifficultyTuningData* GetDifficultyTuning() const;
    void BuildAndPublishNightShiftSummary();
    bool IsSpecialEventDifficultyEligible(EEMRNightShiftDifficultyTier DifficultyTier) const;
    void ScheduleSpecialEvent(UEMRNightShiftDefinition* NightShiftDefinition);
    void ClearSpecialEventRuntimeState();
    void HandleSpecialEventAlertStarted();
    void HandleSpecialEventStarted();
    void HandleSpecialEventEnded();
    void ApplySpecialEventRuntimeEffects(const FEMRNightShiftSpecialEventDefinition& EventDefinition);
    void ClearSpecialEventRuntimeEffects();
    void CollectConfiguredSpecialEvents(TArray<const UEMRSpecialEventDefinition*>& OutSpecialEvents) const;
    const UEMRSpecialEventDefinition* SelectSpecialEventForNightShift(const UEMRNightShiftDefinition& NightShiftDefinition) const;

    /*-------------------------------------------------
        Data & configuration
    --------------------------------------------------*/

    /** Hub map to load after a NightShift ends. Falls back to GameDefaultMap when unset. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    TSoftObjectPtr<UWorld> HubLevel;

    UPROPERTY(EditDefaultsOnly, Category="EMR|NightShift", meta = (ClampMin = "0.0"))
    float NightShiftEndDelaySeconds = 10.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Players")
    TSoftObjectPtr<UEMRLobbyCharacterCatalog> PlayerCharacterCatalog;

    UPROPERTY(EditDefaultsOnly, Category="EMR|Patients")
    TSubclassOf<AEMRPatient> DefaultPatientBlueprintClass;

private:
    const UEMRLobbyCharacterCatalog* GetPlayerCharacterCatalog() const;

    UPROPERTY()
    mutable TWeakObjectPtr<UEMRRunRulesSubsystem> RunRulesSubsystem;

    UPROPERTY()
    mutable TWeakObjectPtr<const UEMRDifficultyTuningData> CachedDifficultyTuning;

    UPROPERTY()
    mutable TWeakObjectPtr<const UEMRLobbyCharacterCatalog> CachedPlayerCharacterCatalog;

    FDelegateHandle TeamReputationChangedHandle;
	
    bool bNightShiftEndedByReputation = false;
    bool bNightShiftFinishPending = false;
    FTimerHandle NightShiftEndDelayHandle;
    FEMRSpecialEventRuntimeState SpecialEventRuntimeState;
    TWeakObjectPtr<const UEMRNightShiftDefinition> ActiveNightShiftForSpecialEvent;
    TWeakObjectPtr<const UEMRSpecialEventDefinition> ActiveSpecialEventDefinition;
};
