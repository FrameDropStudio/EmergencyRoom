// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameplayAbility_UseOralTreatment.h"

#include "EMRTags.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "LOD/EMRCollisionChannels.h"
#include "Player/EMRPlayerController.h"


UEMRGameplayAbility_UseOralTreatment::UEMRGameplayAbility_UseOralTreatment()
{
	InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag    = EMRTags::Abilities::Treatment::Oral::Root;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_UseOralTreatment::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	if (!HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}
	
	
	AEMRPlayerController* PlayerController = Cast<AEMRPlayerController>(ActorInfo->AvatarActor->GetInstigatorController());
	if (!PlayerController)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}
	
	FHitResult HitResult = GetHitResultFromLineTrace(PlayerController);
	if (HitResult.bBlockingHit == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("HitResult.bBlockingHit == false"))
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;	
	}
		
	AActor* InteractableActor = HitResult.GetActor();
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
	//TODO: récupérer la map pathologie/treatment depuis l'eventdata, récupérer la pathologie en utilisant le treatment tag comme key
	// Appliquer un GE qui va retirer le tag de la pathologie.
	// Gérer toute la gestion du treatment susbsytem.
	
	FGameplayTag TreatmentTag = TriggerEventData->EventTag;

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

	


FHitResult UEMRGameplayAbility_UseOralTreatment::GetHitResultFromLineTrace(APlayerController* InPlayerController) const
{
	APlayerController* PC = Cast<APlayerController>(InPlayerController);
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
	GetWorld()->LineTraceSingleByChannel(HitResult,TraceStart,TraceEnd, ECC_Patient, QueryParams);

	if (bDrawDebug)
	{
		DrawDebugLine(GetWorld(), TraceStart, TraceEnd, FColor::Red, false, 2.f, 0, 2.f);
	}

	return HitResult;
}



