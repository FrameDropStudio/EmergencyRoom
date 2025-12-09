
#include "Shop/EMRItemActor.h"

#include "Shop/EMRItemData.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LOD/EMRCollisionChannels.h"


AEMRItemActor::AEMRItemActor()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
    SetReplicateMovement(true);
	
    StaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMeshComponent"));
    SetRootComponent(StaticMeshComponent);
    StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    StaticMeshComponent->SetCollisionResponseToChannel(ECC_Interactable, ECR_Block);
    StaticMeshComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);

    InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
    InteractableComponent->SetDisplayName(FText::FromString(TEXT("Item")));
    CarryableComponent = CreateDefaultSubobject<UEMRCarryableComponent>(TEXT("CarryableComponent"));
}


void AEMRItemActor::BeginPlay()
{
    Super::BeginPlay();

    if (StaticMeshComponent)
    {
        CarryableComponent->SetSimulatedComponent(StaticMeshComponent);
    }

    ApplyItemDataToActor();
}


void AEMRItemActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    ApplyItemDataToActor();
}


void AEMRItemActor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRItemActor, ItemOwner);
    DOREPLIFETIME(AEMRItemActor, Quantity);
    DOREPLIFETIME(AEMRItemActor, Durability);
    DOREPLIFETIME(AEMRItemActor, ItemData);
}


FGameplayEventData AEMRItemActor::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    FGameplayEventData EventData = InteractableComponent->BuildInteractionEventData(InterActor);

    if (ItemData)
    {
        EventData.OptionalObject = const_cast<UEMRItemData*>(ItemData.Get());
    }
    else
    {
        EventData.OptionalObject = const_cast<AEMRItemActor*>(this);
    }
	
    EventData.Instigator = InterActor;
    EventData.Target = const_cast<AEMRItemActor*>(this);
    EventData.EventMagnitude = Quantity;
    return EventData;
}

FText AEMRItemActor::GetInteractableDisplayName_Implementation() const
{
        if (ItemData)
        {
                return ItemData->GetItemName();
        }

        if (InteractableComponent)
        {
                return InteractableComponent->GetDisplayName();
        }

        return FText::FromString(GetName());
}

bool AEMRItemActor::IsInteractableEnabled_Implementation() const
{
        return InteractableComponent ? InteractableComponent->IsEnabled() : true;
}


void AEMRItemActor::SetItemData(const UEMRItemData* InItemData)
{
    ItemData = InItemData;

    if (InteractableComponent && ItemData)
    {
            InteractableComponent->SetDisplayName(ItemData->GetItemName());
    }

    ApplyItemDataToActor();
}


void AEMRItemActor::SetQuantity(const int32 NewQuantity)
{
	UE_LOG(LogTemp, Warning, TEXT("SetQuantity: %d"), NewQuantity)
    Quantity = NewQuantity;
}


void AEMRItemActor::SetDurability(const float NewDurability)
{
    Durability = FMath::Clamp(NewDurability, 0.f, 1.f);
}


void AEMRItemActor::SetItemOwner(AActor* NewOwner)
{
    ItemOwner = NewOwner;
}


void AEMRItemActor::OnRep_ItemData()
{
    ApplyItemDataToActor();
}


bool AEMRItemActor::Pickup(USkeletalMeshComponent* HandMesh)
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

	if (StaticMeshComponent)
	{
		StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}

	return true;
}


void AEMRItemActor::DropAtLocation(const FVector& TargetLocation)
{
    if (!CarryableComponent)
    {
    	return;
    }

    CarryableComponent->DropAtLocation(TargetLocation);
    SetItemOwner(nullptr);
}


void AEMRItemActor::ApplyItemDataToMesh()
{
    if (!ItemData)
    {
        return;
    }

    if (StaticMeshComponent)
    {
        if (UStaticMesh* NewMesh = ItemData->GetWorldItemMesh())
        {
            StaticMeshComponent->SetStaticMesh(NewMesh);
        }
    }
}


void AEMRItemActor::ApplyItemDataToActor()
{
    if (CarryableComponent && ItemData)
    {
        CarryableComponent->SetUseObjectEventTag(ItemData->GetUseItemTag());
    }

    ApplyItemDataToMesh();
}
