#include "Interaction/EMROxygenMachine.h"

#include "AbilitySystemComponent.h"
#include "CableComponent.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Engine/Attenuation.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMROxygenMask.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Net/UnrealNetwork.h"
#include "Subsystems/EMRTreatmentSubsystem.h"
#include "TimerManager.h"

#define OXY_LOG(Format, ...) UE_LOG(LogTemp, Warning, TEXT("[OxygenMachine] " Format), ##__VA_ARGS__)

AEMROxygenMachine::AEMROxygenMachine()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(true);

    MachineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MachineMesh"));
    SetRootComponent(MachineMesh);
    MachineMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    MachineMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    MachineMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

    MaskHomeAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("MaskHomeAnchor"));
    MaskHomeAnchor->SetupAttachment(GetRootComponent());

    MaskCable = CreateDefaultSubobject<UCableComponent>(TEXT("MaskCable"));
    MaskCable->SetupAttachment(MaskHomeAnchor);
    MaskCable->bAttachStart = true;
    MaskCable->bAttachEnd = true;
    MaskCable->CableLength = 120.0f;
    MaskCable->NumSegments = 12;
    MaskCable->SolverIterations = 6;
    MaskCable->CableWidth = 1.25f;
    MaskCable->CableGravityScale = 1.0f;
    MaskCable->bEnableCollision = true;
    MaskCable->CollisionFriction = 0.2f;
    MaskCable->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    MaskCable->SetCollisionResponseToAllChannels(ECR_Ignore);
    MaskCable->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    MaskCable->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
    MaskCable->SetVisibility(true, true);
    MaskCable->SetHiddenInGame(false);

    InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));

    TreatmentLoopAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("TreatmentLoopAudioComponent"));
    TreatmentLoopAudioComponent->SetupAttachment(GetRootComponent());
    TreatmentLoopAudioComponent->bAutoActivate = false;
    TreatmentLoopAudioComponent->bAllowSpatialization = true;
    TreatmentLoopAudioComponent->bOverrideAttenuation = true;
}

void AEMROxygenMachine::BeginPlay()
{
    Super::BeginPlay();

    if (InteractableComponent)
    {
        InteractableComponent->SetInteractionEventTag(EMRTags::Machine::Oxygen);
        if (InteractableComponent->GetDisplayName().IsEmpty())
        {
            InteractableComponent->SetDisplayName(FText::FromString(TEXT("Oxygen Machine")));
        }
    }

    if (MaskActor)
    {
        MaskActor->SetOwningMachine(this);
        if (HasAuthority())
        {
            MaskActor->AttachToMachineHome();
        }
    }
    else if (HasAuthority())
    {
        UE_LOG(LogTemp, Warning, TEXT("[OxygenMachine] Missing MaskActor on %s"), *GetNameSafe(this));
    }

    if (TreatmentLoopAudioComponent)
    {
        TreatmentLoopAudioComponent->SetSound(TreatmentLoopSound);
        TreatmentLoopAudioComponent->bOverrideAttenuation = true;
        TreatmentLoopAudioComponent->AttenuationOverrides.bAttenuate = true;
        TreatmentLoopAudioComponent->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
        TreatmentLoopAudioComponent->AttenuationOverrides.AttenuationShapeExtents = FVector(TreatmentLoopHearRadius);
        TreatmentLoopAudioComponent->AttenuationOverrides.FalloffDistance = 0.0f;
    }

    UpdateMaskCable();
    RefreshInteractableState();
    RefreshTreatmentLoopAudioPlayback();
}

void AEMROxygenMachine::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UpdateMaskCable();
    RefreshInteractableState();

    if (!HasAuthority())
    {
        return;
    }

    if (CurrentMover && !IsValid(CurrentMover))
    {
        StopMove(nullptr);
    }

    if (bTreatmentActive && (!CurrentPatient || IsPatientLeaving(CurrentPatient)))
    {
        CancelTreatment();
    }
}

void AEMROxygenMachine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMROxygenMachine, CurrentMover);
    DOREPLIFETIME(AEMROxygenMachine, CurrentPatient);
    DOREPLIFETIME(AEMROxygenMachine, bTreatmentActive);
}

FGameplayEventData AEMROxygenMachine::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    FGameplayEventData EventData;

    if (CurrentMover && InterActor && CurrentMover != InterActor)
    {
        return EventData;
    }

    EventData.EventTag = EMRTags::Machine::Oxygen;
    EventData.Instigator = InterActor;
    EventData.Target = nullptr;
    EventData.OptionalObject = this;
    return EventData;
}

FText AEMROxygenMachine::GetInteractableDisplayName_Implementation() const
{
    if (InteractableComponent)
    {
        return InteractableComponent->GetDisplayName();
    }

    return FText::FromString(GetName());
}

bool AEMROxygenMachine::IsInteractableEnabled_Implementation() const
{
    if (InteractableComponent && !InteractableComponent->IsEnabled())
    {
        return false;
    }

    if (!MaskActor)
    {
        return false;
    }

    if (IsMaskInUse())
    {
        return false;
    }

    return true;
}

void AEMROxygenMachine::ToggleMove(AEMRPlayerCharacter* Player)
{
    if (!Player)
    {
        return;
    }

    if (CurrentMover == Player)
    {
        StopMove(Player);
        return;
    }

    TryStartMove(Player);
}

void AEMROxygenMachine::TryStartMove(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    if (!MaskActor)
    {
        return;
    }

    if (CurrentMover && CurrentMover != Player)
    {
        return;
    }

    if (IsMaskInUse() || bTreatmentActive)
    {
        return;
    }

    CurrentMover = Player;
    AttachToMover(Player);

    if (UCharacterMovementComponent* MovementComponent = Player->GetCharacterMovement())
    {
        CachedMoverMaxWalkSpeed = MovementComponent->MaxWalkSpeed;
        MovementComponent->MaxWalkSpeed = MovementComponent->MaxWalkSpeed * MoveSpeedMultiplier;
    }

    Player->Client_BeginOxygenMove(this);
    ForceNetUpdate();
}

void AEMROxygenMachine::StopMove(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority())
    {
        return;
    }

    if (Player && CurrentMover && CurrentMover != Player)
    {
        return;
    }

    AEMRPlayerCharacter* Mover = CurrentMover;
    CurrentMover = nullptr;
    DetachFromMover();

    if (Mover && IsValid(Mover))
    {
        if (UCharacterMovementComponent* MovementComponent = Mover->GetCharacterMovement())
        {
            MovementComponent->MaxWalkSpeed = CachedMoverMaxWalkSpeed > 0.0f
                ? CachedMoverMaxWalkSpeed
                : MovementComponent->MaxWalkSpeed;
        }

        Mover->Client_EndOxygenMove(this);
    }

    CachedMoverMaxWalkSpeed = 0.0f;
    ForceNetUpdate();
}

void AEMROxygenMachine::BeginLocalMoveDriver(AEMRPlayerCharacter* Player)
{
    if (!Player || !Player->IsLocallyControlled())
    {
        return;
    }

    LocalMoveDriver = Player;
    AttachToMover(Player);
}

void AEMROxygenMachine::EndLocalMoveDriver(AEMRPlayerCharacter* Player)
{
    if (Player && LocalMoveDriver.Get() != Player)
    {
        return;
    }

    LocalMoveDriver.Reset();
    DetachFromMover();
}

void AEMROxygenMachine::OnRep_CurrentMover()
{
    if (CurrentMover)
    {
        AttachToMover(CurrentMover.Get());
    }
    else
    {
        DetachFromMover();
    }
}

void AEMROxygenMachine::OnRep_TreatmentActive()
{
    RefreshTreatmentLoopAudioPlayback();
}

void AEMROxygenMachine::AttachToMover(AEMRPlayerCharacter* Player)
{
    if (!Player)
    {
        return;
    }

    if (GetAttachParentActor() != Player)
    {
        DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        const bool bAttached = AttachToActor(Player, FAttachmentTransformRules::KeepWorldTransform);
        if (!bAttached)
        {
            return;
        }
    }
}

void AEMROxygenMachine::DetachFromMover()
{
    if (GetAttachParentActor())
    {
        DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    }
}

bool AEMROxygenMachine::TryAttachMaskToPatient(AEMRPlayerCharacter* Player, AEMRPatient* Patient, const FHitResult& HitResult)
{
    if (!HasAuthority() || !Player || !Patient)
    {
        OXY_LOG("TryAttachMaskToPatient: Invalid authority or actors. HasAuthority=%d Player=%s Patient=%s.",
            HasAuthority(),
            *GetNameSafe(Player),
            *GetNameSafe(Patient));
        return false;
    }

    if (!HitResult.bBlockingHit)
    {
        OXY_LOG("TryAttachMaskToPatient: Missing blocking hit. Player=%s Patient=%s.",
            *GetNameSafe(Player),
            *GetNameSafe(Patient));
        return false;
    }

    if (!MaskActor || MaskActor->IsMaskAttached())
    {
        OXY_LOG("TryAttachMaskToPatient: Mask missing or already attached. Mask=%s Attached=%d.",
            *GetNameSafe(MaskActor),
            MaskActor ? MaskActor->IsMaskAttached() : 0);
        return false;
    }

    if (!MaskActor->IsCarriedBy(Player))
    {
        OXY_LOG("TryAttachMaskToPatient: Mask not carried by player. Player=%s Mask=%s AttachParent=%s.",
            *GetNameSafe(Player),
            *GetNameSafe(MaskActor),
            MaskActor ? *GetNameSafe(MaskActor->GetAttachParentActor()) : TEXT("None"));
        return false;
    }

    if (!IsMaskWithinDistanceLimit(MaskActor->GetActorLocation()))
    {
        OXY_LOG("TryAttachMaskToPatient: Mask is too far from machine. Machine=%s Mask=%s Limit=%.2f Distance=%.2f.",
            *GetNameSafe(this),
            *GetNameSafe(MaskActor),
            MaxMaskDistanceFromMachine,
            FVector::Dist(GetActorLocation(), MaskActor->GetActorLocation()));
        return false;
    }

    if (CurrentMover)
    {
        OXY_LOG("TryAttachMaskToPatient: Machine is moving. Mover=%s Player=%s.",
            *GetNameSafe(CurrentMover),
            *GetNameSafe(Player));
        return false;
    }

    if (bTreatmentActive || IsPatientLeaving(Patient))
    {
        OXY_LOG("TryAttachMaskToPatient: Treatment active or patient leaving. Active=%d Leaving=%d Patient=%s.",
            bTreatmentActive,
            IsPatientLeaving(Patient),
            *GetNameSafe(Patient));
        return false;
    }

    if (!DoesPatientNeedOxygen(Patient))
    {
        OXY_LOG("TryAttachMaskToPatient: Patient does not need oxygen. Patient=%s.", *GetNameSafe(Patient));
        return false;
    }

    if (!Patient->CanReceiveTreatment())
    {
        OXY_LOG("TryAttachMaskToPatient: Patient cannot receive treatment. Patient=%s.", *GetNameSafe(Patient));
        return false;
    }

    USkeletalMeshComponent* PatientMesh = ResolvePatientMeshFor(Patient);
    if (!PatientMesh || !PatientMesh->DoesSocketExist(PatientMaskSocketName))
    {
        OXY_LOG("TryAttachMaskToPatient: Patient mesh/socket missing. Patient=%s Mesh=%s Socket=%s.",
            *GetNameSafe(Patient),
            *GetNameSafe(PatientMesh),
            *PatientMaskSocketName.ToString());
        return false;
    }

#if !(UE_BUILD_SHIPPING)
    DebugDrawMaskTargetsForPatient(Patient);
#endif

    if (!IsMaskPlacementValid(PatientMesh, HitResult))
    {
        const FName InteractionSocketName = PatientMaskInteractSocketName.IsNone()
            ? PatientMaskSocketName
            : PatientMaskInteractSocketName;
        const FVector SocketLocation = PatientMesh->GetSocketLocation(InteractionSocketName);
        OXY_LOG("TryAttachMaskToPatient: Placement invalid. Patient=%s Socket=%s SocketLoc=%s HitLoc=%s Tol=%.2f.",
            *GetNameSafe(Patient),
            *InteractionSocketName.ToString(),
            *SocketLocation.ToString(),
            *HitResult.ImpactPoint.ToString(),
            MaskPlacementToleranceRadius);
        return false;
    }

    MaskActor->AttachToPatient(PatientMesh, PatientMaskSocketName, MaskAttachOffset);
    CurrentPatient = Patient;
    SetTreatmentActive(true);
    StartTreatmentTimer();
    OXY_LOG("TryAttachMaskToPatient: Success. Player=%s Patient=%s Mask=%s.",
        *GetNameSafe(Player),
        *GetNameSafe(Patient),
        *GetNameSafe(MaskActor));
    ForceNetUpdate();
    return true;
}

bool AEMROxygenMachine::IsMaskInUse() const
{
    if (!MaskActor)
    {
        return false;
    }

    if (MaskActor->IsMaskAttached())
    {
        return true;
    }

    if (UEMRCarryableComponent* Carryable = MaskActor->GetCarryableComponent())
    {
        if (Carryable->IsCarried())
        {
            return true;
        }
    }

    return MaskActor->IsMaskCarried();
}

void AEMROxygenMachine::UpdateMaskCable()
{
    if (!MaskCable || !MaskActor)
    {
        return;
    }

    UStaticMeshComponent* MaskMesh = MaskActor->FindComponentByClass<UStaticMeshComponent>();
    if (!MaskMesh)
    {
        return;
    }

    MaskCable->bAttachStart = true;
    MaskCable->bAttachEnd = true;
    if (MaskCable->GetAttachedComponent() != MaskMesh || MaskCable->AttachEndToSocketName != MaskCableSocketName)
    {
        MaskCable->SetAttachEndToComponent(MaskMesh, MaskCableSocketName);
    }
    MaskCable->EndLocation = FVector::ZeroVector;
}

void AEMROxygenMachine::RefreshInteractableState()
{
    if (InteractableComponent)
    {
        const bool bEnabled = MaskActor && !IsMaskInUse();
        InteractableComponent->SetEnabled(bEnabled);
    }
}

void AEMROxygenMachine::StartTreatmentTimer()
{
    if (!HasAuthority() || !CurrentPatient)
    {
        return;
    }

    float DelaySeconds = 0.0f;
    if (const AEMRNightShiftGameState* NightShiftState = GetWorld() ? GetWorld()->GetGameState<AEMRNightShiftGameState>() : nullptr)
    {
        if (const UEMRDifficultyTuningData* Tuning = NightShiftState->GetDifficultyTuning())
        {
            const UEMRNightShiftDefinition* Definition = NightShiftState->GetCurrentNightShiftDefinition();
            const EEMRNightShiftDifficultyTier Difficulty = Definition ? Definition->DifficultyTier : EEMRNightShiftDifficultyTier::Calm;
            DelaySeconds = Tuning->GetOxygenTreatmentCompletionDelay(Difficulty);
        }
    }

    ClearTreatmentTimer();

    if (DelaySeconds <= 0.0f)
    {
        HandleTreatmentComplete();
        return;
    }

    GetWorldTimerManager().SetTimer(
        TreatmentTimerHandle,
        this,
        &ThisClass::HandleTreatmentComplete,
        DelaySeconds,
        false);
}

void AEMROxygenMachine::ClearTreatmentTimer()
{
    if (!HasAuthority())
    {
        return;
    }

    if (TreatmentTimerHandle.IsValid())
    {
        GetWorldTimerManager().ClearTimer(TreatmentTimerHandle);
    }
}

void AEMROxygenMachine::HandleTreatmentComplete()
{
    if (!HasAuthority() || !bTreatmentActive || !CurrentPatient)
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World || !World->GetGameInstance())
    {
        return;
    }

    UEMRTreatmentSubsystem* TreatmentSubsystem = World->GetGameInstance()->GetSubsystem<UEMRTreatmentSubsystem>();
    if (!TreatmentSubsystem)
    {
        return;
    }

    TreatmentSubsystem->CompleteTreatmentForPatient(CurrentPatient, EMRTags::Abilities::Treatment::Oxygen, true);

    Multicast_PlayTreatmentCompletedSound();
    SetTreatmentActive(false);
    CurrentPatient = nullptr;
    ClearTreatmentTimer();

    if (MaskActor)
    {
        MaskActor->ReturnToMachine();
    }

    ForceNetUpdate();
}

void AEMROxygenMachine::CancelTreatment()
{
    if (!HasAuthority())
    {
        return;
    }

    SetTreatmentActive(false);
    CurrentPatient = nullptr;
    ClearTreatmentTimer();

    if (MaskActor)
    {
        MaskActor->ReturnToMachine();
    }

    ForceNetUpdate();
}

void AEMROxygenMachine::SetTreatmentActive(bool bNewActive)
{
    if (bTreatmentActive == bNewActive)
    {
        return;
    }

    bTreatmentActive = bNewActive;
    RefreshTreatmentLoopAudioPlayback();

    if (HasAuthority())
    {
        ForceNetUpdate();
    }
}

void AEMROxygenMachine::RefreshTreatmentLoopAudioPlayback()
{
    if (GetNetMode() == NM_DedicatedServer || !TreatmentLoopAudioComponent)
    {
        return;
    }

    TreatmentLoopAudioComponent->SetSound(TreatmentLoopSound);

    if (bTreatmentActive && TreatmentLoopSound)
    {
        TreatmentLoopAudioComponent->FadeIn(TreatmentLoopFadeInSeconds, 1.0f, 0.0f);
    }
    else if (TreatmentLoopAudioComponent->IsPlaying())
    {
        TreatmentLoopAudioComponent->FadeOut(TreatmentLoopFadeOutSeconds, 0.0f);
    }
}

void AEMROxygenMachine::Multicast_PlayTreatmentCompletedSound_Implementation()
{
    if (GetNetMode() == NM_DedicatedServer || !TreatmentCompletedSound)
    {
        return;
    }

    UGameplayStatics::PlaySoundAtLocation(this, TreatmentCompletedSound, GetActorLocation());
}

bool AEMROxygenMachine::IsMaskPlacementValid(const USkeletalMeshComponent* PatientMesh, const FHitResult& HitResult) const
{
    if (!PatientMesh || PatientMaskSocketName.IsNone())
    {
        return false;
    }

    const FName InteractionSocketName = PatientMaskInteractSocketName.IsNone()
        ? PatientMaskSocketName
        : PatientMaskInteractSocketName;

    if (!PatientMesh->DoesSocketExist(InteractionSocketName))
    {
        return false;
    }

    const FVector SocketLocation = PatientMesh->GetSocketLocation(InteractionSocketName);
    const FVector HitLocation = HitResult.ImpactPoint;
    const float Distance = FVector::Dist(SocketLocation, HitLocation);
    return Distance <= MaskPlacementToleranceRadius;
}

bool AEMROxygenMachine::IsMaskWithinDistanceLimit(const FVector& MaskWorldLocation) const
{
    if (MaxMaskDistanceFromMachine <= 0.0f)
    {
        return true;
    }

    const float DistanceSq = FVector::DistSquared(GetActorLocation(), MaskWorldLocation);
    return DistanceSq <= FMath::Square(MaxMaskDistanceFromMachine);
}

bool AEMROxygenMachine::IsMaskPlacementSocketAimed(const AEMRPatient* Patient, const FHitResult& HitResult) const
{
    if (!Patient || !HitResult.bBlockingHit)
    {
        return false;
    }

    USkeletalMeshComponent* PatientMesh = ResolvePatientMeshFor(Patient);
    if (!PatientMesh || !PatientMesh->DoesSocketExist(PatientMaskSocketName))
    {
        return false;
    }

    return IsMaskPlacementValid(PatientMesh, HitResult);
}

bool AEMROxygenMachine::DoesPatientNeedOxygen(const AEMRPatient* Patient) const
{
    if (!Patient)
    {
        return false;
    }

    UWorld* World = GetWorld();
    if (!World || !World->GetGameInstance())
    {
        return false;
    }

    UEMRTreatmentSubsystem* TreatmentSubsystem = World->GetGameInstance()->GetSubsystem<UEMRTreatmentSubsystem>();
    if (!TreatmentSubsystem)
    {
        return false;
    }

    const FGameplayTagContainer NeededTreatments = TreatmentSubsystem->GetTreatmentsFromPatient(const_cast<AEMRPatient*>(Patient));
    return NeededTreatments.HasTagExact(EMRTags::Abilities::Treatment::Oxygen);
}

bool AEMROxygenMachine::IsPatientLeaving(const AEMRPatient* Patient) const
{
    if (!Patient)
    {
        return true;
    }

    if (const UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent())
    {
        return ASC->HasMatchingGameplayTag(EMRTags::Patient::Phase::Leaving);
    }

    return false;
}

USkeletalMeshComponent* AEMROxygenMachine::ResolvePatientMeshFor(const AEMRPatient* Patient) const
{
    if (!Patient)
    {
        return nullptr;
    }

    if (PatientMeshComponentTag != NAME_None)
    {
        const TArray<UActorComponent*> TaggedComponents = Patient->GetComponentsByTag(
            USkeletalMeshComponent::StaticClass(),
            PatientMeshComponentTag);
        if (TaggedComponents.Num() > 0)
        {
            if (USkeletalMeshComponent* TaggedMesh = Cast<USkeletalMeshComponent>(TaggedComponents[0]))
            {
                return TaggedMesh;
            }
        }
    }

    if (PatientMeshComponentName != NAME_None)
    {
        TArray<USkeletalMeshComponent*> MeshComponents;
        Patient->GetComponents<USkeletalMeshComponent>(MeshComponents);
        for (USkeletalMeshComponent* MeshComponent : MeshComponents)
        {
            if (MeshComponent && MeshComponent->GetFName() == PatientMeshComponentName)
            {
                return MeshComponent;
            }
        }
    }

    return Patient->GetMesh();
}

#if !(UE_BUILD_SHIPPING)
void AEMROxygenMachine::DebugDrawMaskTargetsForPatient(const AEMRPatient* Patient) const
{
    if (!Patient)
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    USkeletalMeshComponent* PatientMesh = ResolvePatientMeshFor(Patient);
    if (!PatientMesh)
    {
        return;
    }

    const FName InteractionSocketName = PatientMaskInteractSocketName.IsNone()
        ? PatientMaskSocketName
        : PatientMaskInteractSocketName;

    if (InteractionSocketName != NAME_None && PatientMesh->DoesSocketExist(InteractionSocketName))
    {
        const FVector InteractionSocketLocation = PatientMesh->GetSocketLocation(InteractionSocketName);
        DrawDebugSphere(World, InteractionSocketLocation, MaskPlacementToleranceRadius, 16, FColor::Yellow, false, 0.0f, 0, 0.5f);
    }

    if (PatientMaskSocketName != NAME_None && PatientMesh->DoesSocketExist(PatientMaskSocketName))
    {
        const FVector MaskSocketLocation = PatientMesh->GetSocketLocation(PatientMaskSocketName);
        DrawDebugSphere(World, MaskSocketLocation, 3.0f, 12, FColor::Cyan, false, 0.0f, 0, 0.4f);
    }
}
#endif

#undef OXY_LOG
