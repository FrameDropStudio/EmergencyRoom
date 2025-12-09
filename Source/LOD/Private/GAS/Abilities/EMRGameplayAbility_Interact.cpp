// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/Abilities/EMRGameplayAbility_Interact.h"


#include "Interfaces/EMRInteractableInterface.h"
#include "LOD/EMRCollisionChannels.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Interaction/EMRCarryableComponent.h"
#include "GameFramework/Character.h"


UEMRGameplayAbility_Interact::UEMRGameplayAbility_Interact()
{
	InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}


void UEMRGameplayAbility_Interact::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo) || !IsValid(GetAvatarActorFromActorInfo()))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	
    if (HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
    {
        ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
        if (!Character)
        {
            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
            return;
        }

        AEMRPlayerController* PlayerController = Cast<AEMRPlayerController>(GetAvatarActorFromActorInfo()->GetInstigatorController());
        if (!PlayerController)
        {
            UE_LOG(LogTemp, Warning, TEXT("[GA_Interact] No PlayerController (Owner=%s Avatar=%s)"),
                ActorInfo ? *GetNameSafe(ActorInfo->OwnerActor.Get()) : TEXT("nullptr"),
                ActorInfo ? *GetNameSafe(ActorInfo->AvatarActor.Get()) : TEXT("nullptr"));
            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
            return;
        }

        const FHitResult HitResult = GetHitResultFromLineTrace(PlayerController);
        AActor* InteractableActor = HitResult.GetActor();
        IEMRInteractableInterface* Interactable = InteractableActor ? Cast<IEMRInteractableInterface>(InteractableActor) : nullptr;

        if (UEMRCarryableComponent* Carryable = GetCarriedComponent(*Character))
        {
            // Use carried object if we have a valid interactable in focus, otherwise try to place it.
            if (Interactable)
            {
                FGameplayEventData UseEvent;
                if (Carryable->BuildUseObjectEventData(Character, UseEvent, InteractableActor))
                {
                    SendGameplayEvent(UseEvent.EventTag, UseEvent);
                }
            }
            else
            {
                FGameplayEventData PlacementEvent;
                if (Carryable->BuildPlaceObjectEventData(Character, PlacementEvent))
                {
                    SendGameplayEvent(PlacementEvent.EventTag, PlacementEvent);
                }
            }

            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
            return;
        }

        if (!Interactable)
        {
            EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
            return;
        }

        FGameplayEventData InteractionData = Interactable->Execute_GetInteractionEventData(InteractableActor, GetAvatarActorFromActorInfo());
        SendGameplayEvent(InteractionData.EventTag, InteractionData);

        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


FHitResult UEMRGameplayAbility_Interact::GetHitResultFromLineTrace(APlayerController* InPlayerController) const
{
	if (!InPlayerController)
	{
		return FHitResult();
	}

	FVector PlayerViewLocation;
	FRotator PlayerViewRotation;
	InPlayerController->GetPlayerViewPoint(PlayerViewLocation, PlayerViewRotation);

	const float TraceDistance = 10000.f;
	const FVector TraceStart  = PlayerViewLocation;
	const FVector TraceEnd    = TraceStart + (PlayerViewRotation.Vector() * TraceDistance);

	
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetAvatarActorFromActorInfo());
	
	FHitResult HitResult;
	GetWorld()->LineTraceSingleByChannel(HitResult,TraceStart,TraceEnd, ECC_Interactable, QueryParams);

	if (bDrawDebug)
	{
		DrawDebugLine(GetWorld(), TraceStart, TraceEnd, FColor::Red, false, 2.f, 0, 2.f);
	}

	return HitResult;
}


UEMRCarryableComponent* UEMRGameplayAbility_Interact::GetCarriedComponent(const ACharacter& Character) const
{
    TArray<AActor*> AttachedActors;
    Character.GetAttachedActors(AttachedActors);

    for (AActor* AttachedActor : AttachedActors)
    {
        if (!AttachedActor)
        {
            continue;
        }

        UEMRCarryableComponent* Carryable = AttachedActor->FindComponentByClass<UEMRCarryableComponent>();
        if (!Carryable || !Carryable->IsCarried())
        {
            continue;
        }

        if (AttachedActor->GetAttachParentActor() != &Character)
        {
            continue;
        }

        return Carryable;
    }

    return nullptr;
}
