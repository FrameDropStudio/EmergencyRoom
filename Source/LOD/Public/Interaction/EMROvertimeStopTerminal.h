#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "EMROvertimeStopTerminal.generated.h"

class UStaticMeshComponent;
class UEMRInteractableComponent;

/**
 * Simple interactable actor that can only be used during NightShift overtime to stop the shift.
 */
UCLASS()
class LOD_API AEMROvertimeStopTerminal : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMROvertimeStopTerminal();

    virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void Tick(float DeltaSeconds) override;

    // IEMRInteractableInterface
    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    void ApplyInteractionEnabledState(bool bEnable);
    bool IsNightShiftInOvertime() const;
    void HandleNightShiftOvertimeStarted();
    void ApplyCoverRotation(bool bOpen);
    void UpdateCoverRotation(float DeltaSeconds);
    void UpdateTickEnabled();

    UFUNCTION()
    void OnRep_InteractionEnabled();

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|OvertimeStopTerminal|Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UStaticMeshComponent> TerminalMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|OvertimeStopTerminal|Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UStaticMeshComponent> CoverMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|OvertimeStopTerminal|Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UEMRInteractableComponent> InteractableComponent;

    UPROPERTY(ReplicatedUsing=OnRep_InteractionEnabled)
    bool bInteractionEnabled = false;

    UPROPERTY(EditAnywhere, Category="EMR|OvertimeStopTerminal|Cover")
    FRotator CoverOpenRotation = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, Category="EMR|OvertimeStopTerminal|Cover")
    FRotator CoverClosedRotation = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, Category="EMR|OvertimeStopTerminal|Cover", meta = (ClampMin = "0.0"))
    float CoverInterpSpeed = 6.0f;

    UPROPERTY(Transient)
    FRotator TargetCoverRotation = FRotator::ZeroRotator;

    UPROPERTY(Transient)
    bool bIsCoverAnimating = false;

    FDelegateHandle OvertimeStartedHandle;

};
