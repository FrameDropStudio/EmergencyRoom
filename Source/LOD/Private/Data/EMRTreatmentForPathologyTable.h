#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataTable.h"
#include "EMRTreatmentForPathologyTable.generated.h"

USTRUCT(BlueprintType)
struct LOD_API FEMRTreatmentForPathologyRow : public FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "EMR")
	FGameplayTag Pathology;

	UPROPERTY(EditDefaultsOnly, Category = "EMR")
	FGameplayTagContainer Treatments;
};

