#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "GameplayEffectTypes.h"
#include "EMRExamWaitingSeatManagerComponent.generated.h"

class UEMRWaitingSeatComponent;
class AActor;

USTRUCT(BlueprintType)
struct LOD_API FEMRExamWaitingPatientEntry
{
    GENERATED_BODY()

public:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|ExamWaiting")
    TWeakObjectPtr<AActor> Patient;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|ExamWaiting")
    TWeakObjectPtr<UEMRWaitingSeatComponent> Seat;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|ExamWaiting")
    FGameplayTag ExamTag;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|ExamWaiting")
    float ArrivalTime = 0.f;

    bool IsValid() const { return Patient.IsValid() && ExamTag.IsValid(); }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEMRExamWaitingSeatAssignedSignature, UEMRWaitingSeatComponent*, Seat, AActor*, Patient);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEMRExamWaitingSeatReleasedSignature, UEMRWaitingSeatComponent*, Seat);

/**
 * Seat manager dedicated to exam queues. Patients queued for supported exams
 * are assigned to waiting seats (or queued for a seat) until a machine is available.
 */
UCLASS(ClassGroup = (EMR), Blueprintable, BlueprintType, meta = (BlueprintSpawnableComponent))
class LOD_API UEMRExamWaitingSeatManagerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UEMRExamWaitingSeatManagerComponent();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** Register/Unregister seats discovered in the exam area. */
    UFUNCTION(BlueprintCallable, Category = "EMR|ExamWaiting")
    void RegisterSeat(UEMRWaitingSeatComponent* Seat);

    UFUNCTION(BlueprintCallable, Category = "EMR|ExamWaiting")
    void UnregisterSeat(UEMRWaitingSeatComponent* Seat);

    /** Called by the ExamQueueSubsystem when a patient queues for a handled exam. */
    void HandlePatientQueuedForExam(AActor* Patient, FGameplayTag ExamTag);

    /** Called when the patient is dequeued (exam start, completion, or removal). */
    void HandlePatientDequeuedFromExam(AActor* Patient, FGameplayTag ExamTag);

    UFUNCTION(BlueprintPure, Category = "EMR|ExamWaiting")
    UEMRWaitingSeatComponent* GetSeatForPatient(const AActor* Patient) const;

public:
    /** Exam tags this manager should react to. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|ExamWaiting", meta = (Categories = "EMR.Abilities.Exam"))
    TArray<FGameplayTag> ManagedExamTags;

    /** Use MatchesTag when true, MatchesTagExact when false. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|ExamWaiting")
    bool bMatchExamTagsByHierarchy = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|ExamWaiting")
    bool bAutoRegisterSeats = true;

    /** If true, also search for waiting seats within the owning area volume. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|ExamWaiting")
    bool bSearchAreaVolumeForSeats = false;

    UPROPERTY(BlueprintAssignable, Category = "EMR|ExamWaiting")
    FEMRExamWaitingSeatAssignedSignature OnSeatAssigned;

    UPROPERTY(BlueprintAssignable, Category = "EMR|ExamWaiting")
    FEMRExamWaitingSeatReleasedSignature OnSeatReleased;

protected:
    void AutoRegisterSeats();
    bool HandlesExamTag(const FGameplayTag& ExamTag) const;
    bool RequestSeatForPatient(AActor* Patient, FGameplayTag ExamTag, UEMRWaitingSeatComponent*& OutSeat);
    bool AssignSpecificSeatToPatient(UEMRWaitingSeatComponent* Seat, AActor* Patient, FGameplayTag ExamTag);
    void ReleaseSeatInternal(UEMRWaitingSeatComponent* Seat, AActor* ReleasingActor = nullptr);
    void NotifyQueuedPatient(AActor* PatientActor, UEMRWaitingSeatComponent* Seat) const;

    FEMRExamWaitingPatientEntry* FindEntryBySeat(const UEMRWaitingSeatComponent* Seat);
    FEMRExamWaitingPatientEntry* FindEntryByPatient(const AActor* Patient);
    FEMRExamWaitingPatientEntry* FindOldestQueuedEntry();

    void GatherSeatComponentsFromOwner(TArray<UEMRWaitingSeatComponent*>& OutSeats) const;
    void GatherSeatComponentsFromAttachedActors(TArray<UEMRWaitingSeatComponent*>& OutSeats) const;
    void GatherSeatComponentsFromAreaVolume(TArray<UEMRWaitingSeatComponent*>& OutSeats) const;
    bool ValidateSeatApproach(UEMRWaitingSeatComponent* Seat) const;

protected:
    UPROPERTY(VisibleAnywhere, Replicated, Category = "EMR|ExamWaiting")
    TArray<TObjectPtr<UEMRWaitingSeatComponent>> RegisteredSeats;

    UPROPERTY(VisibleAnywhere, ReplicatedUsing = OnRep_WaitingPatients, Category = "EMR|ExamWaiting")
    TArray<FEMRExamWaitingPatientEntry> WaitingPatients;

    UFUNCTION()
    void OnRep_WaitingPatients(const TArray<FEMRExamWaitingPatientEntry>& PreviousPatients);
};

