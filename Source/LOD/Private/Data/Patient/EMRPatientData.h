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
struct FER_AttributeValue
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
	const TArray<FER_AttributeValue>& GetDefaultVitalStats() const { return DefaultVitalStats; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TArray<TSubclassOf<UGameplayAbility>> GetStartupAbilities() const { return StartupAbilities; }

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TArray<TSubclassOf<UGameplayEffect>> GetStartupEffects() const { return StartupEffects; }
	
	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TSubclassOf<UGameplayEffect> GetInitializationEffectClass() const { return InitializationEffectClass; }
	
	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TSubclassOf<UGameplayEffect> GetPhaseEffect(FGameplayTag PhaseTag) const;

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TSubclassOf<UGameplayEffect> GetQueueEffect(FGameplayTag QueueTag) const;

	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TSoftObjectPtr<UDataTable> GetExamQueueMappingTable() const { return ExamQueueMappingTable; }
	
	UFUNCTION(BlueprintPure, Category = "EMR|Patient")
	TSoftObjectPtr<UDataTable> GetTreatmentMappingTable() const { return TreatmentMappingTable; }

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Patient")
	TSubclassOf<UGameplayEffect> AddTagsToPatientEffect;
	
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
	TArray<FER_AttributeValue> DefaultVitalStats;

	UPROPERTY(EditAnywhere, Category = "EMR|GAS")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditAnywhere, Category = "EMR|GAS")
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS", meta = (Categories = "EMR.Patient.Phase"))
	TMap<FGameplayTag, TSubclassOf<UGameplayEffect>> PhaseEffectsMap;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS", meta = (Categories = "EMR.Patient.Queue"))
	TMap<FGameplayTag, TSubclassOf<UGameplayEffect>> QueueEffectsMap;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS", meta = (DisplayName = "Initialization Effect Class"))
	TSubclassOf<UGameplayEffect> InitializationEffectClass;

	// Mapping used by treatment gameplay abilities.
	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	TSoftObjectPtr<UDataTable> TreatmentMappingTable;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Data", meta = (RowType = "FEMRExamQueueMappingRow"))
	TSoftObjectPtr<UDataTable> ExamQueueMappingTable = nullptr;
};
