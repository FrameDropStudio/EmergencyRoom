#pragma once

#include "CoreMinimal.h"
#include "Engine/PrimaryDataAsset.h"
#include "GameplayTagContainer.h"
#include "EMRAutomationScenario.generated.h"

/** Simple description of an exam step the automation harness should validate. */
USTRUCT(BlueprintType)
struct FEMRAutomationExamStep
{
    GENERATED_BODY()

    /** Gameplay tag matching the exam ability/step that should be executed. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="EMR|Automation", meta = (Categories = "GameplayTag"))
    FGameplayTag ExamTag;

    /** Optional number of automation bots allowed to take this exam simultaneously. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="EMR|Automation")
    int32 MaxConcurrentBots = 1;
};

/** High-level scenario definition used by the automation harness to reproduce player flows. */
UCLASS(BlueprintType)
class LOD_API UEMRAutomationScenario : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    /** Identifier used when selecting scenarios from console commands. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="EMR|Automation")
    FGameplayTag ScenarioTag;

    /** Number of full patient loops to simulate before stopping. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="EMR|Automation", meta = (ClampMin = "1"))
    int32 RunsToExecute = 1;

    /** Number of automation drivers that should be spun up for the scenario. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="EMR|Automation", meta = (ClampMin = "1"))
    int32 ExpectedAutomationBots = 1;

    /** Delay between loops to let systems settle. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="EMR|Automation", meta = (ClampMin = "0"))
    float DelayBetweenRuns = 1.0f;

    /** Optional patient category tags used to bias the pool toward the scenario. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="EMR|Automation")
    TArray<FGameplayTag> PatientProfileTags;

    /** Exams to chain when preparing patients inside the harness. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="EMR|Automation")
    TArray<FEMRAutomationExamStep> ExamSteps;
};

