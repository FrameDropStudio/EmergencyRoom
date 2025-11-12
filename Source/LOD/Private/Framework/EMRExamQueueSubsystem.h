// EMRExamQueueManager.h

#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "EMRExamQueueSubsystem.generated.h"

class UGameplayEffect;
class AEMRPatient;


USTRUCT()
struct FEMRQueueEffectHandles
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FGameplayTag, FActiveGameplayEffectHandle> EffectHandles;
};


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

	
    //Add Patient to Queue for each Exam
    UFUNCTION(BlueprintCallable, Category = "EMR|Queue")
    void EnqueuePatientForExams(AEMRPatient* Patient, const TArray<FGameplayTag>& ExamTags);

    //Remove next patient of queue
    UFUNCTION(BlueprintCallable, Category = "EMR|Queue")
    AEMRPatient* DequeueNextPatient(FGameplayTag ExamTag);


    UFUNCTION(BlueprintPure, Category = "EMR|Queue")
    bool IsQueueEmpty(FGameplayTag ExamTag) const;

    UFUNCTION(BlueprintPure, Category = "EMR|Queue")
    int32 GetQueueSize(FGameplayTag ExamTag) const;


    UFUNCTION(BlueprintCallable, Category = "EMR|Queue")
    void RemovePatientFromAllQueues(AEMRPatient* Patient);
	
    UFUNCTION(BlueprintPure, Category = "EMR|Queue")
    TArray<AEMRPatient*> GetPatientsInQueue(FGameplayTag ExamTag) const;

private:
    TMap<FGameplayTag, TArray<AEMRPatient*>> ExamQueues;

    void ApplyQueueTagToPatient(AEMRPatient* Patient, FGameplayTag ExamTag);

    void RemoveQueueTagFromPatient(AEMRPatient* Patient, FGameplayTag ExamTag);

    FGameplayTag GetQueueTagForExam(FGameplayTag ExamTag) const;

    void NotifyMachinesOfType(FGameplayTag ExamTag);

	
	UPROPERTY()
	TMap<AEMRPatient*, FEMRQueueEffectHandles> PatientQueueEffects;
	
	void ApplyPhaseEffect(AEMRPatient* Patient, FGameplayTag PhaseTag);

	void ApplyQueueTagEffect(AEMRPatient* Patient, FGameplayTag ExamTag);
	

	void StoreQueueEffectHandle(AEMRPatient* Patient, FGameplayTag ExamTag, FActiveGameplayEffectHandle Handle);
};
