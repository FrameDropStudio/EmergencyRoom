#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "EMRPlayerSystemGenerics.generated.h"

class UGameplayAbility;
class UGameplayEffect;

UCLASS()
class UEMRPlayerSystemGenerics : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	static FPrimaryAssetType GetPlayerSystemGenericsAssetType();

	
    // Player States
    TSubclassOf<UGameplayEffect> GetPlayerDeathEffect() const { return PlayerDeathEffect; }
    TSubclassOf<UGameplayEffect> GetPlayerExhaustionEffect() const { return PlayerExhaustionEffect; }

    // Rewards
    TSubclassOf<UGameplayEffect> GetExamCompletionRewardEffect() const { return ExamCompletionRewardEffect; }
    TSubclassOf<UGameplayEffect> GetCorrectDiagnosisRewardEffect() const { return CorrectDiagnosisRewardEffect; }

    // Abilities
    const TArray<TSubclassOf<UGameplayAbility>>& GetPlayerAbilities() const { return PlayerAbilities; }

    // Progression
    TObjectPtr<UDataTable> GetPlayerStatsTable() const { return PlayerStatsTable; }
    FCurveTableRowHandle GetExperienceCurve() const { return ExperienceCurve; }
    FCurveTableRowHandle GetReputationCurve() const { return ReputationCurve; }

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Player|States")
    TSubclassOf<UGameplayEffect> PlayerDeathEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Player|States")
    TSubclassOf<UGameplayEffect> PlayerExhaustionEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Player|Rewards")
    TSubclassOf<UGameplayEffect> ExamCompletionRewardEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Player|Rewards")
    TSubclassOf<UGameplayEffect> CorrectDiagnosisRewardEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Player|Abilities", meta = (DisplayName = "Player Abilities (Examine, Diagnose, Treat)"))
    TArray<TSubclassOf<UGameplayAbility>> PlayerAbilities;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Player|Stats")
    TObjectPtr<UDataTable> PlayerStatsTable = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Player|Progression")
    FCurveTableRowHandle ExperienceCurve;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Player|Progression")
    FCurveTableRowHandle ReputationCurve;
};