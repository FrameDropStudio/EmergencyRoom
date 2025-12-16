#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Data/EMRAutomationScenario.h"
#include "EMRAutomationDriverComponent.generated.h"

class AEMRPlayerController;

UENUM(BlueprintType)
enum class EEMRAutomationPhase : uint8
{
    Idle,
    CallingPatient,
    Reception,
    Exams,
    Treatment,
    Exit
};

USTRUCT(BlueprintType)
struct FEMRAutomationRunSnapshot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="EMR|Automation")
    int32 RunIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Automation")
    float StartTime = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Automation")
    float EndTime = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Automation")
    EEMRAutomationPhase LastPhase = EEMRAutomationPhase::Idle;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Automation")
    TArray<FString> Notes;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAutomationRunCompletedSignature, const FEMRAutomationRunSnapshot&, Snapshot);

/**
 * Lightweight automation driver attached to player controllers to replay the critical interactions of a patient run.
 * It intentionally stays data-driven and pushes gameplay events instead of bypassing GAS flows.
 */
UCLASS(ClassGroup=("EMR|Automation"), meta=(BlueprintSpawnableComponent))
class LOD_API UEMRAutomationDriverComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UEMRAutomationDriverComponent();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    /** Configure the driver for a given scenario; resets internal counters and starts ticking. */
    void InitializeFromScenario(const UEMRAutomationScenario& Scenario, int32 InRunCountOverride = INDEX_NONE);

    /** Immediately stops the automation loop. */
    void StopAutomation();

    /** Raised whenever the driver finishes a run. */
    UPROPERTY(BlueprintAssignable, Category="EMR|Automation")
    FAutomationRunCompletedSignature OnRunCompleted;

protected:
    bool CanAutomate() const;
    void StartNextRun();
    void AdvancePhase(EEMRAutomationPhase NextPhase, const FString& Reason);
    void TickPhase(float DeltaSeconds);

    void TrySendGameplayEvent(const FGameplayTag& EventTag, const FString& DebugLabel);

private:
    /** Scenario currently executed by the driver. */
    UPROPERTY()
    TObjectPtr<const UEMRAutomationScenario> ActiveScenario = nullptr;

    UPROPERTY()
    TObjectPtr<AEMRPlayerController> CachedPlayerController = nullptr;

    /** Index of the current automation loop. */
    int32 CurrentRunIndex = 0;

    /** Number of runs the driver must execute; defaults to scenario.RunsToExecute. */
    int32 RunsToExecute = 0;

    /** Local state machine phase. */
    EEMRAutomationPhase CurrentPhase = EEMRAutomationPhase::Idle;

    /** Timestamp when the current run started. */
    float RunStartTime = 0.f;

    /** Timestamp accumulator for phase delays. */
    float PhaseElapsed = 0.f;

    /** Cached snapshot produced when a run completes. */
    FEMRAutomationRunSnapshot CurrentSnapshot;
};

