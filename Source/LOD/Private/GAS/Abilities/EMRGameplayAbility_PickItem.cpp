// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/Abilities/EMRGameplayAbility_PickItem.h"

#include "GAS/EMRTags.h"
#include "GameFramework/Character.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRFixedPlacementComponent.h"
#include "Shop/EMRItemActor.h"


UEMRGameplayAbility_PickItem::UEMRGameplayAbility_PickItem()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag   = EMRTags::Event::Item::Pick;
	TriggerData.TriggerSource  = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_PickItem::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Activate avatar=%s owner=%s hasTrigger=%d eventTag=%s target=%s optional=%s authOrPred=%d"),
		*GetNameSafe(GetAvatarActorFromActorInfo()),
		ActorInfo ? *GetNameSafe(ActorInfo->OwnerActor.Get()) : TEXT("None"),
		TriggerEventData ? 1 : 0,
		TriggerEventData ? *TriggerEventData->EventTag.ToString() : TEXT("None"),
		TriggerEventData ? *GetNameSafe(TriggerEventData->Target.Get()) : TEXT("None"),
		TriggerEventData ? *GetNameSafe(TriggerEventData->OptionalObject.Get()) : TEXT("None"),
		HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo) ? 1 : 0);

	if (!HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Abort: no authority/prediction"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}
	
	ACharacter* Character = GetAvatarCharacter();
	if (!Character)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Abort: missing avatar character"));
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
		UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Abort: no target actor in gameplay event"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	AActor* CurrentlyCarried = FindCarriedActor(*Character);
	UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Resolved target=%s currentlyCarried=%s"),
		*GetNameSafe(TargetActor), *GetNameSafe(CurrentlyCarried));
	if (AEMRItemActor* Item = Cast<AEMRItemActor>(TargetActor))
	{
		HandleClinicItem(*Item, *Character, CurrentlyCarried);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Target is not AEMRItemActor target=%s"), *GetNameSafe(TargetActor));
	}


	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


void UEMRGameplayAbility_PickItem::HandleClinicItem(AEMRItemActor& Item, ACharacter& Character, AActor* CurrentlyCarried) const
{
	UEMRCarryableComponent* ItemCarryableComp = Item.GetCarryableComponent();
	if (!ItemCarryableComp)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Abort HandleClinicItem: missing carryable item=%s"),
			*GetNameSafe(&Item));
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] HandleClinicItem item=%s isCarried=%d char=%s currentlyCarried=%s"),
		*GetNameSafe(&Item),
		ItemCarryableComp->IsCarried() ? 1 : 0,
		*GetNameSafe(&Character),
		*GetNameSafe(CurrentlyCarried));

	if (ItemCarryableComp->IsCarried())
	{
		if (Item.GetAttachParentActor() == &Character)
		{
			if (UEMRFixedPlacementComponent* FixedPlacement = Item.FindComponentByClass<UEMRFixedPlacementComponent>())
			{
				if (FixedPlacement->HasAnchor())
				{
					const FTransform AnchorTransform = FixedPlacement->GetAnchorTransform();
					Item.DropAtLocation(AnchorTransform.GetLocation());
					Item.SetActorRotation(AnchorTransform.GetRotation());
					ItemCarryableComp->SetLockedInPlace(true);
					UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Dropped carried item to fixed anchor item=%s anchor=%s"),
						*GetNameSafe(&Item), *AnchorTransform.GetLocation().ToCompactString());
					return;
				}
			}

			UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Dropping carried item at computed location item=%s"), *GetNameSafe(&Item));
			Item.DropAtLocation(ComputeDropLocation(Character));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Item is carried by someone else item=%s attachParent=%s"),
				*GetNameSafe(&Item), *GetNameSafe(Item.GetAttachParentActor()));
		}
	}
        else
        {
                if (UEMRFixedPlacementComponent* FixedPlacement = Item.FindComponentByClass<UEMRFixedPlacementComponent>())
                {
                        if (FixedPlacement->HasAnchor())
                        {
                                ItemCarryableComp->SetLockedInPlace(false);
					UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Unlocking fixed-placement item before pickup item=%s"),
						*GetNameSafe(&Item));
                        }
                }

		const FName CarrySocketName = Item.GetHandSocketName();
		if (CarrySocketName.IsNone())
		{
			UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Pickup failed: item socket is none item=%s"),
				*GetNameSafe(&Item));
			return;
		}

                if (USkeletalMeshComponent* HandMesh = UEMRCarryableComponent::FindCarrierMesh(Character, CarrySocketName))
                {
					UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Pickup success path item=%s handMesh=%s socket=%s"),
						*GetNameSafe(&Item), *GetNameSafe(HandMesh), *CarrySocketName.ToString());
                        Item.Pickup(HandMesh);
                }
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("[ConfirmDebug][GA_PickItem] Pickup failed: no hand mesh item=%s socket=%s character=%s"),
					*GetNameSafe(&Item), *CarrySocketName.ToString(), *GetNameSafe(&Character));
			}
        }
}


AActor* UEMRGameplayAbility_PickItem::FindCarriedActor(const ACharacter& Character) const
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


FVector UEMRGameplayAbility_PickItem::ComputeDropLocation(const ACharacter& Character) const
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
