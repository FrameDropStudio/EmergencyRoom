#include "Interaction/EMRClinicItemActor.h"

#include "Data/Inventory/EMRShopItemData.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EMRTags.h"
#include "LOD/EMRCollisionChannels.h"


AEMRClinicItemActor::AEMRClinicItemActor()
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
    CarryableComponent = CreateDefaultSubobject<UEMRCarryableComponent>(TEXT("CarryableComponent"));
}


void AEMRClinicItemActor::BeginPlay()
{
    Super::BeginPlay();

    if (StaticMeshComponent)
    {
        CarryableComponent->SetSimulatedComponent(StaticMeshComponent);
        InteractableComponent->SetVisualComponent(StaticMeshComponent);
    }

    ApplyItemDataToMesh();
}


void AEMRClinicItemActor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRClinicItemActor, ItemOwner);
    DOREPLIFETIME(AEMRClinicItemActor, Quantity);
    DOREPLIFETIME(AEMRClinicItemActor, Durability);
    DOREPLIFETIME(AEMRClinicItemActor, ItemData);
}


FGameplayEventData AEMRClinicItemActor::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    FGameplayEventData EventData = InteractableComponent->BuildInteractionEventData(InterActor);

    if (ItemData)
    {
        EventData.OptionalObject = const_cast<UEMRShopItemData*>(ItemData.Get());
    }
    else
    {
        EventData.OptionalObject = const_cast<AEMRClinicItemActor*>(this);
    }
	
    EventData.Instigator = InterActor;
    EventData.Target = const_cast<AEMRClinicItemActor*>(this);
    EventData.EventMagnitude = Quantity;
    return EventData;
}


void AEMRClinicItemActor::SetItemData(const UEMRShopItemData* InItemData)
{
    ItemData = InItemData;

	if (CarryableComponent && ItemData)
	{
		CarryableComponent->SetUseObjectEventTag(ItemData->GetUseItemTag());
	}
	
    ApplyItemDataToMesh();
}


void AEMRClinicItemActor::SetQuantity(const int32 NewQuantity)
{
	UE_LOG(LogTemp, Warning, TEXT("SetQuantity: %d"), NewQuantity)
    Quantity = NewQuantity;
}


void AEMRClinicItemActor::SetDurability(const float NewDurability)
{
    Durability = FMath::Clamp(NewDurability, 0.f, 1.f);
}


void AEMRClinicItemActor::SetItemOwner(AActor* NewOwner)
{
    ItemOwner = NewOwner;
}


void AEMRClinicItemActor::OnRep_ItemData()
{
	if (CarryableComponent && ItemData)
	{
		CarryableComponent->SetUseObjectEventTag(ItemData->GetUseItemTag());
	}
	
    ApplyItemDataToMesh();
}


bool AEMRClinicItemActor::Pickup(USkeletalMeshComponent* HandMesh)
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


void AEMRClinicItemActor::DropAtLocation(const FVector& TargetLocation)
{
    if (!CarryableComponent)
    {
    	return;
    }

    CarryableComponent->DropAtLocation(TargetLocation);
    SetItemOwner(nullptr);
}


void AEMRClinicItemActor::ApplyItemDataToMesh()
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
