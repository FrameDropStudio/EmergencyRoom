#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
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

/** Map wrapper to expose player-count based tuning values. */
USTRUCT(BlueprintType)
struct FEMRPlayerCountScalarMap
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    TMap<int32, float> Values;

    /** Returns the value for the closest lower-or-equal player count, or DefaultValue if none is defined. */
    float GetValue(const int32 PlayerCount, const float DefaultValue = 1.0f) const
    {
        float BestValue = DefaultValue;
        int32 BestKey = TNumericLimits<int32>::Min();

        for (const TPair<int32, float>& Entry : Values)
        {
            if (Entry.Key <= PlayerCount && Entry.Key > BestKey)
            {
                BestKey = Entry.Key;
                BestValue = Entry.Value;
            }
        }

        return BestValue;
    }
};

/** Map wrapper to expose spawn weights per patient severity. */
USTRUCT(BlueprintType)
struct FEMRPatientSeverityWeightMap
{
    GENERATED_BODY();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty", meta = (Categories = "EMR.Patient.Severity"))
    TMap<FGameplayTag, float> Values;

    float GetValue(const FGameplayTag& PatientSeverity, const float DefaultValue = 1.0f) const
    {
        if (const float* FoundValue = Values.Find(PatientSeverity))
        {
            return *FoundValue;
        }

        return DefaultValue;
    }
};

/** Map wrapper to expose per-patient-severity reward values. */
USTRUCT(BlueprintType)
struct FEMRPatientSeverityRewardMap
{
    GENERATED_BODY();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty", meta = (Categories = "EMR.Patient.Severity"))
    TMap<FGameplayTag, float> Values;

    float GetValue(const FGameplayTag& PatientSeverity, const float DefaultValue = 0.0f) const
    {
        if (const float* FoundValue = Values.Find(PatientSeverity))
        {
            return *FoundValue;
        }

        return DefaultValue;
    }
};

/** Map wrapper to expose per-patient-severity scalar values (e.g., patience). */
USTRUCT(BlueprintType)
struct FEMRPatientSeverityScalarMap
{
    GENERATED_BODY();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty", meta = (Categories = "EMR.Patient.Severity"))
    TMap<FGameplayTag, float> Values;

    float GetValue(const FGameplayTag& PatientSeverity, const float DefaultValue = 0.0f) const
    {
        if (const float* FoundValue = Values.Find(PatientSeverity))
        {
            return *FoundValue;
        }

        return DefaultValue;
    }
};

/** Map wrapper to expose spawn weights per NightShift difficulty and patient severity. */
USTRUCT(BlueprintType)
struct FEMRNightShiftPatientWeightMap
{
    GENERATED_BODY();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    TMap<EEMRNightShiftDifficultyTier, FEMRPatientSeverityWeightMap> Values;

    float GetValue(const EEMRNightShiftDifficultyTier NightShiftDifficulty, const FGameplayTag& PatientSeverity, const float DefaultValue = 1.0f) const
    {
        if (const FEMRPatientSeverityWeightMap* DifficultyWeights = Values.Find(NightShiftDifficulty))
        {
            return DifficultyWeights->GetValue(PatientSeverity, DefaultValue);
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
    float GetBaseSpawnRatePerSecond() const { return BaseSpawnRatePerSecond; }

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
    float GetPatientReputationPenalty(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return PatientReputationPenalties.GetValue(Difficulty, DefaultPatientReputationPenalty);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetMissingRequiredExamMoneyPenalty(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return MissingRequiredExamMoneyPenalties.GetValue(Difficulty, 0.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetMissingRequiredExamReputationPenalty(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return MissingRequiredExamReputationPenalties.GetValue(Difficulty, 0.0f);
    }



    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetPlayerCountMultiplier(const int32 PlayerCount) const
    {
        return PlayerCountMultipliers.GetValue(PlayerCount, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetPatientSpawnWeight(const EEMRNightShiftDifficultyTier NightShiftDifficulty, const FGameplayTag& PatientSeverity) const
    {
        return PatientSpawnWeights.GetValue(NightShiftDifficulty, PatientSeverity, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetOvertimeSpawnRateScalar(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return OvertimeSpawnRateScalars.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetOvertimePatienceDrainScalar(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return OvertimePatienceDrainScalars.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetPatientMoneyReward(const FGameplayTag& PatientSeverity) const
    {
        return PatientMoneyRewards.GetValue(PatientSeverity, 0.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetPatientReputationReward(const FGameplayTag& PatientSeverity) const
    {
        return PatientReputationRewards.GetValue(PatientSeverity, 0.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetPatientInitialPatience(const FGameplayTag& PatientSeverity) const
    {
        return PatientInitialPatience.GetValue(PatientSeverity, DefaultPatientInitialPatience);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetCTScanBarSpeedMultiplier(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return CTScanBarSpeedMultipliers.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetCTScanToleranceScalar(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return CTScanToleranceScalars.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetUltrasoundStepSizeScalar(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return UltrasoundStepSizeScalars.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetUltrasoundToleranceScalar(const EEMRNightShiftDifficultyTier Difficulty) const
    {
        return UltrasoundToleranceScalars.GetValue(Difficulty, 1.0f);
    }

    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    const UCurveFloat* GetOvertimeDifficultyCurve() const { return OvertimeDifficultyCurve; }

    /** Difficulty -> spawn rate multiplier (applied on top of curves). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap SpawnRateMultipliers;

    /** Difficulty -> patience drain multiplier (baseline before overtime). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap PatienceDrainMultipliers;

    /** Difficulty -> reward multiplier (replaces curve/table usage for discrete tiers). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap RewardMultipliers;

    /** Difficulty -> reputation penalty when a patient leaves without treatment. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap PatientReputationPenalties;

    /** Difficulty -> money penalty when a patient reaches treatment with missing required exams. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap MissingRequiredExamMoneyPenalties;

    /** Difficulty -> reputation penalty when a patient reaches treatment with missing required exams. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap MissingRequiredExamReputationPenalties;



    /** Baseline penalty used when no difficulty-specific value is provided. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty", meta = (ClampMin = "0.0"))
    float DefaultPatientReputationPenalty = 5.0f;

    /** Baseline spawn rate per second before difficulty/player modifiers. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty", meta = (ClampMin = "0.0"))
    float BaseSpawnRatePerSecond = 0.0f;

    /** PlayerCount -> spawn multiplier (replaces integer-indexed curves). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRPlayerCountScalarMap PlayerCountMultipliers;

    /** NightShift difficulty -> patient severity spawn weighting map. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRNightShiftPatientWeightMap PatientSpawnWeights;

    /** NightShift difficulty -> overtime spawn rate penalty. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap OvertimeSpawnRateScalars;

    /** NightShift difficulty -> overtime patience drain penalty. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRDifficultyScalarMap OvertimePatienceDrainScalars;

    /** Patient severity -> full money reward. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRPatientSeverityRewardMap PatientMoneyRewards;

    /** Patient severity -> full reputation reward. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRPatientSeverityRewardMap PatientReputationRewards;

    /** Patient severity -> initial patience value. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRPatientSeverityScalarMap PatientInitialPatience;

    /** Baseline patience used when no severity-specific value is provided. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty", meta = (ClampMin = "0.0"))
    float DefaultPatientInitialPatience = 0.0f;

    /** NightShift difficulty -> CT scan bar speed multiplier. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|CTScan")
    FEMRDifficultyScalarMap CTScanBarSpeedMultipliers;

    /** NightShift difficulty -> CT scan hit tolerance scalar (1 = base tolerance). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|CTScan")
    FEMRDifficultyScalarMap CTScanToleranceScalars;

    /** NightShift difficulty -> ultrasound slider step-size scalar (1 = base step). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Ultrasound")
    FEMRDifficultyScalarMap UltrasoundStepSizeScalars;

    /** NightShift difficulty -> ultrasound tolerance scalar (1 = base tolerance). */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty|Ultrasound")
    FEMRDifficultyScalarMap UltrasoundToleranceScalars;

    /** Curve defining how overtime intensity scales over time. Value is multiplied by the per-feature scalars. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    TObjectPtr<UCurveFloat> OvertimeDifficultyCurve = nullptr;
};

