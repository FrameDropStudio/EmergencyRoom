#include "Interaction/EMRCarryableComponent.h"

#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "LOD/EMRCollisionChannels.h"
#include "EMRTags.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Engine/EngineTypes.h"

UEMRCarryableComponent::UEMRCarryableComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);

    PlacementEventTag = EMRTags::Event::ItemBox::Place;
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


void UEMRCarryableComponent::AttachToHand(USkeletalMeshComponent* HandMesh, const FName& SocketName)
{
    if (!GetOwner() || !HandMesh)
    {
        return;
    }

    if (!HandMesh->DoesSocketExist(SocketName))
    {
        return;
    }

	
    CurrentCarrierActor = HandMesh->GetOwner();
    CurrentCarrierSocketName = SocketName;

    bIsCarried = true;
    ApplyCarryState();
    if (SimulatedComponent)
    {
        SimulatedComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
    }

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

    bool bAttached = OwnerActor->AttachToComponent(HandMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
	
    OwnerActor->SetReplicateMovement(false);

    UE_LOG(LogTemp, Verbose, TEXT("[Carryable] AttachToHand result: %s"), bAttached ? TEXT("Success") : TEXT("Fail"));
}


void UEMRCarryableComponent::DropAtLocation(const FVector& TargetLocation)
{
    if (!GetOwner())
    {
        return;
    }

    bIsCarried = false;
    ApplyCarryState();

    if (SimulatedComponent)
    {
        SimulatedComponent->SetCollisionResponseToChannel(ECC_Interactable, ECR_Block);
        SimulatedComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
        SimulatedComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
        SimulatedComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
        SimulatedComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }

    FHitResult PlacementHit;
    GetOwner()->SetActorLocation(TargetLocation, true, &PlacementHit, ETeleportType::None);

    GetOwner()->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    GetOwner()->SetReplicateMovement(true);

    CurrentCarrierActor = nullptr;
    CurrentCarrierSocketName = NAME_None;
}

bool UEMRCarryableComponent::BuildPlacementEventData(const AActor* InstigatorActor, FGameplayEventData& OutEventData) const
{
    if (!InstigatorActor || PlacementEventTag.IsValid() == false)
    {
        return false;
    }

    OutEventData = FGameplayEventData();
    OutEventData.EventTag = PlacementEventTag;
    OutEventData.Instigator = InstigatorActor;
    OutEventData.Target = GetOwner();
    OutEventData.OptionalObject = GetOwner();

    return true;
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

    if (!bIsCarried)
    {
        if (AActor* OwnerActor = GetOwner())
        {
            OwnerActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
            OwnerActor->SetReplicateMovement(true);
        }
        CurrentCarrierActor = nullptr;
        CurrentCarrierSocketName = NAME_None;
        return;
    }

    if (!CurrentCarrierActor || CurrentCarrierSocketName.IsNone())
    {
        UE_LOG(LogTemp, Warning, TEXT("[Carryable] OnRep_Carried missing carrier info"));
        return;
    }

    USkeletalMeshComponent* CarrierMesh = nullptr;
    if (const ACharacter* CarrierCharacter = Cast<ACharacter>(CurrentCarrierActor))
    {
        CarrierMesh = CarrierCharacter->GetMesh();
    }
    else
    {
        CarrierMesh = CurrentCarrierActor->FindComponentByClass<USkeletalMeshComponent>();
    }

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
