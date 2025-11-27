// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "EMRPatientData.generated.h"

class UGameplayEffect;
class UGameplayAbility;

USTRUCT(BlueprintType)
struct FEMRAttributeValue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Attribute")
	FGameplayAttribute Attribute;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Attribute")
	float Value = 0.0f;
};



UCLASS()
class LOD_API UEMRPatientData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	static FPrimaryAssetType GetPatientAssetType();
	
	
	// Identity Getters
	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	FText GetFullName() const { return FullName; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	int32 GetAge() const { return Age; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	FGameplayTag GetBloodType() const { return BloodType; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	FGameplayTag GetParticularity() const { return Type; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	FGameplayTag GetDifficultyTier() const { return DifficultyTier; }

    UFUNCTION(BlueprintPure, Category = "EMR|Patient")
    float GetFullMoneyReward() const { return FullMoneyReward; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	float GetFullReputationReward() const { return FullReputationReward; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	float GetSpawnWeight() const { return SpawnWeight; }

	// Medical Getters
	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	FGameplayTagContainer GetPathologies() const { return Pathologies; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	FGameplayTagContainer GetSymptoms() const { return Symptoms; }

	
	// Visual Getters
	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TSoftObjectPtr<UTexture2D> GetPortrait() const { return Portrait; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TSoftObjectPtr<USkeletalMesh> GetCharacterMesh() const { return CharacterMesh; }

	// GAS Getters
	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	const TArray<FEMRAttributeValue>& GetDefaultVitalStats() const { return InitialVitalStats; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TArray<TSubclassOf<UGameplayAbility>> GetStartupAbilities() const { return StartupAbilities; }

        UFUNCTION(BlueprintPure, Category = "EMR|Patient")
        TArray<TSubclassOf<UGameplayEffect>> GetStartupEffects() const { return StartupEffects; }

        UFUNCTION(BlueprintPure, Category = "EMR|Patient")
        TSubclassOf<UGameplayEffect> GetInitializationEffect() const { return InitPatientEffect; }

        UFUNCTION(BlueprintPure, Category = "EMR|Patient")
        TSubclassOf<UGameplayEffect> GetAddTagToPatientEffect() const { return AddTagToPatientEffect; }

        UFUNCTION(BlueprintPure, Category = "EMR|Patient")
        TSubclassOf<UGameplayEffect> GetPatienceDrainEffect() const { return PatienceDrainEffect; }

	
private:
	// Identity
	UPROPERTY(EditAnywhere, Category = "EMR|Identity")
	FText FullName;

	UPROPERTY(EditAnywhere, Category = "EMR|Identity")
	int32 Age;

	UPROPERTY(EditAnywhere, Category = "EMR|Identity", meta = (Categories = "EMR.Patient.BloodType"))
	FGameplayTag BloodType;

	UPROPERTY(EditAnywhere, Category = "EMR|Identity", meta = (Categories = "EMR.Patient.Type"))
	FGameplayTag Type;

	UPROPERTY(EditAnywhere, Category = "EMR|Identity", meta = (Categories = "EMR.Patient.Difficulty"))
	FGameplayTag DifficultyTier;

    UPROPERTY(EditAnywhere, Category = "EMR|Economy", meta = (ClampMin = "0"))
    float FullMoneyReward = 0.f;

	UPROPERTY(EditAnywhere, Category = "EMR|Economy", meta = (ClampMin = "0"))
	float FullReputationReward = 0.f;

	/** Spawn weight for this patient. Higher weight = more likely to spawn. */
	UPROPERTY(EditAnywhere, Category = "EMR|Spawning", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float SpawnWeight = 1.0f;


	// Medical
	UPROPERTY(EditAnywhere, Category = "EMR|Medical", meta = (Categories = "EMR.Patient.Pathology"))
	FGameplayTagContainer Pathologies;

	UPROPERTY(EditAnywhere, Category = "EMR|Medical", meta = (Categories = "EMR.Patient.Symptom"))
	FGameplayTagContainer Symptoms;
	

	// Visual
	UPROPERTY(EditAnywhere, Category = "EMR|Visual")
	TSoftObjectPtr<UTexture2D> Portrait;

	UPROPERTY(EditAnywhere, Category = "EMR|Visual")
	TSoftObjectPtr<USkeletalMesh> CharacterMesh;


	// GAS
	UPROPERTY(EditAnywhere, Category = "EMR|GAS")
	TArray<FEMRAttributeValue> InitialVitalStats;

	UPROPERTY(EditAnywhere, Category = "EMR|GAS")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditAnywhere, Category = "EMR|GAS")
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;
	
        UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS", meta = (DisplayName = "Effect to initialize Patient Initial stats"))
        TSubclassOf<UGameplayEffect> InitPatientEffect;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
        TSubclassOf<UGameplayEffect> AddTagToPatientEffect;

        /** GameplayEffect driving patience drain over time. Its level is scaled by the overtime multiplier. */
        UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
        TSubclassOf<UGameplayEffect> PatienceDrainEffect;
};
