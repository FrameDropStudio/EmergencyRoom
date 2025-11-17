#include "GAS/Abilities/EMRGameplayAbility_PlaceItemBox.h"

#include "AbilitySystemComponent.h"
#include "EMRTags.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRItemBox.h"
#include "GameFramework/Character.h"
#include "Components/StaticMeshComponent.h"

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
                return false;
        }

        AEMRItemBox* CarriedItemBox = nullptr;
        const bool bHasBox = TryGetCarriedItemBox(ActorInfo, CarriedItemBox);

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
        Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

        ACharacter* Character = GetAvatarCharacter();
        if (!Character)
        {
                EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
                return;
        }

        AEMRItemBox* CarriedItemBox = TriggerEventData ? Cast<AEMRItemBox>(TriggerEventData->Target) : nullptr;
        if (!CarriedItemBox && TriggerEventData)
        {
                CarriedItemBox = Cast<AEMRItemBox>(TriggerEventData->OptionalObject);
        }

        if (!CarriedItemBox)
        {
                TryGetCarriedItemBox(ActorInfo, CarriedItemBox);
        }

        if (!CarriedItemBox)
        {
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

        if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
        {
                NotifyPlacementFailure(Handle, ActorInfo);
                EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
                return;
        }

        if (HasAuthority(&ActivationInfo))
        {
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
                return false;
        }

        TArray<AActor*> AttachedActors;
        Character->GetAttachedActors(AttachedActors);

        for (AActor* AttachedActor : AttachedActors)
        {
                if (!AttachedActor)
                {
                        continue;
                }

                if (AEMRItemBox* ItemBox = Cast<AEMRItemBox>(AttachedActor))
                {
                        if (UEMRCarryableComponent* Carryable = ItemBox->GetCarryableComponent())
                        {
                                if (Carryable->IsCarried() && ItemBox->GetAttachParentActor() == Character)
                                {
                                        OutItemBox = ItemBox;
                                        return true;
                                }
                        }
                }
        }

        return false;
}

bool UEMRGameplayAbility_PlaceItemBox::TryBuildPlacementTransform(ACharacter& Character, const AEMRItemBox& ItemBox, FTransform& OutTransform) const
{
        UWorld* World = GetWorld();
        if (!World)
        {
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

        FHitResult HitResult;
        FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ItemBoxPlacementTrace), false, &Character);
        QueryParams.AddIgnoredActor(&ItemBox);

        const bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
        if (!bHit || !HitResult.bBlockingHit)
        {
                return false;
        }

        FTransform CandidateTransform;
        if (!ValidatePlacementHit(Character, HitResult, CandidateTransform))
        {
                return false;
        }

        if (!HasClearanceForPlacement(*World, CandidateTransform, ItemBox, &Character))
        {
                return false;
        }

        OutTransform = CandidateTransform;
        return true;
}

bool UEMRGameplayAbility_PlaceItemBox::ValidatePlacementHit(const ACharacter& Character, const FHitResult& HitResult, FTransform& OutTransform) const
{
        const float DistanceFromCharacter = FVector::Dist(Character.GetActorLocation(), HitResult.Location);
        if (DistanceFromCharacter > MaxPlacementDistance)
        {
                return false;
        }

        const float SurfaceDot = FVector::DotProduct(HitResult.Normal.GetSafeNormal(), FVector::UpVector);
        const float SurfaceAngle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(SurfaceDot, -1.f, 1.f)));
        if (SurfaceAngle > MaxSurfaceAngleDegrees)
        {
                return false;
        }

        const FVector Forward = Character.GetBaseAimRotation().Vector();
        const FVector ProjectedForward = FVector::VectorPlaneProject(Forward, HitResult.Normal).GetSafeNormal();
        const FVector ForwardToUse = ProjectedForward.IsNearlyZero() ? FVector::ForwardVector : ProjectedForward;

        const FRotator PlacementRotation = FRotationMatrix::MakeFromXZ(ForwardToUse, HitResult.Normal).Rotator();
        OutTransform = FTransform(PlacementRotation, HitResult.Location);

        return true;
}

bool UEMRGameplayAbility_PlaceItemBox::HasClearanceForPlacement(const UWorld& World, const FTransform& DesiredTransform, const AEMRItemBox& ItemBox, const AActor* ActorToIgnore) const
{
        const UStaticMeshComponent* Mesh = ItemBox.FindComponentByClass<UStaticMeshComponent>();
        const FVector MeshExtent = Mesh ? Mesh->Bounds.BoxExtent : FVector::ZeroVector;
        const FVector HalfExtent = MeshExtent.IsNearlyZero() ? MinimumHalfExtent : MeshExtent;

        const FCollisionShape CollisionShape = FCollisionShape::MakeBox(HalfExtent);
        FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ItemBoxPlacementOverlap), false, ActorToIgnore);
        QueryParams.AddIgnoredActor(&ItemBox);

        return !World.OverlapBlockingTestByChannel(
                DesiredTransform.GetLocation(),
                DesiredTransform.GetRotation(),
                ECC_WorldDynamic,
                CollisionShape,
                QueryParams);
}

void UEMRGameplayAbility_PlaceItemBox::NotifyPlacementFailure(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo) const
{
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
