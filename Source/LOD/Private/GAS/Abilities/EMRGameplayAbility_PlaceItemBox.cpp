#include "GAS/Abilities/EMRGameplayAbility_PlaceItemBox.h"

#include "AbilitySystemComponent.h"
#include "EMRTags.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRItemBox.h"
#include "GameFramework/Character.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogEMRAbilityItemBox, Log, All);

namespace
{
    constexpr float DebugDrawDuration = 2.f;
}

UEMRGameplayAbility_PlaceItemBox::UEMRGameplayAbility_PlaceItemBox()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag     = EMRTags::Event::ItemBox::Place;
    TriggerData.TriggerSource  = EGameplayAbilityTriggerSource::GameplayEvent;
    AbilityTriggers.Add(TriggerData);
}


bool UEMRGameplayAbility_PlaceItemBox::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                          const FGameplayAbilityActorInfo* ActorInfo,
                                                          const FGameplayTagContainer* SourceTags,
                                                          const FGameplayTagContainer* TargetTags,
                                                          FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("CanActivateAbility: Super denied activation."));
    	return false;
    }

    AEMRItemBox* CarriedItemBox = nullptr;
    const bool bHasBox = TryGetCarriedItemBox(ActorInfo, CarriedItemBox);
    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("CanActivateAbility: CarriedBox=%s"), bHasBox ? *GetNameSafe(CarriedItemBox) : TEXT("None"));

    if (!bHasBox && OptionalRelevantTags)
    {
    	OptionalRelevantTags->AddTag(EMRTags::Event::ItemBox::Place);
    }

    return bHasBox;
}


void UEMRGameplayAbility_PlaceItemBox::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                                       const FGameplayAbilityActorInfo* ActorInfo,
                                                       const FGameplayAbilityActivationInfo ActivationInfo,
                                                       const FGameplayEventData* TriggerEventData)
{
    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("ActivateAbility: HandleValid=%d, TriggerEvent=%s"), Handle.IsValid(), TriggerEventData ? *TriggerEventData->EventTag.ToString() : TEXT("None"));
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    ACharacter* Character = GetAvatarCharacter();
    if (!Character)
    {
        UE_LOG(LogEMRAbilityItemBox, Warning, TEXT("ActivateAbility: No avatar character."));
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
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("ActivateAbility: Trigger payload box=%s"), *GetNameSafe(CarriedItemBox));
    }

    if (!CarriedItemBox)
    {
    	TryGetCarriedItemBox(ActorInfo, CarriedItemBox);
    }

    if (!CarriedItemBox)
    {
        UE_LOG(LogEMRAbilityItemBox, Warning, TEXT("ActivateAbility: No carried box found, aborting."));
    	NotifyPlacementFailure(Handle, ActorInfo);
    	EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
    	return;
    }

    FTransform PlacementTransform;
    if (!TryBuildPlacementTransform(*Character, *CarriedItemBox, PlacementTransform))
    {
    	NotifyPlacementFailure(Handle, ActorInfo);
    	EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
    	return;
    }

    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("ActivateAbility: Candidate location=%s"), *PlacementTransform.GetLocation().ToCompactString());

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        UE_LOG(LogEMRAbilityItemBox, Warning, TEXT("ActivateAbility: CommitAbility failed."));
    	NotifyPlacementFailure(Handle, ActorInfo);
    	EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
    	return;
    }

    if (HasAuthority(&ActivationInfo))
    {
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("ActivateAbility: Authority dropping %s at %s"), *CarriedItemBox->GetName(), *PlacementTransform.GetLocation().ToCompactString());
    	CarriedItemBox->DropAtLocation(PlacementTransform.GetLocation());
    	CarriedItemBox->SetActorRotation(PlacementTransform.GetRotation());
    }

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}


bool UEMRGameplayAbility_PlaceItemBox::TryGetCarriedItemBox(const FGameplayAbilityActorInfo* ActorInfo, AEMRItemBox*& OutItemBox) const
{
    OutItemBox = nullptr;

    ACharacter* Character = ActorInfo ? Cast<ACharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
    if (!Character)
    {
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryGetCarriedItemBox: No avatar character."));
    	return false;
    }

    TArray<AActor*> AttachedActors;
    Character->GetAttachedActors(AttachedActors);
    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryGetCarriedItemBox: %d attached actors."), AttachedActors.Num());

    for (AActor* AttachedActor : AttachedActors)
    {
        if (!AttachedActor)
        {
        	continue;
        }

    	AEMRItemBox* ItemBox = Cast<AEMRItemBox>(AttachedActor);
        if (!ItemBox) continue;
    
        if (UEMRCarryableComponent* Carryable = ItemBox->GetCarryableComponent())
        {
            UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryGetCarriedItemBox: Found box %s, IsCarried=%d, Parent=%s"), *ItemBox->GetName(), Carryable->IsCarried(), *GetNameSafe(ItemBox->GetAttachParentActor()));
            if (Carryable->IsCarried() && ItemBox->GetAttachParentActor() == Character)
            {
                OutItemBox = ItemBox;
                return true;
            }
        }
    }

    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryGetCarriedItemBox: No carried item box found."));
    return false;
}


bool UEMRGameplayAbility_PlaceItemBox::TryBuildPlacementTransform(ACharacter& Character, const AEMRItemBox& ItemBox, FTransform& OutTransform) const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogEMRAbilityItemBox, Warning, TEXT("TryBuildPlacementTransform: No world."));
    	return false;
    }

    FVector ViewLocation = Character.GetPawnViewLocation();
    FRotator ViewRotation = Character.GetViewRotation();

    if (AController* Controller = Character.GetController())
    {
        Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
    }

    const FVector TraceStart = ViewLocation;
    const FVector TraceEnd = TraceStart + (ViewRotation.Vector() * PlacementTraceLength);
    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryBuildPlacementTransform: Trace %s -> %s"), *TraceStart.ToCompactString(), *TraceEnd.ToCompactString());
    DrawDebugLine(World, TraceStart, TraceEnd, FColor::Green, false, DebugDrawDuration, 0, 2.f);

    FHitResult HitResult;
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ItemBoxPlacementTrace), false, &Character);
    QueryParams.AddIgnoredActor(&ItemBox);

    const bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
    if (!bHit || !HitResult.bBlockingHit)
    {
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryBuildPlacementTransform: Trace failed (hit=%d blocking=%d)."), bHit, HitResult.bBlockingHit);
        return false;
    }

    FTransform CandidateTransform;
    if (!ValidatePlacementHit(Character, HitResult, CandidateTransform))
    {
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryBuildPlacementTransform: ValidatePlacementHit rejected hit on %s."), *GetNameSafe(HitResult.GetActor()));
        return false;
    }

    const FVector HalfExtent = GetItemBoxHalfExtent(ItemBox);
    const FVector VerticalOffset = HitResult.Normal * (HalfExtent.Z + PlacementClearancePadding);
    CandidateTransform.AddToTranslation(VerticalOffset);
    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryBuildPlacementTransform: Applying vertical offset %s (HalfExtent=%s)"), *VerticalOffset.ToCompactString(), *HalfExtent.ToCompactString());

    if (!HasClearanceForPlacement(*World, CandidateTransform, ItemBox, HalfExtent, &Character))
    {
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryBuildPlacementTransform: Clearance test failed at %s."), *CandidateTransform.GetLocation().ToCompactString());
        return false;
    }

    OutTransform = CandidateTransform;
    DrawDebugBox(World, OutTransform.GetLocation(), HalfExtent, OutTransform.GetRotation(), FColor::Cyan, false, DebugDrawDuration);
    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("TryBuildPlacementTransform: Success, location=%s"), *OutTransform.GetLocation().ToCompactString());
    return true;
}


bool UEMRGameplayAbility_PlaceItemBox::ValidatePlacementHit(const ACharacter& Character, const FHitResult& HitResult, FTransform& OutTransform) const
{
    const float DistanceFromCharacter = FVector::Dist(Character.GetActorLocation(), HitResult.Location);
    if (DistanceFromCharacter > MaxPlacementDistance)
    {
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("ValidatePlacementHit: Distance %.2f > Max %.2f."), DistanceFromCharacter, MaxPlacementDistance);
		return false;
    }

    const float SurfaceDot = FVector::DotProduct(HitResult.Normal.GetSafeNormal(), FVector::UpVector);
    const float SurfaceAngle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(SurfaceDot, -1.f, 1.f)));
    if (SurfaceAngle > MaxSurfaceAngleDegrees)
    {
        UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("ValidatePlacementHit: Surface angle %.2f > Max %.2f."), SurfaceAngle, MaxSurfaceAngleDegrees);
        return false;
    }

    const FVector Forward = Character.GetBaseAimRotation().Vector();
    const FVector ProjectedForward = FVector::VectorPlaneProject(Forward, HitResult.Normal).GetSafeNormal();
    const FVector ForwardToUse = ProjectedForward.IsNearlyZero() ? FVector::ForwardVector : ProjectedForward;

    const FRotator PlacementRotation = FRotationMatrix::MakeFromXZ(ForwardToUse, HitResult.Normal).Rotator();
    OutTransform = FTransform(PlacementRotation, HitResult.Location);

    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("ValidatePlacementHit: Accepted hit on %s at distance %.2f angle %.2f."), *GetNameSafe(HitResult.GetActor()), DistanceFromCharacter, SurfaceAngle);
    return true;
}


bool UEMRGameplayAbility_PlaceItemBox::HasClearanceForPlacement(const UWorld& World, const FTransform& DesiredTransform, const AEMRItemBox& ItemBox, const FVector& HalfExtent, const AActor* ActorToIgnore) const
{
    const FCollisionShape CollisionShape = FCollisionShape::MakeBox(HalfExtent);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ItemBoxPlacementOverlap), false, ActorToIgnore);
    QueryParams.AddIgnoredActor(&ItemBox);

    const bool bBlocking = World.OverlapBlockingTestByChannel(
            DesiredTransform.GetLocation(),
            DesiredTransform.GetRotation(),
            ECC_WorldDynamic,
            CollisionShape,
            QueryParams);

    UE_LOG(LogEMRAbilityItemBox, Verbose, TEXT("HasClearanceForPlacement: Location=%s HalfExtent=%s Overlap=%d"),
        *DesiredTransform.GetLocation().ToCompactString(), *HalfExtent.ToCompactString(), bBlocking);

    return !bBlocking;
}


FVector UEMRGameplayAbility_PlaceItemBox::GetItemBoxHalfExtent(const AEMRItemBox& ItemBox) const
{
    if (const UStaticMeshComponent* Mesh = ItemBox.FindComponentByClass<UStaticMeshComponent>())
    {
        const FVector Extent = Mesh->Bounds.BoxExtent;
        if (!Extent.IsNearlyZero())
        {
            return Extent;
        }
    }

    return MinimumHalfExtent;
}


void UEMRGameplayAbility_PlaceItemBox::NotifyPlacementFailure(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo) const
{
    UE_LOG(LogEMRAbilityItemBox, Warning, TEXT("NotifyPlacementFailure: Ability=%s HandleValid=%d"), *GetName(), Handle.IsValid());
    if (!ActorInfo)
    {
        return;
    }

    if (UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get())
    {
        FGameplayTagContainer FailureTags;
        FailureTags.AddTag(EMRTags::Event::ItemBox::Place);
        ASC->NotifyAbilityFailed(Handle, const_cast<UEMRGameplayAbility_PlaceItemBox*>(this), FailureTags);
    }
}
