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

    // IEMRInteractableInterface
    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;
    virtual FLinearColor GetInteractableHighlightColor_Implementation() const override;

protected:
    virtual void BeginPlay() override;

private:
    void ApplyInteractionEnabledState(bool bEnable);
    bool IsNightShiftInOvertime() const;
    void HandleNightShiftOvertimeStarted();

    UFUNCTION()
    void OnRep_InteractionEnabled();

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UStaticMeshComponent> TerminalMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UEMRInteractableComponent> InteractableComponent;

    UPROPERTY(ReplicatedUsing=OnRep_InteractionEnabled)
    bool bInteractionEnabled = false;
};
