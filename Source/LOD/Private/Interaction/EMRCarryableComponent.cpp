
#include "Interaction/EMRCarryableComponent.h"

#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "LOD/EMRCollisionChannels.h"
#include "Net/UnrealNetwork.h"
#include "Engine/EngineTypes.h"

UEMRCarryableComponent::UEMRCarryableComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}


void UEMRCarryableComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UEMRCarryableComponent, bIsCarried);
    DOREPLIFETIME(UEMRCarryableComponent, CurrentCarrierActor);
    DOREPLIFETIME(UEMRCarryableComponent, CurrentCarrierSocketName);
}


void UEMRCarryableComponent::SetSimulatedComponent(UPrimitiveComponent* InComponent)
{
        SimulatedComponent = InComponent;

    ApplyCarryState();
}


USkeletalMeshComponent* UEMRCarryableComponent::FindCarrierMesh(const AActor& CarrierActor, const FName& SocketName)
{
    if (const ACharacter* CarrierCharacter = Cast<ACharacter>(&CarrierActor))
    {
        if (USkeletalMeshComponent* CharacterMesh = CarrierCharacter->GetMesh())
        {
            if (SocketName.IsNone() || CharacterMesh->DoesSocketExist(SocketName))
            {
                return CharacterMesh;
            }
        }
    }

    TArray<USkeletalMeshComponent*> SkeletalMeshes;
    CarrierActor.GetComponents(SkeletalMeshes);
    for (USkeletalMeshComponent* MeshComponent : SkeletalMeshes)
    {
        if (!MeshComponent)
        {
            continue;
        }

        if (SocketName.IsNone() || MeshComponent->DoesSocketExist(SocketName))
        {
            return MeshComponent;
        }
    }

    return nullptr;
}


void UEMRCarryableComponent::AttachToHand(USkeletalMeshComponent* HandMesh, const FName& SocketName)
{
    AttachToMesh(HandMesh, SocketName);
}


void UEMRCarryableComponent::AttachToMesh(USkeletalMeshComponent* TargetMesh, const FName& SocketName)
{
    if (!GetOwner() || !TargetMesh)
    {
        return;
    }

    if (!TargetMesh->DoesSocketExist(SocketName))
    {
        return;
    }

    CurrentCarrierActor = TargetMesh->GetOwner();
    CurrentCarrierSocketName = SocketName;

    bIsCarried = true;
    ApplyCarryState();
    UpdateCollisionResponses();
    if (SimulatedComponent)
    {
        SimulatedComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
    }

    AActor* OwnerActor = GetOwner();
    if (!OwnerActor)
    {
        return;
    }

    const bool bAttached = OwnerActor->AttachToComponent(TargetMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);

    OwnerActor->SetReplicateMovement(false);

    UE_LOG(LogTemp, Verbose, TEXT("[Carryable] AttachToMesh result: %s"), bAttached ? TEXT("Success") : TEXT("Fail"));
}


void UEMRCarryableComponent::DropAtLocation(const FVector& TargetLocation)
{
    AActor* OwnerActor = GetOwner();
    if (!OwnerActor)
    {
        return;
    }

    if (SimulatedComponent)
    {
        SimulatedComponent->SetSimulatePhysics(false);
        SimulatedComponent->SetEnableGravity(false);
        SimulatedComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    bIsCarried = false;

    OwnerActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    OwnerActor->SetActorLocation(TargetLocation, false, nullptr, ETeleportType::TeleportPhysics);
    OwnerActor->SetReplicateMovement(true);

    ApplyCarryState();
    UpdateCollisionResponses();

    CurrentCarrierActor = nullptr;
    CurrentCarrierSocketName = NAME_None;

    OwnerActor->ForceNetUpdate();
}

void UEMRCarryableComponent::SetLockedInPlace(bool bLocked)
{
    if (bLockedInPlace == bLocked)
    {
        return;
    }

    bLockedInPlace = bLocked;
    ApplyCarryState();
    UpdateCollisionResponses();
}


bool UEMRCarryableComponent::BuildPlaceObjectEventData(const AActor* InstigatorActor, FGameplayEventData& OutEventData) const
{
    if (!InstigatorActor || PlaceObjectEventTag.IsValid() == false)
    {
        return false;
    }

    OutEventData = FGameplayEventData();
    OutEventData.EventTag = PlaceObjectEventTag;
    OutEventData.Instigator = InstigatorActor;
    OutEventData.Target = GetOwner();
    OutEventData.OptionalObject = GetOwner();

    return true;
}


bool UEMRCarryableComponent::BuildUseObjectEventData(const AActor* InstigatorActor, FGameplayEventData& OutEventData, const AActor* TargetActor) const
{
        if (!InstigatorActor || UseObjectEventTag.IsValid() == false)
        {
                return false;
        }

	OutEventData = FGameplayEventData();
        OutEventData.EventTag = UseObjectEventTag;
        OutEventData.Instigator = InstigatorActor;
        OutEventData.Target = TargetActor ? TargetActor : GetOwner();
        OutEventData.OptionalObject = GetOwner();

        return true;
}


void UEMRCarryableComponent::ApplyCarryState()
{
    if (SimulatedComponent)
    {
	     const bool bShouldSimulate = !bIsCarried && !bLockedInPlace;
	     SimulatedComponent->SetSimulatePhysics(bShouldSimulate);
	     SimulatedComponent->SetEnableGravity(bShouldSimulate);
    }
}

void UEMRCarryableComponent::UpdateCollisionResponses() const
{
    if (!SimulatedComponent)
    {
        return;
    }

    if (bIsCarried)
    {
        SimulatedComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SimulatedComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
        return;
    }

    if (bLockedInPlace)
    {
        SimulatedComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        SimulatedComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
        SimulatedComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        return;
    }

    SimulatedComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    SimulatedComponent->SetCollisionResponseToAllChannels(ECR_Block);
    SimulatedComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
    SimulatedComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}


void UEMRCarryableComponent::OnRep_Carried()
{
    ApplyCarryState();

    if (!bIsCarried)
    {
        if (AActor* OwnerActor = GetOwner())
        {
            if (!bLockedInPlace)
            {
                OwnerActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
                OwnerActor->SetReplicateMovement(true);
            }
        }
        CurrentCarrierActor = nullptr;
        CurrentCarrierSocketName = NAME_None;
        UpdateCollisionResponses();
        return;
    }

    if (!CurrentCarrierActor || CurrentCarrierSocketName.IsNone())
    {
        UE_LOG(LogTemp, Warning, TEXT("[Carryable] OnRep_Carried missing carrier info"));
        return;
    }

    USkeletalMeshComponent* CarrierMesh = FindCarrierMesh(*CurrentCarrierActor, CurrentCarrierSocketName);

    if (!CarrierMesh)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Carryable] OnRep_Carried missing carrier mesh"));
        return;
    }

    if (!CarrierMesh->DoesSocketExist(CurrentCarrierSocketName))
    {
        UE_LOG(LogTemp, Warning, TEXT("[Carryable] OnRep_Carried missing socket %s"), *CurrentCarrierSocketName.ToString());
        return;
    }

	if (SimulatedComponent)
	{
		SimulatedComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
	
    if (AActor* OwnerActor = GetOwner())
    {
        const bool bAttached = OwnerActor->AttachToComponent(CarrierMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, CurrentCarrierSocketName);
        OwnerActor->SetReplicateMovement(false);
    }
}
