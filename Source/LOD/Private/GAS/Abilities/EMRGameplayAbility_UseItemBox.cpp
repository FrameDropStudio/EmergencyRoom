// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/Abilities/EMRGameplayAbility_UseItemBox.h"

#include "GAS/EMRTags.h"
#include "GameFramework/Character.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Shop/EMRShopItemActor.h"
#include "Shop/EMRItemBox.h"



UEMRGameplayAbility_UseItemBox::UEMRGameplayAbility_UseItemBox()
{
	InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag    = EMRTags::Event::ItemBox::Use;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_UseItemBox::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		UE_LOG(LogTemp, Warning, TEXT("ActivateAbility: CommitAbility failed."));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	if (HasAuthorityOrPredictionKey(ActorInfo, &ActivationInfo))
	{
		ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
		if (!Character)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}
		
		AEMRItemBox* CarriedItemBox = nullptr;
		if (TriggerEventData)
		{
			CarriedItemBox = const_cast<AEMRItemBox*>(Cast<AEMRItemBox>(TriggerEventData->Target));
			if (!CarriedItemBox)
			{
				CarriedItemBox = const_cast<AEMRItemBox*>(Cast<AEMRItemBox>(TriggerEventData->OptionalObject));
			}
		}

		if (!CarriedItemBox)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}
		
	
		AEMRShopItemActor* Item = CarriedItemBox->GetFirstItemInBox();
		if (!Item)
		{
			UE_LOG(LogTemp, Warning, TEXT("ActivateAbility: No carried clinic item found, aborting."));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}

		FTransform PlacementTransform;
		if (!TryBuildPlacementTransform(*Character, *Item, PlacementTransform))
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}

		
		if (HasAuthority(&ActivationInfo))
		{
			CarriedItemBox->ExtractItem(Character, Item);
			Item->DropAtLocation(PlacementTransform.GetLocation());
			Item->SetActorRotation(PlacementTransform.GetRotation());
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


bool UEMRGameplayAbility_UseItemBox::TryGetCarriedItem(const FGameplayAbilityActorInfo* ActorInfo, AEMRShopItemActor*& OutItem) const
{
	OutItem = nullptr;
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
	{
		UE_LOG(LogTemp, Warning, TEXT("TryGetCarriedItem: No avatar AvatarCharacter."));
		return false;
	}

	TArray<AActor*> AttachedActors;
	Character->GetAttachedActors(AttachedActors);

	for (AActor* AttachedActor : AttachedActors)
	{
		AEMRShopItemActor* Item = Cast<AEMRShopItemActor>(AttachedActor);
		if (!Item)
		{
			continue;
		}

		if (UEMRCarryableComponent* Carryable = Item->FindComponentByClass<UEMRCarryableComponent>())
		{
			if (Carryable->IsCarried() && Item->GetAttachParentActor() == Character)
			{
				OutItem = Item;
				return true;
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("TryGetCarriedItem: No carried clinic item found."));
	return false;
}


bool UEMRGameplayAbility_UseItemBox::TryBuildPlacementTransform(ACharacter& Character, const AEMRShopItemActor& InItem, FTransform& OutTransform) const
{
	UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogTemp, Warning, TEXT("TryBuildPlacementTransform: No world."));
        return false;
    }

    FVector ViewLocation = Character.GetPawnViewLocation();
    FRotator ViewRotation = Character.GetViewRotation();

    if (AController* Controller = Character.GetController())
    {
        Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
    }

    const FVector TraceStart = ViewLocation;
    const FVector TraceEnd   = TraceStart + (ViewRotation.Vector() * PlacementTraceLength);

	if (bDrawDebug)
	{
		DrawDebugLine(World, TraceStart, TraceEnd, FColor::Green, false, DebugDrawDuration, 0, 2.f);	
	}

    FHitResult HitResult;
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ClinicItemPlacementTrace), false, &Character);
    QueryParams.AddIgnoredActor(&InItem);

    const bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
    if (!bHit || !HitResult.bBlockingHit)
    {
        UE_LOG(LogTemp, Warning, TEXT("TryBuildPlacementTransform: Trace failed (hit=%d blocking=%d)."), bHit, HitResult.bBlockingHit);
        return false;
    }

    FTransform CandidateTransform;
    if (!ValidatePlacementHit(Character, HitResult, CandidateTransform))
    {
        UE_LOG(LogTemp, Warning, TEXT("TryBuildPlacementTransform: ValidatePlacementHit rejected hit on %s."), *GetNameSafe(HitResult.GetActor()));
        return false;
    }

    const FVector HalfExtent     = GetItemHalfExtent(InItem);
    const FVector VerticalOffset = HitResult.Normal * (HalfExtent.Z + PlacementClearancePadding);
    CandidateTransform.AddToTranslation(VerticalOffset);

	
    if (!HasClearanceForPlacement(*World, CandidateTransform, InItem, HalfExtent, &Character))
    {
        UE_LOG(LogTemp, Warning, TEXT("TryBuildPlacementTransform: Clearance test failed at %s."), *CandidateTransform.GetLocation().ToCompactString());
        return false;
    }

    OutTransform = CandidateTransform;
	
	if (bDrawDebug)
	{
		DrawDebugBox(World, OutTransform.GetLocation(), HalfExtent, OutTransform.GetRotation(), FColor::Red, false, DebugDrawDuration);	
	}
    
    return true;
}


bool UEMRGameplayAbility_UseItemBox::ValidatePlacementHit(const ACharacter& Character, const FHitResult& HitResult, FTransform& OutTransform) const
{
	const float DistanceFromCharacter = FVector::Dist(Character.GetActorLocation(), HitResult.Location);
	if (DistanceFromCharacter > MaxPlacementDistance)
	{
		UE_LOG(LogTemp, Warning, TEXT("ValidatePlacementHit: Distance %.2f > Max %.2f."), DistanceFromCharacter, MaxPlacementDistance);
		return false;
	}

	const float SurfaceDot   = FVector::DotProduct(HitResult.Normal.GetSafeNormal(), FVector::UpVector);
	const float SurfaceAngle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(SurfaceDot, -1.f, 1.f)));
	if (SurfaceAngle > MaxSurfaceAngleDegrees)
	{
		UE_LOG(LogTemp, Warning, TEXT("ValidatePlacementHit: Surface angle %.2f > Max %.2f."), SurfaceAngle, MaxSurfaceAngleDegrees);
		return false;
	}

	const FVector Forward          = Character.GetBaseAimRotation().Vector();
	const FVector ProjectedForward = FVector::VectorPlaneProject(Forward, HitResult.Normal).GetSafeNormal();
	const FVector ForwardToUse     = ProjectedForward.IsNearlyZero() ? FVector::ForwardVector : ProjectedForward;

	const FRotator PlacementRotation = FRotationMatrix::MakeFromXZ(ForwardToUse, HitResult.Normal).Rotator();
	OutTransform = FTransform(PlacementRotation, HitResult.Location);

	return true;
}


bool UEMRGameplayAbility_UseItemBox::HasClearanceForPlacement(const UWorld& World, const FTransform& DesiredTransform, const AEMRShopItemActor& ClinicItem, const FVector& HalfExtent, const AActor* ActorToIgnore) const
{
	const FCollisionShape CollisionShape = FCollisionShape::MakeBox(HalfExtent);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ClinicItemPlacementOverlap), false, ActorToIgnore);
	QueryParams.AddIgnoredActor(&ClinicItem);

	const bool bBlocking = World.OverlapBlockingTestByChannel(
			DesiredTransform.GetLocation(),
			DesiredTransform.GetRotation(),
			ECC_WorldDynamic,
			CollisionShape,
			QueryParams);
	

	return !bBlocking;
}


FVector UEMRGameplayAbility_UseItemBox::GetItemHalfExtent(const AEMRShopItemActor& ClinicItem) const
{
	if (const UStaticMeshComponent* Mesh = ClinicItem.FindComponentByClass<UStaticMeshComponent>())
	{
		const FVector Extent = Mesh->Bounds.BoxExtent;
		if (!Extent.IsNearlyZero())
		{
			return Extent;
		}
	}

	return MinimumHalfExtent;
}

