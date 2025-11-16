// Fill out your copyright notice in the Description page of Project Settings.


#include "LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.h"


#include "Interfaces/EMRInteractableInterface.h"
#include "LOD/EMRCollisionChannels.h"
#include "Player/EMRPlayerController.h"


UEMRGameplayAbility_Interact::UEMRGameplayAbility_Interact()
{
	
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
		AEMRPlayerController* PlayerController = ActorInfo ? Cast<AEMRPlayerController>(ActorInfo->PlayerController.Get()) : nullptr;
		if (!PlayerController && ActorInfo && ActorInfo->AvatarActor.IsValid())
		{
			PlayerController = Cast<AEMRPlayerController>(ActorInfo->AvatarActor->GetInstigatorController());
		}
		
		if (!PlayerController)
		{
			UE_LOG(LogTemp, Warning, TEXT("[GA_Interact] No PlayerController (Owner=%s Avatar=%s)"),
				ActorInfo ? *GetNameSafe(ActorInfo->OwnerActor.Get()) : TEXT("nullptr"),
				ActorInfo ? *GetNameSafe(ActorInfo->AvatarActor.Get()) : TEXT("nullptr"));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

		UE_LOG(LogTemp, Warning, TEXT("HasAuthorityOrPredictionKey"))
		FHitResult HitResult = GetHitResultFromLineTrace(PlayerController);
		if (HitResult.bBlockingHit == false)
		{
			UE_LOG(LogTemp, Warning, TEXT("HitResult.bBlockingHit == false"))
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;	
		}
		
		AActor* InteractableActor = HitResult.GetActor();
		UE_LOG(LogTemp, Warning, TEXT("Hitresult.bLockinHit: %d, InteractableActor: %s"), HitResult.bBlockingHit, *InteractableActor->GetName())
		if (!InteractableActor)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}
		
		IEMRInteractableInterface* Interactable = Cast<IEMRInteractableInterface>(InteractableActor);
		if (!Interactable)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

		FGameplayEventData InteractionData = Interactable->Execute_GetInteractionEventData(InteractableActor, GetAvatarActorFromActorInfo());

		UE_LOG(LogTemp, Warning, TEXT("InteractionData.EventTag: %s"), *InteractionData.EventTag.ToString())
		SendGameplayEvent(InteractionData.EventTag, InteractionData);

		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


FHitResult UEMRGameplayAbility_Interact::GetHitResultFromLineTrace(APlayerController* InPlayerController) const
{
	AEMRPlayerController* PC = Cast<AEMRPlayerController>(InPlayerController);
	if (!PC) return FHitResult();

	FVector PlayerViewLocation;
	FRotator PlayerViewRotation;
	PC->GetPlayerViewPoint(PlayerViewLocation, PlayerViewRotation);

	const float TraceDistance = 10000.f;
	const FVector TraceStart = PlayerViewLocation;
	const FVector TraceEnd = TraceStart + (PlayerViewRotation.Vector() * TraceDistance);

	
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
