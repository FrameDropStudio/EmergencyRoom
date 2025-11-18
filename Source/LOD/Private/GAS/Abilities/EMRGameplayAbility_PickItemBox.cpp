
#include "GAS/Abilities/EMRGameplayAbility_PickItemBox.h"

#include "EMRTags.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRItemBox.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"


UEMRGameplayAbility_PickItemBox::UEMRGameplayAbility_PickItemBox()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	
	FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag     = EMRTags::Event::ItemBox::Pick;
    TriggerData.TriggerSource  = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_PickItemBox::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                        const FGameplayAbilityActorInfo* ActorInfo,
                                                        const FGameplayAbilityActivationInfo ActivationInfo,
                                                        const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
    if (!HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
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

    if (AEMRItemBox* ItemBox = Cast<AEMRItemBox>(TargetActor))
    {
        HandleItemBox(*ItemBox, *Character, CurrentlyCarried);
    }


    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


void UEMRGameplayAbility_PickItemBox::HandleItemBox(AEMRItemBox& ItemBox, ACharacter& Character, AActor* CurrentlyCarried) const
{
    UEMRCarryableComponent* ItemBoxCarryableComp = ItemBox.GetCarryableComponent();
    if (!ItemBoxCarryableComp)
    {
        return;
    }

    if (ItemBoxCarryableComp->IsCarried())
    {
        if (ItemBox.GetAttachParentActor() == &Character)
        {
            ItemBox.DropAtLocation(ComputeDropLocation(Character));
        }
    }
    else
    {
    	if (USkeletalMeshComponent* HandMesh = Character.GetMesh())
    	{
    		ItemBox.Pickup(HandMesh);
    	}
    }
}


AActor* UEMRGameplayAbility_PickItemBox::FindCarriedActor(const ACharacter& Character) const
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


FVector UEMRGameplayAbility_PickItemBox::ComputeDropLocation(const ACharacter& Character) const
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
