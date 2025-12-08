
#include "Shop/EMRItemBox.h"

#include "Components/StaticMeshComponent.h"
#include "Shop/EMRShopItemActor.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "LOD/EMRCollisionChannels.h"
#include "Engine/EngineTypes.h"
#include "Net/UnrealNetwork.h"
#include "GAS/EMRTags.h"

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
    InteractableComponent->SetDisplayName(FText::FromString(TEXT("Item Box")));
    CarryableComponent    = CreateDefaultSubobject<UEMRCarryableComponent>(TEXT("CarryableComponent"));
}

void AEMRItemBox::BeginPlay()
{
    Super::BeginPlay();

    if (BoxMesh)
    {
        CarryableComponent->SetSimulatedComponent(BoxMesh);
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
        EventData.EventTag        = EMRTags::Event::ItemBox::Pick;
    EventData.EventMagnitude    = ContainedCount;
    EventData.Target            = const_cast<AEMRItemBox*>(this);
    return EventData;
}

FText AEMRItemBox::GetInteractableDisplayName_Implementation() const
{
        if (InteractableComponent)
        {
                return InteractableComponent->GetDisplayName();
        }

        return FText::FromString(GetName());
}

bool AEMRItemBox::IsInteractableEnabled_Implementation() const
{
        return InteractableComponent ? InteractableComponent->IsEnabled() : true;
}

FLinearColor AEMRItemBox::GetInteractableHighlightColor_Implementation() const
{
        return InteractableComponent ? InteractableComponent->GetHighlightColor() : FLinearColor::White;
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


bool AEMRItemBox::AddItem(AEMRShopItemActor* ItemActor)
{
    if (!HasAuthority())
    {
        return false;
    }

    if (ContainedItems.Num() >= MaxCapacity)
    {
        return false;
    }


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


void AEMRItemBox::ExtractItem(AActor* RequestingActor, AEMRShopItemActor* RequestingItem)
{
    if (!HasAuthority() || ContainedItems.IsEmpty())
    {
        return;
    }

	ContainedItems.Remove(RequestingItem);
    ContainedCount                    = ContainedItems.Num();
    OnRep_ContainedCount();

    if (RequestingItem)
    {
        RequestingItem->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        RequestingItem->SetActorHiddenInGame(false);
        RequestingItem->SetActorEnableCollision(true);
        RequestingItem->SetActorTickEnabled(true);
        RequestingItem->SetItemOwner(RequestingActor ? RequestingActor : this);

        const FVector DropOffset   = (GetActorForwardVector() + GetActorRightVector() * FMath::RandRange(-0.35f, 0.35f)).GetSafeNormal() * 85.f;
        const FVector TargetOrigin = GetActorLocation() + DropOffset;
        RequestingItem->SetActorLocation(TargetOrigin);
    }
}


bool AEMRItemBox::Pickup(USkeletalMeshComponent* HandMesh)
{
    if (!HasAuthority() || !CarryableComponent || !HandMesh)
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


AEMRShopItemActor* AEMRItemBox::GetFirstItemInBox()
{
	if (ContainedItems.Num() > 0)
	{
		return ContainedItems[0];
	}
	return nullptr;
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
