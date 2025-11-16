#include "Interaction/EMRClinicItemActor.h"

#include "Data/Inventory/EMRShopItemData.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EMRTags.h"

AEMRClinicItemActor::AEMRClinicItemActor()
{
        PrimaryActorTick.bCanEverTick = false;
        bReplicates = true;
        SetReplicateMovement(true);

        InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
        CarryableComponent = CreateDefaultSubobject<UEMRCarryableComponent>(TEXT("CarryableComponent"));
}

void AEMRClinicItemActor::BeginPlay()
{
        Super::BeginPlay();

        UStaticMeshComponent* MeshComp = GetStaticMeshComponent();
        if (MeshComp)
        {
                MeshComp->SetCollisionResponseToChannel(ECC_Interactable, ECR_Block);
                CarryableComponent->SetSimulatedComponent(MeshComp);
                InteractableComponent->SetVisualComponent(MeshComp);
        }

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
        EventData.EventTag = EMRTags::Abilities::Player::Interact;
        EventData.OptionalObject = ItemData ? const_cast<UEMRShopItemData*>(ItemData.Get()) : this;
        EventData.Instigator = InterActor;
        EventData.Target = const_cast<AEMRClinicItemActor*>(this);
        EventData.EventMagnitude = Quantity;
        return EventData;
}

void AEMRClinicItemActor::SetItemData(const UEMRShopItemData* InItemData)
{
        ItemData = InItemData;
}

void AEMRClinicItemActor::SetQuantity(const int32 NewQuantity)
{
        Quantity = FMath::Clamp(NewQuantity, 1, MaxQuantity);
}

void AEMRClinicItemActor::SetDurability(const float NewDurability)
{
        Durability = FMath::Clamp(NewDurability, 0.f, 1.f);
}

void AEMRClinicItemActor::SetItemOwner(AActor* NewOwner)
{
        ItemOwner = NewOwner;
}

void AEMRClinicItemActor::Pickup(USkeletalMeshComponent* HandMesh)
{
        if (!HandMesh || !CarryableComponent)
        {
                return;
        }

        CarryableComponent->AttachToHand(HandMesh, HandSocketName, HandOffset);
}

void AEMRClinicItemActor::Drop()
{
        if (!CarryableComponent)
        {
                return;
        }

        CarryableComponent->Drop();
        SetItemOwner(nullptr);
}
