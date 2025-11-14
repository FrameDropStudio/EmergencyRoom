
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "ActiveGameplayEffectHandle.h"
#include "EMRTreatmentSubsystem.generated.h"

class UGameplayEffect;
class AEMRPatient;
class APlayerController;
class AEMRTreatmentBed;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPatientAddedToTreatmentQueue, FGameplayTag, PathologyTag);


/**
	Subsystem gérant les traitements des patients
	Responsabilités:
		Assignation des lits
		File d'attente si lits occupés
		Verrouillage des patients pendant traitement
**/
UCLASS()
class LOD_API UEMRTreatmentSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

	UPROPERTY(BlueprintAssignable, Category = "EMR|Treatment")
	FOnPatientAddedToTreatmentQueue OnPatientAddedToTreatmentQueue;
	
    /**
     * Main entry point: adds a patient to the treatment system
     * Called by ExamQueueSubsystem::TransitionPatientToTreatment()
     */
    UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
    void AddPatientToTreatmentQueue(AEMRPatient* Patient);

   
    UFUNCTION(BlueprintPure, Category = "EMR|Treatment")
    bool HasAvailableBed() const;

    // Returns the number of patients waiting for a bed
    UFUNCTION(BlueprintPure, Category = "EMR|Treatment")
    int32 GetWaitingQueueSize() const;


    //Called when a bed becomes free (patient healed/left)
    UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
    void OnBedFreed(AEMRTreatmentBed* Bed);


    UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
    void RegisterTreatmentBed(AEMRTreatmentBed* Bed);
	
    UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
    void UnregisterTreatmentBed(AEMRTreatmentBed* Bed);

	
private:
    // ─────────────────────────────────────────────────────────────────────
    // Internal data
    // ─────────────────────────────────────────────────────────────────────

    /** List of all registered beds */
    UPROPERTY()
    TArray<AEMRTreatmentBed*> RegisteredBeds;

    /** Bed → Assigned patient mapping (nullptr = free) */
    UPROPERTY()
    TMap<AEMRTreatmentBed*, AEMRPatient*> BedAssignmentsMap;

    /** Patients waiting for a free bed */
    UPROPERTY()
    TArray<AEMRPatient*> WaitingQueue;

    /** Patient → Treating player mapping */
    UPROPERTY()
    TMap<AEMRPatient*, APlayerController*> LockedPatients;

    /** Timers for auto-unlock after timeout */
	UPROPERTY()
    TMap<AEMRPatient*, FTimerHandle> LockTimers;

    /** Duration before automatic unlock (seconds) */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Treatment")
    float LockTimeoutDuration = 60.0f;

    /** Handles of applied phase effects */
    UPROPERTY()
    TMap<AEMRPatient*, FActiveGameplayEffectHandle> PatientPhaseEffects;

	
    // ─────────────────────────────────────────────────────────────────────
    // Internal methods
    // ─────────────────────────────────────────────────────────────────────

    //Attempts to assign a bed to the patient@return true if assignment succeeded
	void TryAssignPatientToBed();
	
	void AssignPatientToBed(AEMRPatient* Patient, AEMRTreatmentBed* Bed);

	void ChangePatientPhaseTag(AEMRPatient* Patient, FGameplayTag NewPhaseTag);

	void ApplyPhaseEffect(AEMRPatient* Patient, FGameplayTag PhaseTag);
};
