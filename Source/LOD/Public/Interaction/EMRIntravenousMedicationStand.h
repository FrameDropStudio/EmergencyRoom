#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "GameFramework/Actor.h"
#include "EMRIntravenousMedicationStand.generated.h"

class UArrowComponent;
class UInputMappingContext;
class UEMRInteractableComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class AEMRPatient;
class AEMRPlayerCharacter;
class AEMRTreatmentBed;
class USkeletalMeshComponent;

UCLASS()
class LOD_API AEMRIntravenousMedicationStand : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMRIntravenousMedicationStand();

    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void TryStartTreatment(AEMRPlayerCharacter* Player);
    void StopTreatment(AEMRPlayerCharacter* Player, bool bFromCancel);
    void HandleConfirmPressed(AEMRPlayerCharacter* Player);

    UFUNCTION(BlueprintPure, Category = "EMR|IV|State")
    AEMRPlayerCharacter* GetCurrentOperator() const { return CurrentOperator; }

    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

protected:
    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UStaticMeshComponent> StandMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UStaticMeshComponent> CannulaMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UArrowComponent> OperatorLockPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UArrowComponent> OperatorExitPoint = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UEMRInteractableComponent> InteractableComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Input")
    TObjectPtr<UInputMappingContext> TreatmentInputMappingContext = nullptr;

    UPROPERTY(EditInstanceOnly, Category = "EMR|IV|Patient")
    TObjectPtr<AEMRTreatmentBed> AssignedBed = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Patient")
    FName PatientMeshComponentName = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Patient")
    FName PatientMeshComponentTag = NAME_None;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Patient")
    FName TargetSocketName = TEXT("iv_socket");

    UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula")
    FVector CannulaBounds = FVector(15.0f, 15.0f, 0.0f);

    UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0"))
    float CannulaMoveSpeed = 15.0f;

    UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0"))
    float TargetToleranceRadius = 8.0f;

    UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula")
    FRotator CannulaRotationOffset = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, Category = "EMR|IV|Cannula")
    FVector CannulaLocationOffset = FVector::ZeroVector;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0"))
    float MissPauseDuration = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula")
    FName CannulaOpacityParameterName = TEXT("Opacity");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float CannulaReadyOpacity = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float CannulaDimOpacity = 0.35f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag SuccessCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag FailureCueTag;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentPatient)
    TObjectPtr<AEMRPatient> CurrentPatient = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_CurrentOperator)
    TObjectPtr<AEMRPlayerCharacter> CurrentOperator = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_CannulaOffset)
    FVector CannulaOffset = FVector::ZeroVector;

    UPROPERTY(ReplicatedUsing = OnRep_CannulaActive)
    bool bCannulaActive = false;

    UPROPERTY(ReplicatedUsing = OnRep_CannulaAttached)
    bool bCannulaAttached = false;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cannula", meta = (ClampMin = "0.01"))
    float CannulaNetUpdateInterval = 0.1f;

    UPROPERTY(Replicated)
    bool bCompletionPending = false;

    UPROPERTY()
    FTimerHandle CompletionTimer;

    UPROPERTY()
    FTimerHandle MissPauseTimer;

    UPROPERTY()
    bool bCannulaMovementPaused = false;

    UFUNCTION()
    void OnRep_CurrentPatient();

    UFUNCTION()
    void OnRep_CurrentOperator();

    UFUNCTION()
    void OnRep_CannulaOffset();

    UFUNCTION()
    void OnRep_CannulaActive();

    UFUNCTION()
    void OnRep_CannulaAttached();

private:
    void UpdateCurrentPatient();
    void UpdateCannulaMovement(float DeltaSeconds);
    void ApplyCannulaOffset(const FVector& Offset);
    void UpdateCannulaVisibility();
    void UpdateCannulaOpacity(bool bInRange);
    void PickNewCannulaTarget();
    bool IsCannulaWithinTolerance() const;
    bool IsOffsetWithinTolerance(const FVector& Offset) const;

    bool DoesPatientNeedTreatment(const AEMRPatient* Patient) const;
    bool IsPatientLeaving(const AEMRPatient* Patient) const;
    bool HasValidSocket(const AEMRPatient* Patient) const;
    USkeletalMeshComponent* ResolvePatientMeshFor(const AEMRPatient* Patient) const;

    void LockOperator(AEMRPlayerCharacter* Player);
    void UnlockOperator(AEMRPlayerCharacter* Player);
    void StartCompletionTimer();
    void HandleCompletionTimer();
    void ClearCompletionTimer();
    void TriggerResultCue(bool bSuccess);

    void StartMissPause();
    void HandleMissPauseTimer();
    void AttachCannulaToPatient();
    void DetachCannulaFromPatient();

    FVector ServerCannulaOffset = FVector::ZeroVector;
    FVector CannulaTargetOffset = FVector::ZeroVector;
    float CannulaNetUpdateAccumulator = 0.0f;
    bool bHasCannulaTarget = false;
    mutable bool bLoggedMissingSocket = false;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> CannulaMID = nullptr;

    mutable TWeakObjectPtr<USkeletalMeshComponent> CachedPatientMesh;
    mutable TWeakObjectPtr<const AEMRPatient> CachedPatientMeshOwner;
};
