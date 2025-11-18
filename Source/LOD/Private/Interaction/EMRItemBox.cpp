#include "Interaction/EMRItemBox.h"

#include "Components/StaticMeshComponent.h"
#include "Interaction/EMRClinicItemActor.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "LOD/EMRCollisionChannels.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"
#include "EMRTags.h"

AEMRItemBox::AEMRItemBox()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    SetReplicateMovement(true);

    BoxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoxMesh"));
    SetRootComponent(BoxMesh);
	BoxMesh->SetMobility(EComponentMobility::Movable);
    BoxMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    BoxMesh->SetCollisionResponseToChannel(ECC_Interactable, ECR_Block);
    BoxMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

    InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
    CarryableComponent    = CreateDefaultSubobject<UEMRCarryableComponent>(TEXT("CarryableComponent"));
}

void AEMRItemBox::BeginPlay()
{
    Super::BeginPlay();

    if (BoxMesh)
    {
        InteractableComponent->SetVisualComponent(BoxMesh);
        CarryableComponent->SetSimulatedComponent(BoxMesh);
    }

    if (CarryableComponent)
    {
        CarryableComponent->SetPlacementEventTag(EMRTags::Event::ItemBox::Place);
    }

    ApplyVisualForItemType();
}

void AEMRItemBox::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRItemBox, ItemType);
    DOREPLIFETIME(AEMRItemBox, ContainedCount);
    DOREPLIFETIME(AEMRItemBox, MaxCapacity);
}

FGameplayEventData AEMRItemBox::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    FGameplayEventData EventData = InteractableComponent->BuildInteractionEventData(InterActor);
    EventData.EventMagnitude    = ContainedCount;
    EventData.Target            = const_cast<AEMRItemBox*>(this);
    EventData.OptionalObject    = const_cast<AEMRItemBox*>(this);
    return EventData;
}

void AEMRItemBox::OnInteractionFocused_Implementation(AActor* InterActor)
{
    if (InteractableComponent)
    {
        InteractableComponent->SetHighlighted(true);
    }
}

void AEMRItemBox::OnInteractionFocusLost_Implementation(AActor* InterActor)
{
    if (InteractableComponent)
    {
        InteractableComponent->SetHighlighted(false);
    }
}


void AEMRItemBox::SetItemType(const FGameplayTag& InItemType)
{
    if (!HasAuthority())
    {
        return;
    }

    ItemType = InItemType;
    ApplyVisualForItemType();
    OnRep_ItemType();
}


void AEMRItemBox::SetMaxCapacity(int32 InMaxCapacity)
{
    if (!HasAuthority())
    {
        return;
    }

    MaxCapacity = FMath::Max(1, InMaxCapacity);
}


bool AEMRItemBox::AddItem(AEMRClinicItemActor* ItemActor)
{
    if (!HasAuthority())
    {
        return false;
    }

    if (ContainedItems.Num() >= MaxCapacity)
    {
        return false;
    }

   // ItemActor->DropAtLocation();
    ItemActor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
    ItemActor->SetActorHiddenInGame(true);
    ItemActor->SetActorEnableCollision(false);
    ItemActor->SetActorTickEnabled(false);
    ItemActor->SetItemOwner(this);

    ContainedItems.Add(ItemActor);
    ContainedCount = ContainedItems.Num();
    OnRep_ContainedCount();
    return true;
}


AEMRClinicItemActor* AEMRItemBox::ExtractItem(AActor* RequestingActor)
{
    if (!HasAuthority() || ContainedItems.IsEmpty())
    {
        return nullptr;
    }

    AEMRClinicItemActor* RetrievedItem = ContainedItems.Pop();
    ContainedCount                    = ContainedItems.Num();
    OnRep_ContainedCount();

    if (RetrievedItem)
    {
        RetrievedItem->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        RetrievedItem->SetActorHiddenInGame(false);
        RetrievedItem->SetActorEnableCollision(true);
        RetrievedItem->SetActorTickEnabled(true);
        RetrievedItem->SetItemOwner(RequestingActor ? RequestingActor : this);

        const FVector DropOffset   = (GetActorForwardVector() + GetActorRightVector() * FMath::RandRange(-0.35f, 0.35f)).GetSafeNormal() * 85.f;
        const FVector TargetOrigin = GetActorLocation() + DropOffset;
        RetrievedItem->SetActorLocation(TargetOrigin);
    }

    return RetrievedItem;
}

bool AEMRItemBox::Pickup(ACharacter* CarrierCharacter, USkeletalMeshComponent* HandMesh)
{
    if (!HasAuthority() || !CarrierCharacter || !CarryableComponent || !HandMesh)
    {
        return false;
    }

    if (CarryableComponent->IsCarried())
    {
        return false;
    }
	
    CarryableComponent->AttachToHand(HandMesh, HandSocketName);

    if (BoxMesh)
    {
        BoxMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    }

    return true;
}


void AEMRItemBox::DropAtLocation(const FVector& TargetLocation)
{
    if (!HasAuthority() || !CarryableComponent)
    {
        return;
    }

	
    CarryableComponent->DropAtLocation(TargetLocation);

    if (BoxMesh)
    {
        BoxMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }
}


void AEMRItemBox::OnRep_ItemType()
{
    ApplyVisualForItemType();
}

void AEMRItemBox::OnRep_ContainedCount()
{
    // Placeholder for UI updates; actual UI binding handled in Blueprint.
}

void AEMRItemBox::ApplyVisualForItemType()
{
    if (!BoxMesh)
    {
        return;
    }

    for (const FItemBoxVisual& Visual : ItemTypeVisuals)
    {
        if (!Visual.ItemTypeTag.IsValid() || !ItemType.MatchesTagExact(Visual.ItemTypeTag))
        {
            continue;
        }

        if (Visual.Mesh)
        {
            BoxMesh->SetStaticMesh(Visual.Mesh);
        }

        if (Visual.CapacityOverride > 0 && HasAuthority())
        {
            MaxCapacity = Visual.CapacityOverride;
        }

        break;
    }
}
