#include "Interaction/EMRCarryableComponent.h"

#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"

UEMRCarryableComponent::UEMRCarryableComponent()
{
        PrimaryComponentTick.bCanEverTick = false;
        SetIsReplicatedByDefault(true);
}

void UEMRCarryableComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
        Super::GetLifetimeReplicatedProps(OutLifetimeProps);

        DOREPLIFETIME(UEMRCarryableComponent, bIsCarried);
}

void UEMRCarryableComponent::SetSimulatedComponent(UPrimitiveComponent* InComponent)
{
        SimulatedComponent = InComponent;
}

void UEMRCarryableComponent::AttachToHand(USkeletalMeshComponent* HandMesh, const FName& SocketName, const FTransform& LocalOffset)
{
        if (!GetOwner() || !HandMesh)
        {
                return;
        }

        AActor* OwnerActor = GetOwner();
        OwnerActor->AttachToComponent(HandMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
        OwnerActor->SetActorRelativeTransform(LocalOffset);

        bIsCarried = true;
        ApplyCarryState();
}

void UEMRCarryableComponent::Drop()
{
        if (!GetOwner())
        {
                return;
        }

        GetOwner()->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        bIsCarried = false;
        ApplyCarryState();
}

void UEMRCarryableComponent::ApplyCarryState()
{
        if (SimulatedComponent)
        {
                SimulatedComponent->SetSimulatePhysics(!bIsCarried);
                SimulatedComponent->SetEnableGravity(!bIsCarried);
        }
}

void UEMRCarryableComponent::OnRep_Carried()
{
        ApplyCarryState();
}
