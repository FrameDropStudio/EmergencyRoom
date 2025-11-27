#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "EMRNightShiftDefinition.h"

#include "EMRNightShiftDifficultyRewards.generated.h"

/** Simple multiplier row keyed by NightShift difficulty tier. */
USTRUCT(BlueprintType)
struct FEMRNightShiftDifficultyRewardRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|NightShift")
    EEMRNightShiftDifficultyTier NightShiftDifficulty = EEMRNightShiftDifficultyTier::Standard;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|NightShift", meta = (ClampMin = "0"))
    float RewardMultiplier = 1.0f;
};

