#pragma once

#include "CoreMinimal.h"
#include "Data/EMRNightShiftDefinition.h"
#include "EMRDifficultyTuningData.generated.h"

/** Simple map wrapper to expose scalar tuning values per NightShift difficulty. */
USTRUCT(BlueprintType)
struct FEMRDifficultyScalarMap
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    TMap<EEMRNightShiftDifficultyTier, float> Values;

    float GetValue(const EEMRNightShiftDifficultyTier Difficulty, const float DefaultValue = 1.0f) const
    {
        if (const float* FoundValue = Values.Find(Difficulty))
        {
            return *FoundValue;
        }

        return DefaultValue;
    }
};

/**
 * Global tuning asset to centralize per-difficulty scalars.
 * Replaces integer-indexed curves for coarse tuning (spawn, patience drain, rewards...).
 */
UCLASS(BlueprintType)
class LOD_API UEMRDifficultyTuningData : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    virtual FPrimaryAssetId GetPrimaryAssetId() const override;
    static FPrimaryAssetType GetDifficultyTuningAssetType();

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetSpawnRateMultiplier(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return SpawnRateMultipliers.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetPatienceDrainMultiplier(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return PatienceDrainMultipliers.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetRewardMultiplier(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return RewardMultipliers.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetPlayerCountMultiplier(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return PlayerCountMultipliers.GetValue(Difficulty, 1.0f);
    }

    /** Difficulty -> spawn rate multiplier (applied on top of curves). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap SpawnRateMultipliers;

    /** Difficulty -> patience drain multiplier (baseline before overtime). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap PatienceDrainMultipliers;

    /** Difficulty -> reward multiplier (replaces curve/table usage for discrete tiers). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap RewardMultipliers;

    /** Difficulty -> player-count spawn multiplier (replaces integer-indexed curves). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap PlayerCountMultipliers;
};

