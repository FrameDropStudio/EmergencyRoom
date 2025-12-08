
#include "Shop/EMRShopItemActor.h"

#include "Shop/EMRShopItemData.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LOD/EMRCollisionChannels.h"


AEMRShopItemActor::AEMRShopItemActor()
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


void AEMRShopItemActor::BeginPlay()
{
    Super::BeginPlay();

    if (StaticMeshComponent)
    {
        CarryableComponent->SetSimulatedComponent(StaticMeshComponent);
    }

    ApplyItemDataToActor();
}


void AEMRShopItemActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    ApplyItemDataToActor();
}


void AEMRShopItemActor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRShopItemActor, ItemOwner);
    DOREPLIFETIME(AEMRShopItemActor, Quantity);
    DOREPLIFETIME(AEMRShopItemActor, Durability);
    DOREPLIFETIME(AEMRShopItemActor, ItemData);
}


FGameplayEventData AEMRShopItemActor::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    FGameplayEventData EventData = InteractableComponent->BuildInteractionEventData(InterActor);

    if (ItemData)
    {
        EventData.OptionalObject = const_cast<UEMRShopItemData*>(ItemData.Get());
    }
    else
    {
        EventData.OptionalObject = const_cast<AEMRShopItemActor*>(this);
    }
	
    EventData.Instigator = InterActor;
    EventData.Target = const_cast<AEMRShopItemActor*>(this);
    EventData.EventMagnitude = Quantity;
    return EventData;
}

FText AEMRShopItemActor::GetInteractableDisplayName_Implementation() const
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

bool AEMRShopItemActor::IsInteractableEnabled_Implementation() const
{
        return InteractableComponent ? InteractableComponent->IsEnabled() : true;
}

FLinearColor AEMRShopItemActor::GetInteractableHighlightColor_Implementation() const
{
        return InteractableComponent ? InteractableComponent->GetHighlightColor() : FLinearColor::White;
}


void AEMRShopItemActor::SetItemData(const UEMRShopItemData* InItemData)
{
    ItemData = InItemData;

    if (InteractableComponent && ItemData)
    {
            InteractableComponent->SetDisplayName(ItemData->GetItemName());
    }

    ApplyItemDataToActor();
}


void AEMRShopItemActor::SetQuantity(const int32 NewQuantity)
{
	UE_LOG(LogTemp, Warning, TEXT("SetQuantity: %d"), NewQuantity)
    Quantity = NewQuantity;
}


void AEMRShopItemActor::SetDurability(const float NewDurability)
{
    Durability = FMath::Clamp(NewDurability, 0.f, 1.f);
}


void AEMRShopItemActor::SetItemOwner(AActor* NewOwner)
{
    ItemOwner = NewOwner;
}


void AEMRShopItemActor::OnRep_ItemData()
{
    ApplyItemDataToActor();
}


bool AEMRShopItemActor::Pickup(USkeletalMeshComponent* HandMesh)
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


void AEMRShopItemActor::DropAtLocation(const FVector& TargetLocation)
{
    if (!CarryableComponent)
    {
    	return;
    }

    CarryableComponent->DropAtLocation(TargetLocation);
    SetItemOwner(nullptr);
}


void AEMRShopItemActor::ApplyItemDataToMesh()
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


void AEMRShopItemActor::ApplyItemDataToActor()
{
    if (CarryableComponent && ItemData)
    {
        CarryableComponent->SetUseObjectEventTag(ItemData->GetUseItemTag());
    }

    ApplyItemDataToMesh();
}
