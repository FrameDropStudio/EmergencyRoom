#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Interaction/EMRBaseMachine.h"
#include "EMRXRayMachine.generated.h"

class UInputMappingContext;
class UAnimMontage;
class UArrowComponent;
class USceneComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UPrimitiveComponent;
struct FHitResult;
class AEMRPlayerCharacter;
class AEMRPlayerController;
class AEMRPatient;

UCLASS()
class LOD_API AEMRXRayMachine : public AEMRBaseMachine
{
    GENERATED_BODY()

public:
    AEMRXRayMachine();

    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void TryStartExam(AEMRPlayerCharacter* Player);
    void StopExam(AEMRPlayerCharacter* Player, bool bFromCancel);
    void SetMoveInput(AEMRPlayerCharacter* Player, float InputX, float InputY);

    UFUNCTION(BlueprintPure, Category = "EMR|XRay|State")
    AEMRPlayerCharacter* GetCurrentOperator() const { return CurrentOperator; }

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UStaticMeshComponent> XAxisMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UStaticMeshComponent> YAxisMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UStaticMeshComponent> SeatMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UArrowComponent> OperatorLockPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UArrowComponent> OperatorExitPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UArrowComponent> SeatPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<UArrowComponent> SeatExitPoint = nullptr;

    UPROPERTY(EditAnywhere, Category = "EMR|XRay|Components")
    TObjectPtr<USceneComponent> SeatAttachComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Input")
    TObjectPtr<UInputMappingContext> ExamInputMappingContext = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement", meta = (ClampMin = "0.0"))
    float XMoveSpeed = 80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement", meta = (ClampMin = "0.0"))
    float YMoveSpeed = 80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement")
    float XMinOffset = -50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement")
    float XMaxOffset = 50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement")
    float YMinOffset = -50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Movement")
    float YMaxOffset = 50.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Targets", meta = (ClampMin = "0.0"))
    float TargetSocketToleranceRadius = 20.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Targets", meta = (ClampMin = "0.0"))
    float PatientAttachDistance = 80.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Patient")
    TObjectPtr<USceneComponent> PatientAttachComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Patient")
    FName PatientAttachSocketName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Patient")
    FName PatientMeshComponentName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Patient")
    FName PatientMeshComponentTag = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Patient")
    TObjectPtr<UAnimMontage> PatientEnterTableMontage = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag TargetFoundCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Cue", meta = (ClampMin = "0.0"))
    float TargetFoundCueDuration = 0.75f;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentOperator, VisibleAnywhere, Category = "EMR|XRay|State")
    TObjectPtr<AEMRPlayerCharacter> CurrentOperator = nullptr;

    UPROPERTY(EditAnywhere, Category = "EMR|XRay|Seat")
    FGameplayTag SeatAnimationTag;

    UPROPERTY(ReplicatedUsing = OnRep_XAxisOffset, VisibleAnywhere, Category = "EMR|XRay|State")
    float XAxisOffset = 0.0f;

    UPROPERTY(ReplicatedUsing = OnRep_YAxisOffset, VisibleAnywhere, Category = "EMR|XRay|State")
    float YAxisOffset = 0.0f;

    UFUNCTION()
    void OnRep_CurrentOperator();

    UFUNCTION()
    void OnRep_XAxisOffset();

    UFUNCTION()
    void OnRep_YAxisOffset();

private:
    void SeatOperator(AEMRPlayerCharacter* Player);
    void UnseatOperator(AEMRPlayerCharacter* Player);
    void AttachSeatMeshToPlayer(AEMRPlayerCharacter* Player);
    void DetachSeatMeshToOriginal();
    void UpdateSeatMeshYawFromPlayer();
    void ApplySeatMeshYawOffset();
    UFUNCTION()
    void OnRep_SeatMeshYawOffset();

    void UpdateHeadOffsets(float DeltaSeconds);
    void ApplyAxisOffsets();
    void TryAttachPatient();
    void DetachPatient(AEMRPatient* Patient);
    void RefreshRequiredSockets();
    void ValidateTargetSockets();
    void HandleTargetFound(const FName& SocketName, const FVector& SocketLocation);
    void HandleCueFinished();
    void TryCompleteExam();
    void ResetExamState(bool bKeepOperator);
    USkeletalMeshComponent* ResolvePatientMesh() const;
    USkeletalMeshComponent* ResolvePatientMeshFor(const AEMRPatient* Patient) const;
    void CacheAxisBaseLocations();

    UFUNCTION()
    void OnDetectionRadiusBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void OnDetectionRadiusEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRPatient> CachedAssignedPatient;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRPlayerController> CachedOperatorController;

    UPROPERTY(Transient)
    TArray<FName> RequiredSocketNames;

    UPROPERTY(Transient)
    TSet<FName> FoundSocketNames;

    UPROPERTY(Transient)
    TArray<FTimerHandle> ActiveCueTimers;

    UPROPERTY(Transient)
    FVector2D MoveInputAxis = FVector2D::ZeroVector;

    UPROPERTY(Transient)
    mutable TWeakObjectPtr<USkeletalMeshComponent> CachedTargetMesh;

    UPROPERTY(Transient)
    bool bPatientInDetectionRadius = false;

    UPROPERTY(Transient)
    TWeakObjectPtr<AEMRPatient> CachedPatientTransformOwner;

    UPROPERTY(Transient)
    FTransform CachedPatientTransform;

    UPROPERTY(Transient)
    bool bHasCachedPatientTransform = false;

    UPROPERTY(Transient)
    FVector XAxisBaseRelativeLocation = FVector::ZeroVector;

    UPROPERTY(Transient)
    FVector YAxisBaseRelativeLocation = FVector::ZeroVector;

    UPROPERTY(Transient)
    bool bAxisBaseCached = false;

    UPROPERTY(Transient)
    TObjectPtr<USceneComponent> SeatMeshOriginalAttachParent = nullptr;

    UPROPERTY(Transient)
    FTransform SeatMeshOriginalRelativeTransform;

    UPROPERTY(Transient)
    bool bSeatMeshAttachCached = false;

    UPROPERTY(Transient)
    bool bSeatMeshFollowYaw = false;

    UPROPERTY(Transient)
    FRotator SeatMeshBaseWorldRotation = FRotator::ZeroRotator;

    UPROPERTY(Transient)
    float SeatMeshInitialPlayerYaw = 0.f;

    UPROPERTY(ReplicatedUsing = "OnRep_SeatMeshYawOffset")
    float SeatMeshYawOffset = 0.f;

    UPROPERTY(Transient)
    int32 PendingCueCount = 0;

    UPROPERTY(Transient)
    bool bPatientOnTable = false;

    UPROPERTY(Transient)
    bool bCompletionPending = false;

    UPROPERTY(Transient)
    bool bKeepOperatorAfterCompletion = false;
};
