// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRGameplayAbility_UseItemBox.h"

#include "EMRTags.h"
#include "GameFramework/Character.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRClinicItemActor.h"
#include "Interaction/EMRItemBox.h"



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
		
	
		AEMRClinicItemActor* Item = CarriedItemBox->GetFirstItemInBox();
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

		UE_LOG(LogTemp, Warning, TEXT("ActivateAbility: Candidate location=%s"), *PlacementTransform.GetLocation().ToCompactString());

		
		if (HasAuthority(&ActivationInfo))
		{
			CarriedItemBox->ExtractItem(Character, Item);
			Item->DropAtLocation(PlacementTransform.GetLocation());
			Item->SetActorRotation(PlacementTransform.GetRotation());
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


bool UEMRGameplayAbility_UseItemBox::TryGetCarriedClinicItem(const FGameplayAbilityActorInfo* ActorInfo, AEMRClinicItemActor*& OutClinicItem) const
{
	OutClinicItem = nullptr;
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
	{
		UE_LOG(LogTemp, Warning, TEXT("TryGetCarriedClinicItem: No avatar AvatarCharacter."));
		return false;
	}

	TArray<AActor*> AttachedActors;
	Character->GetAttachedActors(AttachedActors);

	for (AActor* AttachedActor : AttachedActors)
	{
		AEMRClinicItemActor* ClinicItem = Cast<AEMRClinicItemActor>(AttachedActor);
		if (!ClinicItem)
		{
			continue;
		}

		if (UEMRCarryableComponent* Carryable = ClinicItem->FindComponentByClass<UEMRCarryableComponent>())
		{
			UE_LOG(LogTemp, Warning, TEXT("TryGetCarriedClinicItem: Found item %s, IsCarried=%d, Parent=%s"), *ClinicItem->GetName(), Carryable->IsCarried(), *GetNameSafe(ClinicItem->GetAttachParentActor()));
			if (Carryable->IsCarried() && ClinicItem->GetAttachParentActor() == Character)
			{
				OutClinicItem = ClinicItem;
				return true;
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("TryGetCarriedClinicItem: No carried clinic item found."));
	return false;
}


bool UEMRGameplayAbility_UseItemBox::TryBuildPlacementTransform(ACharacter& Character, const AEMRClinicItemActor& ClinicItem, FTransform& OutTransform) const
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
    UE_LOG(LogTemp, Warning, TEXT("TryBuildPlacementTransform: Trace %s -> %s"), *TraceStart.ToCompactString(), *TraceEnd.ToCompactString());
    DrawDebugLine(World, TraceStart, TraceEnd, FColor::Green, false, DebugDrawDuration, 0, 2.f);

    FHitResult HitResult;
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ClinicItemPlacementTrace), false, &Character);
    QueryParams.AddIgnoredActor(&ClinicItem);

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

    const FVector HalfExtent    = GetClinicItemHalfExtent(ClinicItem);
    const FVector VerticalOffset = HitResult.Normal * (HalfExtent.Z + PlacementClearancePadding);
    CandidateTransform.AddToTranslation(VerticalOffset);
    UE_LOG(LogTemp, Warning, TEXT("TryBuildPlacementTransform: Applying vertical offset %s (HalfExtent=%s)"), *VerticalOffset.ToCompactString(), *HalfExtent.ToCompactString());

    if (!HasClearanceForPlacement(*World, CandidateTransform, ClinicItem, HalfExtent, &Character))
    {
        UE_LOG(LogTemp, Warning, TEXT("TryBuildPlacementTransform: Clearance test failed at %s."), *CandidateTransform.GetLocation().ToCompactString());
        return false;
    }

    OutTransform = CandidateTransform;
    DrawDebugBox(World, OutTransform.GetLocation(), HalfExtent, OutTransform.GetRotation(), FColor::Red, false, DebugDrawDuration);
    UE_LOG(LogTemp, Warning, TEXT("TryBuildPlacementTransform: Success, location=%s"), *OutTransform.GetLocation().ToCompactString());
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

	UE_LOG(LogTemp, Warning, TEXT("[ClinicItem]ValidatePlacementHit: Accepted hit on %s at distance %.2f angle %.2f."), *GetNameSafe(HitResult.GetActor()), DistanceFromCharacter, SurfaceAngle);
	return true;
}


bool UEMRGameplayAbility_UseItemBox::HasClearanceForPlacement(const UWorld& World, const FTransform& DesiredTransform, const AEMRClinicItemActor& ClinicItem, const FVector& HalfExtent, const AActor* ActorToIgnore) const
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

	UE_LOG(LogTemp, Warning, TEXT("[CliniItem]HasClearanceForPlacement: Location=%s HalfExtent=%s Overlap=%d"),
		*DesiredTransform.GetLocation().ToCompactString(), *HalfExtent.ToCompactString(), bBlocking);

	return !bBlocking;
}


FVector UEMRGameplayAbility_UseItemBox::GetClinicItemHalfExtent(const AEMRClinicItemActor& ClinicItem) const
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

