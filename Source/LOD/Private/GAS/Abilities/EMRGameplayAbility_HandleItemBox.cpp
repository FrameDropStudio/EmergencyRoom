#include "GAS/Abilities/EMRGameplayAbility_HandleItemBox.h"

#include "EMRTags.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRClinicItemActor.h"
#include "Interaction/EMRItemBox.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"


UEMRGameplayAbility_HandleItemBox::UEMRGameplayAbility_HandleItemBox()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag     = EMRTags::Abilities::Player::Interact;
    TriggerData.TriggerSource  = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_HandleItemBox::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                        const FGameplayAbilityActorInfo* ActorInfo,
                                                        const FGameplayAbilityActivationInfo ActivationInfo,
                                                        const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	UE_LOG(LogTemp, Warning, TEXT("ActivateAbility"))
    if (!HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    if (!ActorInfo || !ActorInfo->IsNetAuthority())
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    ACharacter* Character = GetAvatarCharacter();
    if (!Character)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

	AActor* TargetActor = const_cast<AActor*>(Cast<AActor>(TriggerEventData->Target));
    if (!TargetActor && TriggerEventData)
    {
        TargetActor = const_cast<AActor*>(Cast<AActor>(TriggerEventData->OptionalObject));
    }


    if (!TargetActor)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    AActor* CurrentlyCarried = FindCarriedActor(*Character);
    const bool bRequestExtract = Character->bIsCrouched;

    if (AEMRItemBox* ItemBox = Cast<AEMRItemBox>(TargetActor))
    {
        HandleItemBox(*ItemBox, *Character, CurrentlyCarried, bRequestExtract);
    }
    else if (AEMRClinicItemActor* ItemActor = Cast<AEMRClinicItemActor>(TargetActor))
    {
    	UE_LOG(LogTemp, Warning, TEXT("ItemActor"))
        HandleClinicItem(*ItemActor, *Character, CurrentlyCarried);
    }

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

void UEMRGameplayAbility_HandleItemBox::HandleItemBox(AEMRItemBox& ItemBox, ACharacter& Character, AActor* CurrentlyCarried, bool bRequestExtract) const
{
    UEMRCarryableComponent* Carryable = ItemBox.GetCarryableComponent();
    if (!Carryable)
    {
        return;
    }

    if (Carryable->IsCarried())
    {
        if (ItemBox.GetAttachParentActor() == &Character)
        {
            ItemBox.DropAtLocation(ComputeDropLocation(Character));
        }

        return;
    }

    if (CurrentlyCarried && CurrentlyCarried != &ItemBox)
    {
        if (AEMRItemBox* OtherBox = Cast<AEMRItemBox>(CurrentlyCarried))
        {
            OtherBox->DropAtLocation(ComputeDropLocation(Character));
        }
        else if (AEMRClinicItemActor* OtherItem = Cast<AEMRClinicItemActor>(CurrentlyCarried))
        {
            OtherItem->Drop();
            OtherItem->SetActorLocation(ComputeDropLocation(Character));
        }
    }

    if (bRequestExtract && ItemBox.GetContainedCount() > 0)
    {
        if (AEMRClinicItemActor* ExtractedItem = ItemBox.ExtractItem(&Character))
        {
            if (USkeletalMeshComponent* HandMesh = Character.GetMesh())
            {
                ExtractedItem->Pickup(HandMesh);
            }
        }

        return;
    }

    if (USkeletalMeshComponent* HandMesh = Character.GetMesh())
    {
        ItemBox.Pickup(&Character, HandMesh);
    }
}

void UEMRGameplayAbility_HandleItemBox::HandleClinicItem(AEMRClinicItemActor& ItemActor, ACharacter& Character, AActor* CurrentlyCarried) const
{
    UEMRCarryableComponent* Carryable = ItemActor.GetCarryableComponent();
    if (!Carryable)
    {
        return;
    }

    if (Carryable->IsCarried())
    {
        if (ItemActor.GetAttachParentActor() == &Character)
        {
            ItemActor.Drop();
            ItemActor.SetActorLocation(ComputeDropLocation(Character));
        }

        return;
    }

    if (CurrentlyCarried && CurrentlyCarried != &ItemActor)
    {
        if (AEMRItemBox* OtherBox = Cast<AEMRItemBox>(CurrentlyCarried))
        {
            OtherBox->DropAtLocation(ComputeDropLocation(Character));
        }
        else if (AEMRClinicItemActor* OtherItem = Cast<AEMRClinicItemActor>(CurrentlyCarried))
        {
            OtherItem->Drop();
            OtherItem->SetActorLocation(ComputeDropLocation(Character));
        }
    }

    if (USkeletalMeshComponent* HandMesh = Character.GetMesh())
    {
        ItemActor.Pickup(HandMesh);
    }
}

AActor* UEMRGameplayAbility_HandleItemBox::FindCarriedActor(const ACharacter& Character) const
{
    TArray<AActor*> AttachedActors;
    Character.GetAttachedActors(AttachedActors);

    for (AActor* Attached : AttachedActors)
    {
        if (!Attached)
        {
            continue;
        }

        if (UEMRCarryableComponent* Carryable = Attached->FindComponentByClass<UEMRCarryableComponent>())
        {
            if (Carryable->IsCarried())
            {
                return Attached;
            }
        }
    }

    return nullptr;
}

FVector UEMRGameplayAbility_HandleItemBox::ComputeDropLocation(const ACharacter& Character) const
{
    const FVector ForwardOffset = Character.GetActorForwardVector() * 85.f;
    const FVector Start         = Character.GetActorLocation() + ForwardOffset + FVector(0.f, 0.f, 60.f);
    const FVector End           = Start - FVector(0.f, 0.f, 300.f);

    FHitResult HitResult;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ItemBoxDrop), false, &Character);

    if (UWorld* World = GetWorld())
    {
        World->LineTraceSingleByChannel(HitResult, Start, End, ECC_WorldStatic, Params);
    }

    return HitResult.bBlockingHit ? HitResult.Location : Start;
}
