#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "EMRTreatmentMappingRow.generated.h"

class UGameplayEffect;

USTRUCT(BlueprintType)
struct LOD_API FEMRTreatmentMappingRow : public FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treatment", meta = (Categories = "EMR.Abilities.Treatment"))
	FGameplayTag TreatmentTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treatment", meta = (Categories = "EMR.Patient.Pathology"))
	FGameplayTag PathologyTag;

	/** Optional gameplay effect to apply when resolving this treatment-pathology pair. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treatment")
	TSoftClassPtr<UGameplayEffect> EffectClass;

	/** Optional cue triggered when the treatment succeeds (EMR.Treatment.Oral.*). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Treatment", meta = (Categories = "EMR.Treatment.Oral"))
	FGameplayTag CueTag;
};

