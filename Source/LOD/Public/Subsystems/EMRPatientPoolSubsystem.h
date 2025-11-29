#pragma once

#include "CoreMinimal.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Subsystems/WorldSubsystem.h"

#include "EMRPatientPoolSubsystem.generated.h"

class AEMRPatient;
class UEMRNightShiftDefinition;
class UEMRPatientData;
class UDataTable;
class UEMRDifficultyTuningData;

USTRUCT(BlueprintType)
struct FEMRPatientPoolDebugInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Spawn")
    int32 TargetPoolSize = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Spawn")
    int32 InactivePatients = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Spawn")
    int32 ActiveTrackedPatients = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Spawn")
    int32 CachedPatientData = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Spawn")
    FString PatientClassName;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Spawn")
    FString CurrentNightShiftName;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Spawn")
    FString SpawnPreferencesTableName;
};

/**
 * Pool of patient actors that keeps a stable set of instances alive across a run.
 */
UCLASS()
class LOD_API UEMRPatientPoolSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

    /** Spawn or resize the pool so that at least Size patients are available for reuse. */
    void InitializePool(int32 Size);

    /** Acquire (or spawn) a patient actor ready for use. */
    AEMRPatient* AcquirePatient();

    /** Return a patient actor to the pool. */
    void ReleasePatient(AEMRPatient* Patient);

    /** Prepares the pool for the provided NightShift definition (eg. MaxConcurrentPatients). */
    void PrewarmForNightShift(const UEMRNightShiftDefinition* Definition);

    /** (Server) Refresh patience drain effect on all active patients using the provided multiplier. */
    void ApplyPatienceDrainMultiplier(float Multiplier);

    void SetPatientClass(TSubclassOf<AEMRPatient> InClass);

    UFUNCTION(BlueprintCallable, Category = "EMR|NightShift|Spawning")
    FEMRPatientPoolDebugInfo GetDebugInfo() const;

private:
    void DestroyPooledPatients();
    void RefreshPatientDataCache();
    void LoadSpawnPreferences();
    void LoadDifficultyTuning();
    const UEMRPatientData* SelectPatientData() const;
    const UEMRPatientData* SelectPatientDataWeighted() const;
    float GetWeightBonusForDifficulty(EEMRNightShiftDifficultyTier NightShiftDifficulty, const FGameplayTag& PatientDifficultyTag) const;
    AEMRPatient* SpawnPatient() const;
    void DeactivatePatient(AEMRPatient& Patient) const;

	

    UPROPERTY()
    TArray<TWeakObjectPtr<AEMRPatient>> InactivePatients;

    UPROPERTY()
    TMap<TWeakObjectPtr<AEMRPatient>, TObjectPtr<const UEMRPatientData>> PatientDataByPatient;

    float CurrentPatienceDrainMultiplier = 1.0f;

    UPROPERTY()
    TArray<TObjectPtr<const UEMRPatientData>> CachedPatientData;

    UPROPERTY()
    TSubclassOf<AEMRPatient> PatientClass = nullptr;

    /** Current NightShift definition used for spawn weighting. */
    UPROPERTY()
    TObjectPtr<const UEMRNightShiftDefinition> CurrentNightShiftDefinition = nullptr;

    /** Cached spawn preferences table loaded from SubsystemConfig. */
    UPROPERTY()
    TObjectPtr<UDataTable> CachedSpawnPreferencesTable = nullptr;

    UPROPERTY()
    TObjectPtr<const UEMRDifficultyTuningData> CachedDifficultyTuning = nullptr;

    int32 TargetPoolSize = 0;

    float BasePatienceDrainMultiplier = 1.0f;

    bool bHasWarnedMissingPatientData = false;

	FVector StorageLocation = FVector(-20000.f, -20000.f, -20000.f);
};
