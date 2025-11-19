#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "EMRExamQueueMappingRow.generated.h"

USTRUCT(BlueprintType)
struct LOD_API FEMRExamQueueMappingRow : public FTableRowBase
{
	GENERATED_BODY()

public:
	/** Root tag of the exam/machine type (e.g. EMR.Machine.XRay). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exam", meta = (Categories = "EMR.Machine"))
	FGameplayTag ExamTag;

	/** Queue tag to apply when patient waits for this exam (e.g. EMR.Patient.Queue.WaitingForXRay). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exam", meta = (Categories = "EMR.Patient.Queue"))
	FGameplayTag QueueTag;

	/** If true, matching uses hierarchical MatchesTag; otherwise tag must match exactly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exam")
	bool bMatchByHierarchy = false;

	/** Optional note for designers/debug. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exam")
	FString Notes;
};

