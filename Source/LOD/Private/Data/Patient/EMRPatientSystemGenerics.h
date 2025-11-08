#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "EMRPatientSystemGenerics.generated.h"


class UGameplayAbility;
class UGameplayEffect;

UCLASS()
class UEMRPatientSystemGenerics : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	static FPrimaryAssetType GetPatientSystemGenericsAssetType();
	
    // Death & Critical States
    TSubclassOf<UGameplayEffect> GetPatientDeathEffect() const { return PatientDeathEffect; }
    TSubclassOf<UGameplayEffect> GetPatientCriticalEffect() const { return PatientCriticalEffect; }

    // Patience System
    TSubclassOf<UGameplayEffect> GetPatienceDecayEffect() const { return PatienceDecayEffect; }
    TSubclassOf<UGameplayEffect> GetPatienceLostOnMistakeEffect() const { return PatienceLostOnMistakeEffect; }

    // Global Patient Effects
    const TArray<TSubclassOf<UGameplayEffect>>& GetGlobalPatientEffects() const { return GlobalPatientEffects; }
    const TArray<TSubclassOf<UGameplayEffect>>& GetNewPatientEffects() const { return NewPatientEffects; }

    // Common Patient Abilities
    const TArray<TSubclassOf<UGameplayAbility>>& GetCommonPatientAbilities() const { return CommonPatientAbilities; }

    // Modifiers & Curves
    TObjectPtr<UDataTable> GetGameplayContextModifiers() const { return GameplayContextModifiersTable; }
    FCurveTableRowHandle GetPatienceDifficultyCurve() const { return PatienceDifficultyCurve; }

	
private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Death")
    TSubclassOf<UGameplayEffect> PatientDeathEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Death")
    TSubclassOf<UGameplayEffect> PatientCriticalEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Patience")
    TSubclassOf<UGameplayEffect> PatienceDecayEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Patience")
    TSubclassOf<UGameplayEffect> PatienceLostOnMistakeEffect;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Effects")
    TArray<TSubclassOf<UGameplayEffect>> GlobalPatientEffects;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Effects")
    TArray<TSubclassOf<UGameplayEffect>> NewPatientEffects;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Abilities")
    TArray<TSubclassOf<UGameplayAbility>> CommonPatientAbilities;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Modifiers", meta = (DisplayName = "Gameplay Context Modifiers (Difficulty, Events)"))
    TObjectPtr<UDataTable> GameplayContextModifiersTable = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient|Difficulty")
    FCurveTableRowHandle PatienceDifficultyCurve;
};