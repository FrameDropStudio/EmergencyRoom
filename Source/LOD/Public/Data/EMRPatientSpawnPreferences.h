#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "EMRNightShiftDefinition.h"

#include "EMRPatientSpawnPreferences.generated.h"

USTRUCT(BlueprintType)
struct FEMRPatientSpawnPreferenceRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Spawn")
    EEMRNightShiftDifficultyTier NightShiftDifficulty = EEMRNightShiftDifficultyTier::Standard;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Spawn", meta = (Categories = "EMR.Patient.Difficulty"))
    FGameplayTagContainer PreferredPatientDifficulties;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Spawn", meta = (ClampMin = "1.0", ClampMax = "10.0"))
    float MatchingDifficultyWeightBonus = 2.0f;
};
