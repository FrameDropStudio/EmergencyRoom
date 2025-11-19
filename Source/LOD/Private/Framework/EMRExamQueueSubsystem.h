// EMRExamQueueManager.h

#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "Data/Config/EMRSubsystemConfig.h"
#include "EMRExamQueueSubsystem.generated.h"

class UGameplayEffect;
class AEMRPatient;


USTRUCT()
struct FEMRExamQueueEffectHandles
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FGameplayTag, FActiveGameplayEffectHandle> EffectHandles;
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnPatientAddedToExamQueue,
	FGameplayTag, ExamTag
);

/**
 * Queue manager for patients
 * Server-only : handle add/remove of patient in Machine queues
 */

UCLASS()
class LOD_API UEMRExamQueueSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

	UPROPERTY(BlueprintAssignable, Category = "EMR|Queue")
	FOnPatientAddedToExamQueue OnPatientAddedToExamQueue;
	
    UFUNCTION(BlueprintCallable, Category = "EMR|Queue")
    void AddPatientToExamQueue(AEMRPatient* Patient, const TArray<FGameplayTag>& ExamTags);
    void ChangePatientPhaseTag(AEMRPatient* Patient, FGameplayTag NewPhaseTag);

    UFUNCTION(BlueprintCallable, Category = "EMR|Queue")
    AEMRPatient* GetNextPatientFromExamQueue(FGameplayTag ExamTag);


    UFUNCTION(BlueprintPure, Category = "EMR|Queue")
    bool IsQueueEmpty(FGameplayTag ExamTag) const;

    UFUNCTION(BlueprintPure, Category = "EMR|Queue")
    int32 GetQueueSize(FGameplayTag ExamTag) const;

	UFUNCTION(BlueprintCallable, Category = "EMR|Exam")
	void CompleteExamForPatient(AEMRPatient* Patient, FGameplayTag ExamType, bool bSuccess);

    UFUNCTION(BlueprintCallable, Category = "EMR|Queue")
    void RemovePatientFromAllQueues(AEMRPatient* Patient);
	
    UFUNCTION(BlueprintPure, Category = "EMR|Queue")
    TArray<AEMRPatient*> GetAllPatientsInExamQueue(FGameplayTag ExamTag) const;

private:
    TMap<FGameplayTag, TArray<AEMRPatient*>> ExamQueueMap;

    void ApplyQueueTagToPatient(AEMRPatient* Patient, FGameplayTag ExamTag);

    void RemoveQueueTagFromPatient(AEMRPatient* Patient, FGameplayTag ExamTag);

    FGameplayTag GetQueueTagForExam(FGameplayTag ExamTag) const;

    void NotifyMachinesOfType(FGameplayTag ExamTag);

    bool HasAnyQueueTags(AEMRPatient* Patient) const;

    void TransitionPatientToTreatment(AEMRPatient* Patient);

    UPROPERTY()
    TMap<AEMRPatient*, FEMRExamQueueEffectHandles> PatientQueueEffects;

    UPROPERTY()
    TMap<AEMRPatient*, FActiveGameplayEffectHandle> PatientPhaseEffects;

    void ApplyPhaseEffect(AEMRPatient* Patient, FGameplayTag PhaseTag);

    void ApplyQueueTagEffect(AEMRPatient* Patient, FGameplayTag ExamTag);

    void StoreQueueEffectHandle(AEMRPatient* Patient, FGameplayTag ExamTag, FActiveGameplayEffectHandle Handle);
	
    void RebuildExamQueueMappingsCache() const;

	void LoadSubsystemConfig();

	void OnLoadedSubsystemConfig();

    mutable TArray<FEMRExamQueueMapping> CachedExamQueueMappings;
};
