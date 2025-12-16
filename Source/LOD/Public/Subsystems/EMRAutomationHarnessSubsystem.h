#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/EMRAutomationScenario.h"
#include "Components/EMRAutomationDriverComponent.h"
#include "EMRAutomationHarnessSubsystem.generated.h"

class AEMRPlayerController;

USTRUCT(BlueprintType)
struct FEMRAutomationReportRow
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="EMR|Automation")
    int32 RunIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Automation")
    float DurationSeconds = 0.f;

    UPROPERTY(BlueprintReadOnly, Category="EMR|Automation")
    FString Notes;
};

/**
 * Authority-only harness that spins automation drivers on player controllers and aggregates their reports.
 */
UCLASS()
class LOD_API UEMRAutomationHarnessSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Entry point for console commands to start an automation scenario. */
    UFUNCTION(Exec)
    void StartAutomationRun(const FString& ScenarioId = TEXT(""));

    /** Flushes accumulated reports to disk. */
    UFUNCTION(Exec)
    void DumpAutomationReport();

private:
    void AttachDriversToControllers(const UEMRAutomationScenario& Scenario);
    void HandleDriverCompleted(const FEMRAutomationRunSnapshot& Snapshot);
    void SaveReportToDisk(const FString& ReportContent) const;

private:
    /** Default scenario to use when none is provided via command line. */
    UPROPERTY(EditDefaultsOnly, Category="EMR|Automation")
    TSoftObjectPtr<UEMRAutomationScenario> DefaultScenario;

    /** Weak reference to all drivers created for the last run. */
    UPROPERTY()
    TArray<TWeakObjectPtr<UEMRAutomationDriverComponent>> ActiveDrivers;

    /** Cached report rows since the last dump. */
    UPROPERTY()
    TArray<FEMRAutomationReportRow> ReportRows;
};

