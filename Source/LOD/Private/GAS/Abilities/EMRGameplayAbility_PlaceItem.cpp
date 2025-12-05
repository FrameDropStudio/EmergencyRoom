
#include "GAS/Abilities/EMRGameplayAbility_PlaceItem.h"

#include "AbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "GAS/EMRTags.h"
#include "GameFramework/Character.h"
#include "Shop/EMRShopItemActor.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Shop/EMRItemBox.h"


UEMRGameplayAbility_PlaceItem::UEMRGameplayAbility_PlaceItem()
{
    InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
	
    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag    = EMRTags::Event::Item::Place;
    TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);
}


bool UEMRGameplayAbility_PlaceItem::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
   
	Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);

	AEMRShopItemActor* CarriedItem = nullptr;
	const bool bHasItem = TryGetCarriedItem(ActorInfo, CarriedItem);

	if (bHasItem)
	{
		return true;
	}

	AEMRItemBox* CarriedItemBox = nullptr;
	const bool bHasCarriedBox   = TryGetCarriedItemBox(ActorInfo, CarriedItemBox);
	const bool bHasStock        = bHasCarriedBox && CarriedItemBox && CarriedItemBox->GetContainedCount() > 0;
	UE_LOG(LogTemp, Warning, TEXT("CanActivateAbility: CarriedItemBox=%s, Stock=%d"), bHasCarriedBox ? *GetNameSafe(CarriedItemBox) : TEXT("None"), bHasStock);

	return bHasStock;
}


void UEMRGameplayAbility_PlaceItem::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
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
			UE_LOG(LogTemp, Warning, TEXT("ActivateAbility: No avatar character."));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}

		AEMRShopItemActor* CarriedItem = nullptr;
		if (TriggerEventData)
		{
			CarriedItem = const_cast<AEMRShopItemActor*>(Cast<AEMRShopItemActor>(TriggerEventData->Target));
		}

		if (!CarriedItem)
		{
			TryGetCarriedItem(ActorInfo, CarriedItem);
		}
		
		if (!CarriedItem)
		{
			UE_LOG(LogTemp, Warning, TEXT("ActivateAbility: No carried clinic item found, aborting."));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}

		
		FTransform PlacementTransform;
		if (!TryBuildPlacementTransform(*Character, *CarriedItem, PlacementTransform))
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}


		if (HasAuthority(&ActivationInfo))
		{
			CarriedItem->DropAtLocation(PlacementTransform.GetLocation());
			CarriedItem->SetActorRotation(PlacementTransform.GetRotation());
		}
	}
	
    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


bool UEMRGameplayAbility_PlaceItem::TryGetCarriedItem(const FGameplayAbilityActorInfo* ActorInfo, AEMRShopItemActor*& OutItem) const
{
    OutItem = nullptr;
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
    {
        UE_LOG(LogTemp, Warning, TEXT("TryGetCarriedItem: No avatar character."));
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


bool UEMRGameplayAbility_PlaceItem::TryBuildPlacementTransform(ACharacter& Character, const AEMRShopItemActor& Item, FTransform& OutTransform) const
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
    QueryParams.AddIgnoredActor(&Item);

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

    const FVector HalfExtent = GetClinicItemHalfExtent(Item);

    // Align the item so its base sits on the hit surface (without extra padding) while
    // still testing placement clearance with a padded extent to avoid overlaps.
    CandidateTransform.AddToTranslation(HitResult.Normal * HalfExtent.Z);

    const FVector ClearanceHalfExtent = HalfExtent + FVector(PlacementClearancePadding);

    if (!HasClearanceForPlacement(
                *World,
                CandidateTransform,
                Item,
                ClearanceHalfExtent,
                &Character,
                HitResult.GetActor(),
                HitResult.GetComponent()))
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


bool UEMRGameplayAbility_PlaceItem::ValidatePlacementHit(const ACharacter& Character, const FHitResult& HitResult, FTransform& OutTransform) const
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
    OutTransform                     = FTransform(PlacementRotation, HitResult.Location);

    return true;
}


bool UEMRGameplayAbility_PlaceItem::HasClearanceForPlacement(
        const UWorld& World,
        const FTransform& DesiredTransform,
        const AEMRShopItemActor& ClinicItem,
        const FVector& HalfExtent,
        const AActor* ActorToIgnore,
        const AActor* SurfaceActorToIgnore,
        const UPrimitiveComponent* SurfaceComponentToIgnore) const
{
    const FCollisionShape CollisionShape = FCollisionShape::MakeBox(HalfExtent);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ClinicItemPlacementOverlap), false, ActorToIgnore);
    QueryParams.AddIgnoredActor(&ClinicItem);
    QueryParams.AddIgnoredActor(SurfaceActorToIgnore);
    QueryParams.AddIgnoredComponent(SurfaceComponentToIgnore);

    const FVector Location       = DesiredTransform.GetLocation();
    const FQuat Rotation         = DesiredTransform.GetRotation();
    const bool bBlocking         = World.OverlapBlockingTestByChannel(Location, Rotation, ECC_WorldDynamic, CollisionShape, QueryParams);
    const FRotator EulerRotation = Rotation.Rotator();

    if (bDrawDebug)
    {
            const FColor DebugColor = bBlocking ? FColor::Red : FColor::Green;
            DrawDebugBox(&World, Location, HalfExtent, Rotation, DebugColor, false, DebugDrawDuration);
            UE_LOG(
                    LogTemp,
                    Log,
                    TEXT("HasClearanceForPlacement: blocking=%d Location=%s Extent=%s Rotation(P)=%.1f R=%.1f Y=%.1f"),
                    bBlocking,
                    *Location.ToCompactString(),
                    *HalfExtent.ToCompactString(),
                    EulerRotation.Pitch,
                    EulerRotation.Roll,
                    EulerRotation.Yaw);
    }

    if (!bBlocking)
    {
            return true;
    }

    TArray<FOverlapResult> Overlaps;
    const bool bFoundOverlaps = World.OverlapMultiByChannel(Overlaps, Location, Rotation, ECC_WorldDynamic, CollisionShape, QueryParams);
    if (bFoundOverlaps && Overlaps.Num() > 0)
    {
            for (const FOverlapResult& Result : Overlaps)
            {
                    if (const AActor* HitActor = Result.GetActor())
                    {
                            UE_LOG(LogTemp, Warning, TEXT("HasClearanceForPlacement: Blocking overlap with %s (component=%s)"), *GetNameSafe(HitActor), *GetNameSafe(Result.GetComponent()));
                    }
            }
    }
    else
    {
            UE_LOG(LogTemp, Warning, TEXT("HasClearanceForPlacement: Blocking test failed but no overlaps returned."));
    }

    return false;
}


FVector UEMRGameplayAbility_PlaceItem::GetClinicItemHalfExtent(const AEMRShopItemActor& ClinicItem) const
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


bool UEMRGameplayAbility_PlaceItem::TryGetCarriedItemBox(const FGameplayAbilityActorInfo* ActorInfo, AEMRItemBox*& OutItemBox) const
{
	OutItemBox = nullptr;
	ACharacter* Character = ActorInfo ? Cast<ACharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (!Character)
	{
		UE_LOG(LogTemp, Warning, TEXT("TryGetCarriedItemBox: No avatar character."));
		return false;
	}

	TArray<AActor*> AttachedActors;
	Character->GetAttachedActors(AttachedActors);

	for (AActor* AttachedActor : AttachedActors)
	{
		AEMRItemBox* ItemBox = Cast<AEMRItemBox>(AttachedActor);
		if (!ItemBox)
		{
			continue;
		}

		if (UEMRCarryableComponent* Carryable = ItemBox->FindComponentByClass<UEMRCarryableComponent>())
		{
			if (Carryable->IsCarried() && ItemBox->GetAttachParentActor() == Character)
			{
				OutItemBox = ItemBox;
				return true;
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("TryGetCarriedItemBox: No carried item box found."));
	return false;
}
