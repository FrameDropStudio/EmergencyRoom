#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"

#include "EMRPatientPoolSubsystem.generated.h"

class AEMRPatient;
class UEMRNightShiftDefinition;
class UEMRPatientData;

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

private:
    void DestroyPooledPatients();
    void RefreshPatientDataCache();
    const UEMRPatientData* SelectPatientData() const;
    AEMRPatient* SpawnPatient() const;
    void DeactivatePatient(AEMRPatient& Patient) const;

    UPROPERTY()
    TArray<TWeakObjectPtr<AEMRPatient>> InactivePatients;

    UPROPERTY()
    TMap<TWeakObjectPtr<AEMRPatient>, TObjectPtr<const UEMRPatientData>> PatientDataByPatient;

    UPROPERTY()
    TArray<TObjectPtr<const UEMRPatientData>> CachedPatientData;

    UPROPERTY()
    TSubclassOf<AEMRPatient> PatientClass = nullptr;

    int32 TargetPoolSize = 0;

    bool bHasWarnedMissingPatientData = false;
};
