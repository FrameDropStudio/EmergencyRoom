#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EMRCarryableComponent.generated.h"

class UPrimitiveComponent;
class USkeletalMeshComponent;
class AActor;

/**
 * Component that handles carrying an actor in a character's hand.
 */
UCLASS(ClassGroup = (EMR), Blueprintable, BlueprintType, meta = (BlueprintSpawnableComponent))
class LOD_API UEMRCarryableComponent : public UActorComponent
{
        GENERATED_BODY()

public:
    UEMRCarryableComponent();

    virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(BlueprintCallable, Category = "EMR|Carry")
    void SetSimulatedComponent(UPrimitiveComponent* InComponent);

    UFUNCTION(BlueprintCallable, Category = "EMR|Carry")
    void AttachToHand(USkeletalMeshComponent* HandMesh, const FName& SocketName);

    UFUNCTION(BlueprintCallable, Category = "EMR|Carry")
    void DropAtLocation(const FVector& TargetLocation);

    UFUNCTION(BlueprintCallable, Category = "EMR|Carry")
    bool IsCarried() const { return bIsCarried; }

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Carry")
    TObjectPtr<UPrimitiveComponent> SimulatedComponent;

    UPROPERTY(ReplicatedUsing = OnRep_Carried, BlueprintReadOnly, Category = "EMR|Carry")
    bool bIsCarried = false;

private:
    void ApplyCarryState();

    UFUNCTION()
    void OnRep_Carried();

    UPROPERTY(Replicated)
    TObjectPtr<AActor> CurrentCarrierActor = nullptr;

    UPROPERTY(Replicated)
    FName CurrentCarrierSocketName = NAME_None;

    FTimerHandle DropLocationTimerHandle;
};
