#include "Interaction/EMRIntravenousMedicationStand.h"

#include "AbilitySystemComponent.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Components/ArrowComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GAS/EMRTags.h"
#include "GameplayEffectTypes.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Interaction/EMRTreatmentBed.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "NavigationSystem.h"
#include "Shop/EMRItemActor.h"
#include "Subsystems/EMRTreatmentSubsystem.h"
#include "TimerManager.h"

AEMRIntravenousMedicationStand::AEMRIntravenousMedicationStand()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;

    StandMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandMesh"));
    SetRootComponent(StandMesh);
    StandMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    StandMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    StandMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

    CannulaMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CannulaMesh"));
    CannulaMesh->SetupAttachment(GetRootComponent());
    CannulaMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CannulaMesh->SetMobility(EComponentMobility::Movable);
    CannulaMesh->SetVisibility(bCannulaActive, true);
    CannulaMesh->SetHiddenInGame(!bCannulaActive);

    BagMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BagMesh"));
    BagMesh->SetupAttachment(GetRootComponent());
    BagMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BagMesh->SetVisibility(false, true);
    BagMesh->SetHiddenInGame(true);

    BagInteriorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BagInteriorMesh"));
    BagInteriorMesh->SetupAttachment(BagMesh);
    BagInteriorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BagInteriorMesh->SetVisibility(false, true);
    BagInteriorMesh->SetHiddenInGame(true);

    TubeStartAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TubeStartAnchor"));
    TubeStartAnchor->SetupAttachment(GetRootComponent());

    TubeSpline = CreateDefaultSubobject<USplineComponent>(TEXT("TubeSpline"));
    TubeSpline->SetupAttachment(GetRootComponent());
    TubeSpline->SetClosedLoop(false);

    TubeSplineMesh = CreateDefaultSubobject<USplineMeshComponent>(TEXT("TubeSplineMesh"));
    TubeSplineMesh->SetupAttachment(GetRootComponent());
    TubeSplineMesh->SetMobility(EComponentMobility::Movable);
    TubeSplineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TubeSplineMesh->SetVisibility(false, true);
    TubeSplineMesh->SetHiddenInGame(true);

    OperatorLockPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("OperatorLockPoint"));
    OperatorLockPoint->SetupAttachment(GetRootComponent());
    OperatorLockPoint->SetArrowColor(FLinearColor::Blue);
    OperatorLockPoint->bIsScreenSizeScaled = true;

    OperatorExitPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("OperatorExitPoint"));
    OperatorExitPoint->SetupAttachment(GetRootComponent());
    OperatorExitPoint->SetArrowColor(FLinearColor::Yellow);
    OperatorExitPoint->bIsScreenSizeScaled = true;

    InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
}

void AEMRIntravenousMedicationStand::BeginPlay()
{
    Super::BeginPlay();

    if (InteractableComponent)
    {
        InteractableComponent->SetInteractionEventTag(EMRTags::Machine::IntravenousMedication);
        if (InteractableComponent->GetDisplayName().IsEmpty())
        {
            InteractableComponent->SetDisplayName(FText::FromString(TEXT("Intravenous Medication")));
        }
    }

    UpdateBagVisuals();
    UpdateBagFillMaterial();
    UpdateTubeSpline();
}

void AEMRIntravenousMedicationStand::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UpdateTubeSpline();

    if (!HasAuthority())
    {
        return;
    }

    UpdateCurrentPatient();

    if (CurrentOperator && !IsValid(CurrentOperator))
    {
        StopTreatment(nullptr, true);
    }
    else if (CurrentOperator && (!CurrentPatient || IsPatientLeaving(CurrentPatient)))
    {
        StopTreatment(CurrentOperator, true);
    }

    if (bCompletionPending && (!CurrentPatient || IsPatientLeaving(CurrentPatient)))
    {
        ClearCompletionTimer();
        StopBagDepletion();
        ForceNetUpdate();
    }

    if (bCannulaActive && CurrentPatient && !bCompletionPending && !bCannulaMovementPaused)
    {
        UpdateCannulaMovement(DeltaSeconds);
    }

    if (bBagDepleting && BagDepleteDuration > 0.0f)
    {
        const float TimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
        const float Elapsed = FMath::Max(TimeSeconds - BagDepleteStartTime, 0.0f);
        const float Alpha = FMath::Clamp(Elapsed / BagDepleteDuration, 0.0f, 1.0f);
        const float NewFill = FMath::Clamp(BagDepleteStartFill * (1.0f - Alpha), 0.0f, BagDepleteStartFill);

        if (!FMath::IsNearlyEqual(NewFill, BagFillNormalized, KINDA_SMALL_NUMBER))
        {
            BagFillNormalized = NewFill;
            UpdateBagFillMaterial();
            UpdateBagVisuals();
        }

        BagFillNetUpdateAccumulator += DeltaSeconds;
        if (BagFillNetUpdateAccumulator >= BagFillNetUpdateInterval)
        {
            BagFillNetUpdateAccumulator = 0.0f;
            ForceNetUpdate();
        }

        if (Alpha >= 1.0f)
        {
            CompleteBagDepletion();
        }
    }
}

void AEMRIntravenousMedicationStand::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRIntravenousMedicationStand, CurrentPatient);
    DOREPLIFETIME(AEMRIntravenousMedicationStand, CurrentOperator);
    DOREPLIFETIME(AEMRIntravenousMedicationStand, CannulaOffset);
    DOREPLIFETIME(AEMRIntravenousMedicationStand, bCannulaActive);
    DOREPLIFETIME(AEMRIntravenousMedicationStand, bCannulaAttached);
    DOREPLIFETIME(AEMRIntravenousMedicationStand, bCompletionPending);
    DOREPLIFETIME(AEMRIntravenousMedicationStand, bBagInstalled);
    DOREPLIFETIME(AEMRIntravenousMedicationStand, BagFillNormalized);
}

FGameplayEventData AEMRIntravenousMedicationStand::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    FGameplayEventData EventData;
    EventData.EventTag = EMRTags::Machine::IntravenousMedication;
    EventData.Instigator = InterActor;
    EventData.Target = CurrentPatient;
    EventData.OptionalObject = this;
    return EventData;
}

FText AEMRIntravenousMedicationStand::GetInteractableDisplayName_Implementation() const
{
    if (InteractableComponent)
    {
        return InteractableComponent->GetDisplayName();
    }

    return FText::FromString(GetName());
}

bool AEMRIntravenousMedicationStand::IsInteractableEnabled_Implementation() const
{
    if (InteractableComponent && !InteractableComponent->IsEnabled())
    {
        return false;
    }

    if (bCompletionPending || CurrentOperator)
    {
        return false;
    }

    if (!CurrentPatient)
    {
        return false;
    }

    if (IsPatientLeaving(CurrentPatient))
    {
        return false;
    }

    if (!DoesPatientNeedTreatment(CurrentPatient))
    {
        return false;
    }

    return HasValidSocket(CurrentPatient);
}

void AEMRIntravenousMedicationStand::TryStartTreatment(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    if (CurrentOperator && CurrentOperator != Player)
    {
        return;
    }

    if (bCompletionPending || !CurrentPatient || IsPatientLeaving(CurrentPatient))
    {
        return;
    }

    if (!DoesPatientNeedTreatment(CurrentPatient))
    {
        return;
    }

    if (!HasValidSocket(CurrentPatient))
    {
        return;
    }

    if (!HasFullBag())
    {
        PlayBagCue(MissingBagCueTag, Player);
        return;
    }

    CurrentOperator = Player;
    LockOperator(Player);
    Player->Client_BeginIVTreatment(this, TreatmentInputMappingContext);

    bCannulaAttached = false;
    DetachCannulaFromPatient();
    bCannulaMovementPaused = false;
    GetWorldTimerManager().ClearTimer(MissPauseTimer);
    ServerCannulaOffset = CannulaOffset;
    ServerCannulaOffset.Z = 0.0f;
    CannulaOffset = ServerCannulaOffset;
    CannulaNetUpdateAccumulator = 0.0f;
    bCannulaActive = true;
    bHasCannulaTarget = false;
    UpdateCannulaVisibility();
    UpdateCannulaOpacity(IsCannulaWithinTolerance());
    ForceNetUpdate();
}

void AEMRIntravenousMedicationStand::StopTreatment(AEMRPlayerCharacter* Player, bool bFromCancel)
{
    if (!HasAuthority())
    {
        return;
    }

    if (Player && CurrentOperator && CurrentOperator != Player)
    {
        return;
    }

    if (Player)
    {
        UnlockOperator(Player);
        Player->Client_EndIVTreatment(this);
    }

    CurrentOperator = nullptr;
    bCannulaActive = false;
    bCannulaMovementPaused = false;
    GetWorldTimerManager().ClearTimer(MissPauseTimer);
    if (bFromCancel)
    {
        StopBagDepletion();
    }

    const bool bShouldDetach = bFromCancel || !bCannulaAttached;
    if (bShouldDetach)
    {
        DetachCannulaFromPatient();
        bCannulaAttached = false;
        ServerCannulaOffset = FVector::ZeroVector;
        ServerCannulaOffset.Z = 0.0f;
        CannulaOffset = ServerCannulaOffset;
        CannulaTargetOffset = FVector::ZeroVector;
        CannulaNetUpdateAccumulator = 0.0f;
        bHasCannulaTarget = false;
    }

    UpdateCannulaVisibility();
    UpdateCannulaOpacity(bCannulaAttached ? true : IsOffsetWithinTolerance(CannulaOffset));
    ForceNetUpdate();
}

void AEMRIntravenousMedicationStand::HandleConfirmPressed(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player || CurrentOperator != Player)
    {
        return;
    }

    if (!bCannulaActive || bCompletionPending || !CurrentPatient || bCannulaMovementPaused)
    {
        return;
    }

    const bool bSuccess = IsCannulaWithinTolerance();
    TriggerResultCue(bSuccess);

    if (bSuccess)
    {
        bCannulaAttached = true;
        bCannulaActive = false;
        bCannulaMovementPaused = false;
        GetWorldTimerManager().ClearTimer(MissPauseTimer);
        AttachCannulaToPatient();
        UpdateCannulaVisibility();
        UpdateCannulaOpacity(true);
        bCompletionPending = true;
        StartCompletionTimer();
        StopTreatment(Player, false);
        return;
    }

    bHasCannulaTarget = false;
    StartMissPause();
}

void AEMRIntravenousMedicationStand::TryInstallBag(AEMRPlayerCharacter* Player, AEMRItemActor* BagActor)
{
    if (!HasAuthority() || !Player || !BagActor)
    {
        return;
    }

    if (CurrentOperator || bCompletionPending)
    {
        return;
    }

    if (UEMRCarryableComponent* Carryable = BagActor->FindComponentByClass<UEMRCarryableComponent>())
    {
        if (!Carryable->IsCarried() || BagActor->GetAttachParentActor() != Player)
        {
            return;
        }
    }

    StopBagDepletion();
    bBagInstalled = true;
    BagFillNormalized = 1.0f;
    BagFillNetUpdateAccumulator = 0.0f;
    UpdateBagFillMaterial();
    UpdateBagVisuals();
    PlayBagCue(BagInstalledCueTag, Player);
    ForceNetUpdate();

    BagActor->Destroy();
}

void AEMRIntravenousMedicationStand::OnRep_CurrentPatient()
{
    ApplyCannulaOffset(CannulaOffset);
    UpdateCannulaVisibility();
    UpdateCannulaOpacity(IsOffsetWithinTolerance(CannulaOffset));
    if (bCannulaAttached)
    {
        AttachCannulaToPatient();
    }
}

void AEMRIntravenousMedicationStand::OnRep_CurrentOperator()
{
}

void AEMRIntravenousMedicationStand::OnRep_CannulaOffset()
{
    ApplyCannulaOffset(CannulaOffset);
    UpdateCannulaOpacity(IsOffsetWithinTolerance(CannulaOffset));
}

void AEMRIntravenousMedicationStand::OnRep_CannulaActive()
{
    UpdateCannulaVisibility();
    UpdateCannulaOpacity(IsOffsetWithinTolerance(CannulaOffset));
}

void AEMRIntravenousMedicationStand::OnRep_CannulaAttached()
{
    if (bCannulaAttached)
    {
        AttachCannulaToPatient();
    }
    else
    {
        DetachCannulaFromPatient();
    }
    UpdateCannulaVisibility();
    UpdateCannulaOpacity(bCannulaAttached ? true : IsOffsetWithinTolerance(CannulaOffset));
}

void AEMRIntravenousMedicationStand::OnRep_BagInstalled()
{
    UpdateBagVisuals();
    UpdateBagFillMaterial();
}

void AEMRIntravenousMedicationStand::OnRep_BagFill()
{
    UpdateBagFillMaterial();
    UpdateBagVisuals();
}

void AEMRIntravenousMedicationStand::UpdateCurrentPatient()
{
    AEMRPatient* BedPatient = AssignedBed ? AssignedBed->GetCurrentPatient() : nullptr;
    if (BedPatient != CurrentPatient)
    {
        if (CurrentOperator)
        {
            StopTreatment(CurrentOperator, true);
        }

        CurrentPatient = BedPatient;
        ClearCompletionTimer();
        StopBagDepletion();
        bCannulaMovementPaused = false;
        GetWorldTimerManager().ClearTimer(MissPauseTimer);
        DetachCannulaFromPatient();
        bCannulaAttached = false;
        ServerCannulaOffset = FVector::ZeroVector;
        ServerCannulaOffset.Z = 0.0f;
        CannulaOffset = ServerCannulaOffset;
        CannulaTargetOffset = FVector::ZeroVector;
        CannulaNetUpdateAccumulator = 0.0f;
        bHasCannulaTarget = false;
        bCannulaActive = false;
        bLoggedMissingSocket = false;
        UpdateCannulaVisibility();
        UpdateCannulaOpacity(false);
        UpdateBagVisuals();
        UpdateBagFillMaterial();
        ForceNetUpdate();
    }
}

void AEMRIntravenousMedicationStand::UpdateCannulaMovement(float DeltaSeconds)
{
    if (!CurrentPatient)
    {
        return;
    }

    if (!HasValidSocket(CurrentPatient))
    {
        return;
    }

    if (!bHasCannulaTarget)
    {
        PickNewCannulaTarget();
    }

    const FVector Direction = (CannulaTargetOffset - ServerCannulaOffset);
    const FVector Direction2D(Direction.X, Direction.Y, 0.0f);
    const float Distance = Direction.Size();
    const float Step = CannulaMoveSpeed * DeltaSeconds;

    if (Distance <= Step || Distance <= KINDA_SMALL_NUMBER)
    {
        ServerCannulaOffset = CannulaTargetOffset;
        bHasCannulaTarget = false;
    }
    else
    {
        ServerCannulaOffset += Direction2D.GetSafeNormal() * Step;
        ServerCannulaOffset.Z = 0.0f;
    }

    ApplyCannulaOffset(ServerCannulaOffset);
    UpdateCannulaOpacity(IsCannulaWithinTolerance());

    CannulaNetUpdateAccumulator += DeltaSeconds;
    if (CannulaNetUpdateAccumulator >= CannulaNetUpdateInterval)
    {
        CannulaOffset = ServerCannulaOffset;
        CannulaNetUpdateAccumulator = 0.0f;
        ForceNetUpdate();
    }
}

void AEMRIntravenousMedicationStand::ApplyCannulaOffset(const FVector& Offset)
{
    if (!CannulaMesh)
    {
        return;
    }

    if (!CurrentPatient)
    {
        CannulaMesh->SetVisibility(false, true);
        CannulaMesh->SetHiddenInGame(true);
        return;
    }

    USkeletalMeshComponent* PatientMesh = ResolvePatientMeshFor(CurrentPatient);
    if (!PatientMesh || !PatientMesh->DoesSocketExist(TargetSocketName))
    {
        CannulaMesh->SetVisibility(false, true);
        CannulaMesh->SetHiddenInGame(true);
        return;
    }

    const FTransform SocketWorld = PatientMesh->GetSocketTransform(TargetSocketName);
    const FQuat CombinedRotation = SocketWorld.GetRotation() * CannulaRotationOffset.Quaternion();
    const FVector WorldOffset(Offset.X, Offset.Y, 0.0f);
    const FVector WorldLocation = SocketWorld.GetLocation()
        + CombinedRotation.RotateVector(CannulaLocationOffset)
        + WorldOffset;
    CannulaMesh->SetWorldLocationAndRotation(WorldLocation, CombinedRotation, false, nullptr, ETeleportType::TeleportPhysics);
}

void AEMRIntravenousMedicationStand::UpdateCannulaVisibility()
{
    if (!CannulaMesh)
    {
        return;
    }

    const bool bVisible = (bCannulaActive || bCannulaAttached) && CurrentPatient != nullptr;
    CannulaMesh->SetVisibility(bVisible, true);
    CannulaMesh->SetHiddenInGame(!bVisible);
}

void AEMRIntravenousMedicationStand::UpdateCannulaOpacity(bool bInRange)
{
    if (!CannulaMesh)
    {
        return;
    }

    if (!CannulaMID)
    {
        CannulaMID = CannulaMesh->CreateDynamicMaterialInstance(0);
    }

    if (!CannulaMID || CannulaOpacityParameterName == NAME_None)
    {
        return;
    }

    const float TargetOpacity = bInRange ? CannulaReadyOpacity : CannulaDimOpacity;
    CannulaMID->SetScalarParameterValue(CannulaOpacityParameterName, TargetOpacity);
}

void AEMRIntravenousMedicationStand::PickNewCannulaTarget()
{
    CannulaTargetOffset = FVector(
        FMath::FRandRange(-CannulaBounds.X, CannulaBounds.X),
        FMath::FRandRange(-CannulaBounds.Y, CannulaBounds.Y),
        0.0f);
    bHasCannulaTarget = true;
}

bool AEMRIntravenousMedicationStand::IsCannulaWithinTolerance() const
{
    return IsOffsetWithinTolerance(ServerCannulaOffset);
}

bool AEMRIntravenousMedicationStand::IsOffsetWithinTolerance(const FVector& Offset) const
{
    const FVector2D Offset2D(Offset.X, Offset.Y);
    return Offset2D.SizeSquared() <= FMath::Square(TargetToleranceRadius);
}

void AEMRIntravenousMedicationStand::StartMissPause()
{
    if (!HasAuthority())
    {
        return;
    }

    if (MissPauseDuration <= 0.0f)
    {
        bCannulaMovementPaused = false;
        return;
    }

    bCannulaMovementPaused = true;
    GetWorldTimerManager().ClearTimer(MissPauseTimer);
    GetWorldTimerManager().SetTimer(
        MissPauseTimer,
        this,
        &ThisClass::HandleMissPauseTimer,
        MissPauseDuration,
        false);
}

void AEMRIntravenousMedicationStand::HandleMissPauseTimer()
{
    if (!HasAuthority())
    {
        return;
    }

    bCannulaMovementPaused = false;
    bHasCannulaTarget = false;
}


void AEMRIntravenousMedicationStand::AttachCannulaToPatient()
{
    if (!CannulaMesh || !CurrentPatient)
    {
        return;
    }

    USkeletalMeshComponent* PatientMesh = ResolvePatientMeshFor(CurrentPatient);
    if (!PatientMesh)
    {
        return;
    }

    CannulaMesh->AttachToComponent(PatientMesh, FAttachmentTransformRules::KeepWorldTransform);
}

void AEMRIntravenousMedicationStand::DetachCannulaFromPatient()
{
    if (!CannulaMesh)
    {
        return;
    }

    USceneComponent* AttachParent = CannulaMesh->GetAttachParent();
    if (!AttachParent)
    {
        return;
    }

    if (const AActor* ParentOwner = AttachParent->GetOwner())
    {
        if (ParentOwner->IsA<AEMRPatient>())
        {
            CannulaMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        }
    }
}

bool AEMRIntravenousMedicationStand::DoesPatientNeedTreatment(const AEMRPatient* Patient) const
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
    return NeededTreatments.HasTagExact(EMRTags::Abilities::Treatment::IntravenousMedication);
}

bool AEMRIntravenousMedicationStand::IsPatientLeaving(const AEMRPatient* Patient) const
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

bool AEMRIntravenousMedicationStand::HasValidSocket(const AEMRPatient* Patient) const
{
    USkeletalMeshComponent* PatientMesh = ResolvePatientMeshFor(Patient);
    if (!PatientMesh)
    {
        if (HasAuthority())
        {
            UE_LOG(LogTemp, Warning, TEXT("[IVStand] Patient %s missing mesh"), *GetNameSafe(Patient));
        }
        return false;
    }

    const bool bHasSocket = PatientMesh->DoesSocketExist(TargetSocketName);
    if (!bHasSocket && HasAuthority() && !bLoggedMissingSocket)
    {
        UE_LOG(LogTemp, Warning, TEXT("[IVStand] Patient %s missing socket %s"), *GetNameSafe(Patient), *TargetSocketName.ToString());
        bLoggedMissingSocket = true;
    }

    return bHasSocket;
}

bool AEMRIntravenousMedicationStand::HasFullBag() const
{
    return bBagInstalled && BagFillNormalized > KINDA_SMALL_NUMBER;
}

USkeletalMeshComponent* AEMRIntravenousMedicationStand::ResolvePatientMeshFor(const AEMRPatient* Patient) const
{
    if (!Patient)
    {
        return nullptr;
    }

    if (CachedPatientMesh.IsValid() && CachedPatientMeshOwner.Get() == Patient)
    {
        return CachedPatientMesh.Get();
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
                CachedPatientMesh = TaggedMesh;
                CachedPatientMeshOwner = Patient;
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
                CachedPatientMesh = MeshComponent;
                CachedPatientMeshOwner = Patient;
                return MeshComponent;
            }
        }
    }

    if (USkeletalMeshComponent* DefaultMesh = Patient->GetMesh())
    {
        CachedPatientMesh = DefaultMesh;
        CachedPatientMeshOwner = Patient;
        return DefaultMesh;
    }

    return nullptr;
}

void AEMRIntravenousMedicationStand::LockOperator(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    USceneComponent* LockTransformComponent = OperatorLockPoint ? OperatorLockPoint : GetRootComponent();
    if (!LockTransformComponent)
    {
        return;
    }

    const FTransform LockTransform = LockTransformComponent->GetComponentTransform();
    FVector LockLocation = LockTransform.GetLocation();

    if (UWorld* World = GetWorld())
    {
        const float CapsuleHalfHeight = Player->GetCapsuleComponent()
            ? Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
            : 0.0f;

        bool bSnapped = false;
        const FVector TraceStart = LockLocation + FVector(0.0f, 0.0f, 50.0f);
        const FVector TraceEnd = LockLocation - FVector(0.0f, 0.0f, 2000.0f);
        FHitResult Hit;
        FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(IVStandOperatorSnapTrace), false, this);
        QueryParams.AddIgnoredActor(Player);
        QueryParams.AddIgnoredActor(this);

        if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
        {
            LockLocation.Z = Hit.Location.Z + CapsuleHalfHeight;
            bSnapped = true;
        }

        if (!bSnapped)
        {
            if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
            {
                FNavLocation NavLocation;
                if (NavSys->ProjectPointToNavigation(LockLocation, NavLocation, FVector(50.0f, 50.0f, 500.0f)))
                {
                    LockLocation.Z = NavLocation.Location.Z + CapsuleHalfHeight;
                }
            }
        }
    }

    Player->SetActorLocationAndRotation(
        LockLocation,
        LockTransform.GetRotation().Rotator(),
        false,
        nullptr,
        ETeleportType::TeleportPhysics);

    if (AController* Controller = Player->GetController())
    {
        const FRotator LockRotation = LockTransform.GetRotation().Rotator();
        Controller->SetControlRotation(LockRotation);

        if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
        {
            PlayerController->ClientSetRotation(LockRotation, true);
        }
    }

    if (UCharacterMovementComponent* MovementComponent = Player->GetCharacterMovement())
    {
        MovementComponent->DisableMovement();
    }
}

void AEMRIntravenousMedicationStand::UnlockOperator(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    UArrowComponent* ExitComponent = OperatorExitPoint;
    if (ExitComponent)
    {
        const FTransform ExitTransform = ExitComponent->GetComponentTransform();
        FVector ExitLocation = ExitTransform.GetLocation();

        if (UWorld* World = GetWorld())
        {
            const float CapsuleHalfHeight = Player->GetCapsuleComponent()
                ? Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
                : 0.0f;

            bool bSnapped = false;
            const FVector TraceStart = ExitLocation + FVector(0.0f, 0.0f, 50.0f);
            const FVector TraceEnd = ExitLocation - FVector(0.0f, 0.0f, 2000.0f);
            FHitResult Hit;
            FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(IVStandOperatorExitTrace), false, this);
            QueryParams.AddIgnoredActor(Player);
            QueryParams.AddIgnoredActor(this);

            if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
            {
                ExitLocation.Z = Hit.Location.Z + CapsuleHalfHeight;
                bSnapped = true;
            }

            if (!bSnapped)
            {
                if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
                {
                    FNavLocation NavLocation;
                    if (NavSys->ProjectPointToNavigation(ExitLocation, NavLocation, FVector(50.0f, 50.0f, 500.0f)))
                    {
                        ExitLocation.Z = NavLocation.Location.Z + CapsuleHalfHeight;
                    }
                }
            }
        }

        Player->SetActorLocationAndRotation(
            ExitLocation,
            ExitTransform.GetRotation().Rotator(),
            false,
            nullptr,
            ETeleportType::TeleportPhysics);
    }

    if (UCharacterMovementComponent* MovementComponent = Player->GetCharacterMovement())
    {
        MovementComponent->SetMovementMode(MOVE_Walking);
    }
}

void AEMRIntravenousMedicationStand::StartCompletionTimer()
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
            DelaySeconds = Tuning->GetIntravenousMedicationCompletionDelay(Difficulty);
        }
    }

    StartBagDepletion(DelaySeconds);

    GetWorldTimerManager().SetTimer(
        CompletionTimer,
        this,
        &ThisClass::HandleCompletionTimer,
        FMath::Max(DelaySeconds, 0.0f),
        false);
}

void AEMRIntravenousMedicationStand::HandleCompletionTimer()
{
    if (!HasAuthority() || !bCompletionPending || !CurrentPatient)
    {
        return;
    }

    bCompletionPending = false;
    ClearCompletionTimer();
    CompleteBagDepletion();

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

    TreatmentSubsystem->CompleteTreatmentForPatient(CurrentPatient, EMRTags::Abilities::Treatment::IntravenousMedication, true);
    ForceNetUpdate();
}

void AEMRIntravenousMedicationStand::ClearCompletionTimer()
{
    if (!HasAuthority())
    {
        return;
    }

    if (CompletionTimer.IsValid())
    {
        GetWorldTimerManager().ClearTimer(CompletionTimer);
    }

    bCompletionPending = false;
}

void AEMRIntravenousMedicationStand::TriggerResultCue(bool bSuccess)
{
    if (!CurrentPatient)
    {
        return;
    }

    UAbilitySystemComponent* ASC = CurrentPatient->GetAbilitySystemComponent();
    if (!ASC)
    {
        return;
    }

    const FGameplayTag CueTag = bSuccess ? SuccessCueTag : FailureCueTag;
    if (!CueTag.IsValid())
    {
        return;
    }

    FGameplayCueParameters CueParams;
    CueParams.Instigator = CurrentOperator;
    CueParams.SourceObject = this;
    ASC->ExecuteGameplayCue(CueTag, CueParams);
}

void AEMRIntravenousMedicationStand::PlayBagCue(const FGameplayTag& CueTag, AEMRPlayerCharacter* Player) const
{
    if (!Player || !CueTag.IsValid())
    {
        return;
    }

    UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent();
    if (!ASC)
    {
        return;
    }

    FGameplayCueParameters CueParams;
    CueParams.Instigator = Player;
    CueParams.SourceObject = this;
    CueParams.EffectCauser = const_cast<AEMRIntravenousMedicationStand*>(this);
    CueParams.Location = GetActorLocation();
    ASC->ExecuteGameplayCue(CueTag, CueParams);
}

void AEMRIntravenousMedicationStand::StartBagDepletion(float DurationSeconds)
{
    if (!HasAuthority() || !bBagInstalled)
    {
        return;
    }

    BagFillNormalized = FMath::Clamp(BagFillNormalized, 0.0f, 1.0f);
    BagDepleteStartFill = BagFillNormalized;
    BagDepleteDuration = FMath::Max(DurationSeconds, 0.0f);
    BagDepleteStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
    BagFillNetUpdateAccumulator = 0.0f;

    if (BagDepleteDuration <= 0.0f || BagDepleteStartFill <= 0.0f)
    {
        CompleteBagDepletion();
        return;
    }

    bBagDepleting = true;
}

void AEMRIntravenousMedicationStand::StopBagDepletion()
{
    bBagDepleting = false;
    BagDepleteDuration = 0.0f;
    BagDepleteStartTime = 0.0f;
    BagDepleteStartFill = BagFillNormalized;
    BagFillNetUpdateAccumulator = 0.0f;
}

void AEMRIntravenousMedicationStand::CompleteBagDepletion()
{
    bBagDepleting = false;
    BagDepleteDuration = 0.0f;
    BagDepleteStartTime = 0.0f;
    BagDepleteStartFill = 0.0f;
    BagFillNetUpdateAccumulator = 0.0f;
    BagFillNormalized = 0.0f;
    UpdateBagFillMaterial();
    UpdateBagVisuals();
    ForceNetUpdate();
}

void AEMRIntravenousMedicationStand::UpdateBagVisuals()
{
    const bool bBagVisible = bBagInstalled;
    if (BagMesh)
    {
        BagMesh->SetVisibility(bBagVisible, true);
        BagMesh->SetHiddenInGame(!bBagVisible);
    }

    const bool bInteriorVisible = bBagInstalled && BagFillNormalized > KINDA_SMALL_NUMBER;
    if (BagInteriorMesh)
    {
        BagInteriorMesh->SetVisibility(bInteriorVisible, true);
        BagInteriorMesh->SetHiddenInGame(!bInteriorVisible);
    }

    UpdateTubeSpline();
}

void AEMRIntravenousMedicationStand::UpdateBagFillMaterial()
{
    if (!BagInteriorMesh)
    {
        return;
    }

    if (!BagInteriorMID)
    {
        BagInteriorMID = BagInteriorMesh->CreateDynamicMaterialInstance(0);
    }

    if (!BagInteriorMID || BagFillParameterName == NAME_None)
    {
        return;
    }

    BagInteriorMID->SetScalarParameterValue(BagFillParameterName, FMath::Clamp(BagFillNormalized, 0.0f, 1.0f));
}

bool AEMRIntravenousMedicationStand::ShouldShowTube() const
{
    if (!bBagInstalled)
    {
        return false;
    }

    if (bTubeRequiresCannula)
    {
        return bCannulaActive || bCannulaAttached;
    }

    return true;
}

void AEMRIntravenousMedicationStand::UpdateTubeSpline()
{
    if (!TubeSpline || !TubeSplineMesh || !CannulaMesh || !GetRootComponent())
    {
        return;
    }

    if (TubeSplineMeshes.IsEmpty())
    {
        TubeSplineMeshes.Add(TubeSplineMesh);
    }

    const bool bShowTube = ShouldShowTube();
    for (USplineMeshComponent* MeshComponent : TubeSplineMeshes)
    {
        if (MeshComponent)
        {
            MeshComponent->SetVisibility(bShowTube, true);
            MeshComponent->SetHiddenInGame(!bShowTube);
        }
    }

    if (!bShowTube)
    {
        return;
    }

    const FVector StartWorld = TubeStartAnchor ? TubeStartAnchor->GetComponentLocation() : GetRootComponent()->GetComponentLocation();
    const FVector EndWorld = CannulaMesh->GetComponentLocation();
    const FTransform RootTransform = GetRootComponent()->GetComponentTransform();

    const FVector StartLocal = RootTransform.InverseTransformPosition(StartWorld);
    const FVector EndLocal = RootTransform.InverseTransformPosition(EndWorld);
    int32 NumPoints = TubeSpline->GetNumberOfSplinePoints();
    if (NumPoints < 2)
    {
        TubeSpline->ClearSplinePoints(false);
        TubeSpline->AddSplinePoint(StartLocal, ESplineCoordinateSpace::Local, false);
        TubeSpline->AddSplinePoint(EndLocal, ESplineCoordinateSpace::Local, false);
        NumPoints = 2;
    }

    const int32 LastIndex = NumPoints - 1;
    const FVector SavedStartTangent = TubeSpline->GetTangentAtSplinePoint(0, ESplineCoordinateSpace::Local);
    const FVector SavedEndTangent = TubeSpline->GetTangentAtSplinePoint(LastIndex, ESplineCoordinateSpace::Local);

    if (bSnapTubeStartToAnchor)
    {
        TubeSpline->SetLocationAtSplinePoint(0, StartLocal, ESplineCoordinateSpace::Local, false);
    }

    TubeSpline->SetLocationAtSplinePoint(LastIndex, EndLocal, ESplineCoordinateSpace::Local, false);

    if (bSnapTubeStartToAnchor)
    {
        TubeSpline->SetTangentAtSplinePoint(0, SavedStartTangent, ESplineCoordinateSpace::Local, false);
    }
    TubeSpline->SetTangentAtSplinePoint(LastIndex, SavedEndTangent, ESplineCoordinateSpace::Local, false);

    TubeSpline->UpdateSpline();

    const float SplineLength = TubeSpline->GetSplineLength();
    const float Spacing = FMath::Max(TubeSpacing, 1.0f);
    const int32 LastSegmentIndex = FMath::Max(0, FMath::FloorToInt(SplineLength / Spacing));
    const int32 SegmentCount = LastSegmentIndex + 1;

    while (TubeSplineMeshes.Num() < SegmentCount)
    {
        const int32 NewIndex = TubeSplineMeshes.Num();
        const FName MeshName = *FString::Printf(TEXT("TubeSplineMesh_%d"), NewIndex);
        USplineMeshComponent* NewMesh = NewObject<USplineMeshComponent>(this, MeshName);
        if (!NewMesh)
        {
            break;
        }

        NewMesh->SetupAttachment(GetRootComponent());
        NewMesh->SetMobility(EComponentMobility::Movable);
        NewMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

        if (TubeSplineMesh && TubeSplineMesh->GetStaticMesh())
        {
            NewMesh->SetStaticMesh(TubeSplineMesh->GetStaticMesh());
            const int32 MaterialCount = TubeSplineMesh->GetNumMaterials();
            for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
            {
                NewMesh->SetMaterial(MaterialIndex, TubeSplineMesh->GetMaterial(MaterialIndex));
            }
        }

        NewMesh->RegisterComponent();
        TubeSplineMeshes.Add(NewMesh);
    }

    for (int32 Index = 0; Index < TubeSplineMeshes.Num(); ++Index)
    {
        USplineMeshComponent* MeshComponent = TubeSplineMeshes[Index];
        if (!MeshComponent)
        {
            continue;
        }

        const bool bSegmentActive = Index < SegmentCount;
        MeshComponent->SetVisibility(bSegmentActive, true);
        MeshComponent->SetHiddenInGame(!bSegmentActive);
        if (!bSegmentActive)
        {
            continue;
        }

        MeshComponent->SetForwardAxis(TubeForwardAxis, true);

        const float StartDistance = FMath::Clamp(static_cast<float>(Index) * Spacing, 0.0f, SplineLength);
        const float EndDistance = FMath::Clamp(static_cast<float>(Index + 1) * Spacing, 0.0f, SplineLength);

        const FVector StartPos = TubeSpline->GetLocationAtDistanceAlongSpline(StartDistance, ESplineCoordinateSpace::Local);
        const FVector StartDir = TubeSpline->GetDirectionAtDistanceAlongSpline(StartDistance, ESplineCoordinateSpace::Local);
        const FVector EndPos = TubeSpline->GetLocationAtDistanceAlongSpline(EndDistance, ESplineCoordinateSpace::Local);
        const FVector EndDir = TubeSpline->GetDirectionAtDistanceAlongSpline(EndDistance, ESplineCoordinateSpace::Local);

        const FVector StartTan = StartDir * TubeTangent;
        const FVector EndTan = EndDir * TubeTangent;
        MeshComponent->SetStartAndEnd(StartPos, StartTan, EndPos, EndTan, true);
    }
}
