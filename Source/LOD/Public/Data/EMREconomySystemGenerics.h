#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"

#include "EMREconomySystemGenerics.generated.h"

class UGameplayEffect;

UCLASS()
class UEMREconomySystemGenerics : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	static FPrimaryAssetType GetEconomySystemGenericsAssetType();
	
    // Currency Effects
    TSubclassOf<UGameplayEffect> GetSpendMoneyEffect() const { return SpendMoneyEffect; }
    TSubclassOf<UGameplayEffect> GetGrantMoneyEffect() const { return GrantMoneyEffect; }
    TSubclassOf<UGameplayEffect> GetRefundEffect() const { return RefundEffect; }

    // Reward Effects
    TSubclassOf<UGameplayEffect> GetPatientCompletionRewardEffect() const { return PatientCompletionRewardEffect; }
    TSubclassOf<UGameplayEffect> GetPerfectExamBonusEffect() const { return PerfectExamBonusEffect; }
	
    // Economy Curves
    FCurveTableRowHandle GetEarningsMultiplierCurve() const { return EarningsMultiplierCurve; }
    FCurveTableRowHandle GetDiscountCurve() const { return DiscountCurve; }

	FGameplayTag GetCostSetByCallerTag() const { return CostSetByCallerTag; }

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Economy|Currency")
    TSubclassOf<UGameplayEffect> SpendMoneyEffect;

	UPROPERTY(EditDefaultsOnly, Category="EMR|Economy")
	FGameplayTag CostSetByCallerTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Economy|Currency")
    TSubclassOf<UGameplayEffect> GrantMoneyEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Economy|Currency")
    TSubclassOf<UGameplayEffect> RefundEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Economy|Rewards")
    TSubclassOf<UGameplayEffect> PatientCompletionRewardEffect;
	
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Economy|Rewards")
    TSubclassOf<UGameplayEffect> PerfectExamBonusEffect;
	
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Economy|Progression")
    FCurveTableRowHandle EarningsMultiplierCurve;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Economy|Progression")
    FCurveTableRowHandle DiscountCurve;
};