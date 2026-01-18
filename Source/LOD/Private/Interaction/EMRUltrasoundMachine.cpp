#include "Interaction/EMRUltrasoundMachine.h"

#include "AbilitySystemComponent.h"
#include "Characters/Patient/EMRAIController.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Data/EMRUltrasoundTargetData.h"
#include "Engine/DataTable.h"
#include "Framework/EMRAssetManager.h"
#include "GAS/EMRTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h"

AEMRUltrasoundMachine::AEMRUltrasoundMachine()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;

    OperatorLockPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("OperatorLockPoint"));
    OperatorLockPoint->SetupAttachment(GetRootComponent());
    OperatorLockPoint->SetArrowColor(FLinearColor::Blue);
    OperatorLockPoint->bIsScreenSizeScaled = true;

    OperatorExitPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("OperatorExitPoint"));
    OperatorExitPoint->SetupAttachment(GetRootComponent());
    OperatorExitPoint->SetArrowColor(FLinearColor::Yellow);
    OperatorExitPoint->bIsScreenSizeScaled = true;

    PatientAttachComponent = CreateDefaultSubobject<USceneComponent>(TEXT("PatientAttachPoint"));
    PatientAttachComponent->SetupAttachment(GetRootComponent());

    ProbeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProbeMesh"));
    ProbeMesh->SetupAttachment(GetRootComponent());
    ProbeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ProbeMesh->SetMobility(EComponentMobility::Movable);

    MonitorScreenMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MonitorScreenMesh"));
    MonitorScreenMesh->SetupAttachment(GetRootComponent());

    SliderWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("SliderWidget"));
    SliderWidgetComponent->SetupAttachment(GetRootComponent());
    SliderWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
    SliderWidgetComponent->SetDrawAtDesiredSize(true);
    SliderWidgetComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    SliderWidgetComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
    SliderWidgetComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    SliderWidgetComponent->SetGenerateOverlapEvents(false);
}

void AEMRUltrasoundMachine::BeginPlay()
{
    Super::BeginPlay();

    RefreshSliderWidget();
    InitializeScreenMaterial();
}

void AEMRUltrasoundMachine::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (CachedAssignedPatient.Get() != CurrentPatient)
    {
        const bool bKeepOperator = (CurrentOperator != nullptr);
        ResetExamState(bKeepOperator);
        CachedAssignedPatient = CurrentPatient;

        if (HasAuthority())
        {
            RefreshTargetSocket();
            SliderTargets = FVector::ZeroVector;
            SliderCurrents = FVector(SliderMinValue, SliderMinValue, SliderMinValue);
            if (CurrentPatient)
            {
                SliderTargets = FVector(
                    FMath::FRandRange(SliderMinValue, SliderMaxValue),
                    FMath::FRandRange(SliderMinValue, SliderMaxValue),
                    FMath::FRandRange(SliderMinValue, SliderMaxValue));
            }
            SliderNoiseAmount = ComputeSliderNoise();
            ActiveSliderIndex = 0;
            ForceNetUpdate();
        }
    }

    if (CurrentPatient && !bPatientOnTable)
    {
        TryAttachPatient();
    }

    if (CurrentOperator)
    {
        if (!bProbeLocked)
        {
            UpdateProbePosition(DeltaSeconds);
            ValidateProbeTarget();
        }

        UpdateSliderPhase(DeltaSeconds);
    }

    if (bCompletionPending)
    {
        TryCompleteExam();
    }
}

void AEMRUltrasoundMachine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRUltrasoundMachine, CurrentOperator);
    DOREPLIFETIME(AEMRUltrasoundMachine, AttachedPatient);
    DOREPLIFETIME(AEMRUltrasoundMachine, TargetSocketName);
    DOREPLIFETIME(AEMRUltrasoundMachine, bProbeLocked);
    DOREPLIFETIME(AEMRUltrasoundMachine, ProbeWorldLocation);
    DOREPLIFETIME(AEMRUltrasoundMachine, ProbeWorldRotation);
    DOREPLIFETIME(AEMRUltrasoundMachine, SliderTargets);
    DOREPLIFETIME(AEMRUltrasoundMachine, SliderCurrents);
    DOREPLIFETIME(AEMRUltrasoundMachine, SliderNoiseAmount);
    DOREPLIFETIME(AEMRUltrasoundMachine, ActiveSliderIndex);
}

bool AEMRUltrasoundMachine::ShouldReleasePatientOnExamCompleted(FGameplayTag ExamTag) const
{
    return !ExamTag.MatchesTagExact(EMRTags::Abilities::Exam::Ultrasound);
}

void AEMRUltrasoundMachine::TryStartExam(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    {
        USkeletalMeshComponent* PlayerMesh = Player->GetPlayerMeshComponentForSeating();
        if (!PlayerMesh)
        {
            PlayerMesh = Player->GetMesh();
        }
        const FName ArmRootBone = Player->GetUltrasoundArmRootBone();
        if (!PlayerMesh || ArmRootBone.IsNone() || PlayerMesh->GetBoneIndex(ArmRootBone) == INDEX_NONE)
        {
            UE_LOG(LogTemp, Warning, TEXT("[UltrasoundMachine] Missing arm bone '%s' on player %s."),
                *ArmRootBone.ToString(), *GetNameSafe(Player));
            return;
        }

        const FName ProfileName = Player->GetUltrasoundPhysicalAnimationProfile();
        if (ProfileName.IsNone())
        {
            UE_LOG(LogTemp, Warning, TEXT("[UltrasoundMachine] Missing physical animation profile name on player %s."),
                *GetNameSafe(Player));
            return;
        }
        if (UPhysicsAsset* PhysicsAsset = PlayerMesh->GetPhysicsAsset())
        {
            const TArray<FName>& Profiles = PhysicsAsset->GetPhysicalAnimationProfileNames();
            if (!Profiles.Contains(ProfileName))
            {
                UE_LOG(LogTemp, Warning, TEXT("[UltrasoundMachine] Missing physical animation profile '%s' on physics asset for %s."),
                    *ProfileName.ToString(), *GetNameSafe(Player));
                return;
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[UltrasoundMachine] Missing physics asset on player %s."), *GetNameSafe(Player));
            return;
        }
    }

    if (CurrentOperator && CurrentOperator != Player)
    {
        return;
    }

    if (CurrentPatient)
    {
        RefreshTargetSocket();
        if (TargetSocketName == NAME_None)
        {
            return;
        }
    }

    CurrentOperator = Player;
    LockOperator(Player);
    Player->Client_BeginUltrasoundExam(this, ExamInputMappingContext);

    AttachProbeToOperator(Player);
    RefreshSliderWidget();
    UpdateSliderWidgetOwner();

    if (CurrentPatient)
    {
        TryAttachPatient();
    }
}

void AEMRUltrasoundMachine::StopExam(AEMRPlayerCharacter* Player, bool bFromCancel)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    if (CurrentOperator != Player)
    {
        return;
    }

    UnlockOperator(Player);
    Player->Client_EndUltrasoundExam(this);

    DetachProbe();
    CurrentOperator = nullptr;
    ProbeInputAxis = FVector2D::ZeroVector;
    SliderAdjustInput = 0.0f;
}

void AEMRUltrasoundMachine::SetMoveInput(AEMRPlayerCharacter* Player, float InputX, float InputY)
{
    if (!HasAuthority() || !Player || CurrentOperator != Player)
    {
        return;
    }

    ProbeInputAxis.X = FMath::Clamp(InputX, -1.0f, 1.0f);
    ProbeInputAxis.Y = FMath::Clamp(InputY, -1.0f, 1.0f);
}

void AEMRUltrasoundMachine::SetActiveSlider(AEMRPlayerCharacter* Player, int32 SliderIndex)
{
    if (!HasAuthority() || !Player || CurrentOperator != Player || !bProbeLocked)
    {
        return;
    }

    ActiveSliderIndex = FMath::Clamp(SliderIndex, 0, 2);
    ForceNetUpdate();
}

void AEMRUltrasoundMachine::SetSliderAdjustInput(AEMRPlayerCharacter* Player, float InputValue)
{
    if (!HasAuthority() || !Player || CurrentOperator != Player || !bProbeLocked)
    {
        return;
    }

    SliderAdjustInput = FMath::Clamp(InputValue, -1.0f, 1.0f);
}

void AEMRUltrasoundMachine::OnRep_CurrentOperator()
{
    RefreshSliderWidget();
    UpdateSliderWidgetOwner();

    if (CachedPreviousOperator.IsValid() && CachedPreviousOperator.Get() != CurrentOperator)
    {
        CachedPreviousOperator->ClearUltrasoundHandTarget();
    }

    if (CurrentOperator)
    {
        AttachProbeToOperator(CurrentOperator);
        UpdateOperatorHandTarget();
    }
    else
    {
        DetachProbe();
    }

    CachedPreviousOperator = CurrentOperator;
}

void AEMRUltrasoundMachine::OnRep_AttachedPatient()
{
    // Client-side visuals can update here if needed.
}

void AEMRUltrasoundMachine::OnRep_TargetSocket()
{
}

void AEMRUltrasoundMachine::OnRep_ProbeLocked()
{
    RefreshSliderWidget();
}

void AEMRUltrasoundMachine::OnRep_ProbeTransform()
{
    ApplyProbeTransform();
    UpdateOperatorHandTarget();
}

void AEMRUltrasoundMachine::OnRep_Sliders()
{
    UpdateScreenMaterial();
}

void AEMRUltrasoundMachine::OnRep_ActiveSlider()
{
    UpdateScreenMaterial();
}

void AEMRUltrasoundMachine::LockOperator(AEMRPlayerCharacter* Player)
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
    Player->SetActorLocationAndRotation(
        LockTransform.GetLocation(),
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

void AEMRUltrasoundMachine::UnlockOperator(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    UArrowComponent* ExitComponent = OperatorExitPoint;
    if (ExitComponent)
    {
        const FTransform ExitTransform = ExitComponent->GetComponentTransform();
        Player->SetActorLocationAndRotation(
            ExitTransform.GetLocation(),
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

void AEMRUltrasoundMachine::AttachProbeToOperator(AEMRPlayerCharacter* Player)
{
    if (!ProbeMesh || !Player)
    {
        return;
    }

    USkeletalMeshComponent* PlayerMesh = Player->GetPlayerMeshComponentForSeating();
    if (!PlayerMesh)
    {
        PlayerMesh = Player->GetMesh();
    }

    if (!PlayerMesh)
    {
        return;
    }

    ProbeMesh->AttachToComponent(PlayerMesh, FAttachmentTransformRules::KeepRelativeTransform, ProbeAttachSocketName);
    ProbeMesh->SetRelativeLocationAndRotation(ProbeAttachOffset.GetLocation(), ProbeAttachOffset.Rotator());
    ApplyProbeTransform();
}

void AEMRUltrasoundMachine::DetachProbe()
{
    if (!ProbeMesh)
    {
        return;
    }

    ProbeMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
}

void AEMRUltrasoundMachine::TryAttachPatient()
{
    if (!CurrentPatient || bPatientOnTable)
    {
        return;
    }

    USceneComponent* AttachComponent = PatientAttachComponent;
    if (!AttachComponent)
    {
        return;
    }

    if (!DetectionRadius || !DetectionRadius->IsOverlappingActor(CurrentPatient))
    {
        return;
    }

    if (!bHasCachedPatientTransform || CachedPatientTransformOwner.Get() != CurrentPatient)
    {
        CachedPatientTransformOwner = CurrentPatient;
        CachedPatientTransform = CurrentPatient->GetActorTransform();
        bHasCachedPatientTransform = true;
    }

    const bool bHasSocket = (PatientAttachSocketName != NAME_None) && AttachComponent->DoesSocketExist(PatientAttachSocketName);
    const FTransform AttachTransform = bHasSocket
        ? AttachComponent->GetSocketTransform(PatientAttachSocketName)
        : AttachComponent->GetComponentTransform();

    CurrentPatient->SetActorLocationAndRotation(
        AttachTransform.GetLocation(),
        AttachTransform.GetRotation().Rotator(),
        false,
        nullptr,
        ETeleportType::TeleportPhysics);
    CurrentPatient->AttachToComponent(AttachComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, PatientAttachSocketName);

    if (AController* Controller = CurrentPatient->GetController())
    {
        if (AAIController* AIController = Cast<AAIController>(Controller))
        {
            AIController->StopMovement();
        }

        if (AEMRAIController* EMRAIController = Cast<AEMRAIController>(Controller))
        {
            EMRAIController->ResetBlackboardState();
        }
    }

    if (UCharacterMovementComponent* MovementComponent = CurrentPatient->GetCharacterMovement())
    {
        MovementComponent->DisableMovement();
    }

    if (HasAuthority())
    {
        AttachedPatient = CurrentPatient;
        ForceNetUpdate();
    }

    bPatientOnTable = true;
}

void AEMRUltrasoundMachine::DetachPatient(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    Patient->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

    if (bHasCachedPatientTransform && CachedPatientTransformOwner.Get() == Patient)
    {
        Patient->SetActorLocationAndRotation(
            CachedPatientTransform.GetLocation(),
            CachedPatientTransform.GetRotation().Rotator(),
            false,
            nullptr,
            ETeleportType::TeleportPhysics);
    }

    CachedPatientTransformOwner.Reset();
    bHasCachedPatientTransform = false;

    if (HasAuthority() && AttachedPatient == Patient)
    {
        AttachedPatient = nullptr;
        ForceNetUpdate();
    }

    if (UCharacterMovementComponent* MovementComponent = Patient->GetCharacterMovement())
    {
        MovementComponent->SetMovementMode(MOVE_Walking);
    }

    bPatientOnTable = false;
}

void AEMRUltrasoundMachine::RefreshTargetSocket()
{
    if (!HasAuthority())
    {
        return;
    }

    TargetSocketName = NAME_None;
    bProbeLocked = false;
    CachedTargetMesh.Reset();

    if (!CurrentPatient)
    {
        return;
    }

    const UEMRPatientData* PatientData = CurrentPatient->GetPatientData();
    if (!PatientData)
    {
        return;
    }

    const FGameplayTagContainer Pathologies = PatientData->GetPathologies();
    if (Pathologies.IsEmpty())
    {
        return;
    }

    TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
    UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig);
    if (LoadedSubsystemConfig.IsEmpty())
    {
        return;
    }

    const UDataTable* UltrasoundTargetsTable = LoadedSubsystemConfig[0]->GetUltrasoundTargetsFromPathologyTable();
    if (!UltrasoundTargetsTable)
    {
        return;
    }

    TSet<FName> UniqueSockets;
    TArray<FEMRUltrasoundTargetData*> Rows;
    UltrasoundTargetsTable->GetAllRows(TEXT("UltrasoundTargets"), Rows);
    for (const FEMRUltrasoundTargetData* Row : Rows)
    {
        if (!Row || !Row->PathologyTag.IsValid())
        {
            continue;
        }

        if (!Pathologies.HasTagExact(Row->PathologyTag))
        {
            continue;
        }

        for (const FName& SocketName : Row->SocketNames)
        {
            if (SocketName != NAME_None)
            {
                UniqueSockets.Add(SocketName);
            }
        }
    }

    USkeletalMeshComponent* PatientMesh = ResolvePatientMesh();
    if (!PatientMesh)
    {
        return;
    }

    TArray<FName> ValidSockets;
    ValidSockets.Reserve(UniqueSockets.Num());
    for (const FName& SocketName : UniqueSockets)
    {
        if (PatientMesh->DoesSocketExist(SocketName))
        {
            ValidSockets.Add(SocketName);
        }
    }

    if (ValidSockets.IsEmpty())
    {
        return;
    }

    const int32 Index = FMath::RandRange(0, ValidSockets.Num() - 1);
    TargetSocketName = ValidSockets[Index];
    ForceNetUpdate();
}

void AEMRUltrasoundMachine::UpdateProbePosition(float DeltaSeconds)
{
    if (!CurrentPatient)
    {
        return;
    }

    if (!ProbeInputAxis.IsNearlyZero())
    {
        ProbeLocalOffset.X = FMath::Clamp(
            ProbeLocalOffset.X - ProbeInputAxis.X * ProbeMoveSpeed * DeltaSeconds,
            -ProbeLocalBounds.X,
            ProbeLocalBounds.X);
        ProbeLocalOffset.Y = FMath::Clamp(
            ProbeLocalOffset.Y + ProbeInputAxis.Y * ProbeMoveSpeed * DeltaSeconds,
            -ProbeLocalBounds.Y,
            ProbeLocalBounds.Y);
    }

    const FTransform AnchorTransform = PatientAttachComponent
        ? PatientAttachComponent->GetComponentTransform()
        : GetActorTransform();

    const FVector Desired = AnchorTransform.GetLocation()
        + AnchorTransform.GetUnitAxis(EAxis::Y) * ProbeLocalOffset.X
        + AnchorTransform.GetUnitAxis(EAxis::Z) * ProbeLocalOffset.Y
        + AnchorTransform.GetUnitAxis(EAxis::X) * ProbeSurfaceTraceHeight;

    FVector ClosestPoint = Desired;
    if (USkeletalMeshComponent* PatientMesh = ResolvePatientMesh())
    {
        const float Distance = PatientMesh->GetClosestPointOnCollision(Desired, ClosestPoint);
        if (Distance <= KINDA_SMALL_NUMBER)
        {
            ClosestPoint = Desired;
        }
    }

    if (!ClosestPoint.Equals(ProbeWorldLocation, KINDA_SMALL_NUMBER))
    {
        ProbeWorldLocation = ClosestPoint;
        ProbeWorldRotation = AnchorTransform.GetRotation().Rotator();
        ApplyProbeTransform();
        UpdateOperatorHandTarget();
    }
}

void AEMRUltrasoundMachine::ApplyProbeTransform()
{
    if (!ProbeMesh)
    {
        return;
    }

    if (CurrentOperator && CurrentOperator->IsLocallyControlled())
    {
        USkeletalMeshComponent* PlayerMesh = CurrentOperator->GetPlayerMeshComponentForSeating();
        if (!PlayerMesh)
        {
            PlayerMesh = CurrentOperator->GetMesh();
        }

        if (PlayerMesh && ProbeMesh->GetAttachParent() == PlayerMesh)
        {
            return;
        }
    }

    ProbeMesh->SetWorldLocationAndRotation(
        ProbeWorldLocation,
        ProbeWorldRotation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics);
}

void AEMRUltrasoundMachine::ValidateProbeTarget()
{
    if (bProbeLocked || !CurrentPatient || TargetSocketName == NAME_None)
    {
        return;
    }

    USkeletalMeshComponent* PatientMesh = ResolvePatientMesh();
    if (!PatientMesh || !PatientMesh->DoesSocketExist(TargetSocketName))
    {
        return;
    }

    const FVector SocketLocation = PatientMesh->GetSocketLocation(TargetSocketName);
    const float DistSq = FVector::DistSquared(SocketLocation, ProbeWorldLocation);
    if (DistSq <= FMath::Square(TargetSocketToleranceRadius))
    {
        bProbeLocked = true;
        ProbeWorldLocation = SocketLocation;
        ProbeWorldRotation = PatientMesh->GetSocketRotation(TargetSocketName);
        ApplyProbeTransform();
        UpdateOperatorHandTarget();
        ForceNetUpdate();
    }
}

void AEMRUltrasoundMachine::UpdateOperatorHandTarget()
{
    if (CurrentOperator)
    {
        CurrentOperator->SetUltrasoundHandTarget(ProbeWorldLocation, ProbeWorldRotation);
    }
}

void AEMRUltrasoundMachine::UpdateSliderPhase(float DeltaSeconds)
{
    if (!bProbeLocked)
    {
        return;
    }

    if (!FMath::IsNearlyZero(SliderAdjustInput))
    {
        const float Delta = SliderAdjustInput * SliderAdjustSpeed * DeltaSeconds;
        float CurrentValue = GetSliderValueByIndex(SliderCurrents, ActiveSliderIndex);
        const float NewValue = FMath::Clamp(CurrentValue + Delta, SliderMinValue, SliderMaxValue);
        if (!FMath::IsNearlyEqual(CurrentValue, NewValue))
        {
            SetSliderValueByIndex(SliderCurrents, ActiveSliderIndex, NewValue);
            SliderNoiseAmount = ComputeSliderNoise();
            UpdateScreenMaterial();
            ForceNetUpdate();
        }
    }

    if (HasAuthority())
    {
        TryCompleteExam();
    }
}

void AEMRUltrasoundMachine::UpdateScreenMaterial()
{
    if (!MonitorMaterialInstance)
    {
        InitializeScreenMaterial();
    }

    if (!MonitorMaterialInstance)
    {
        return;
    }

    MonitorMaterialInstance->SetScalarParameterValue(NoiseParamName, SliderNoiseAmount);
    MonitorMaterialInstance->SetScalarParameterValue(Slider1ParamName, SliderCurrents.X);
    MonitorMaterialInstance->SetScalarParameterValue(Slider2ParamName, SliderCurrents.Y);
    MonitorMaterialInstance->SetScalarParameterValue(Slider3ParamName, SliderCurrents.Z);
}

void AEMRUltrasoundMachine::TryCompleteExam()
{
    if (!HasAuthority() || !CurrentPatient || !bProbeLocked)
    {
        return;
    }

    const bool bSolved =
        FMath::Abs(SliderCurrents.X - SliderTargets.X) <= SliderTolerance
        && FMath::Abs(SliderCurrents.Y - SliderTargets.Y) <= SliderTolerance
        && FMath::Abs(SliderCurrents.Z - SliderTargets.Z) <= SliderTolerance;

    if (!bSolved)
    {
        return;
    }

    FGameplayEventData EventData;
    EventData.EventTag = EMRTags::Abilities::Exam::Ultrasound;
    EventData.Target = CurrentPatient;
    EventData.OptionalObject = this;
    EventData.EventMagnitude = 1.0f;

    if (!TrySendExamGameplayEvent(CurrentOperator.Get(), EventData))
    {
        bCompletionPending = true;
        return;
    }

    bCompletionPending = false;

    AEMRPatient* CompletedPatient = CurrentPatient;
    if (bPatientOnTable && CompletedPatient)
    {
        DetachPatient(CompletedPatient);
    }

    ReleasePatient();

    if (CurrentOperator)
    {
        StopExam(CurrentOperator, false);
    }
}

void AEMRUltrasoundMachine::ResetExamState(bool bKeepOperator)
{
    CachedTargetMesh.Reset();

    if (CurrentOperator && !bKeepOperator)
    {
        StopExam(CurrentOperator, false);
    }

    if (bPatientOnTable && CachedAssignedPatient.IsValid())
    {
        DetachPatient(CachedAssignedPatient.Get());
    }

    TargetSocketName = NAME_None;
    bProbeLocked = false;
    bCompletionPending = false;
    ProbeInputAxis = FVector2D::ZeroVector;
    ProbeLocalOffset = FVector2D::ZeroVector;
    SliderAdjustInput = 0.0f;
    SliderTargets = FVector::ZeroVector;
    SliderCurrents = FVector(SliderMinValue, SliderMinValue, SliderMinValue);
    SliderNoiseAmount = ComputeSliderNoise();
    ActiveSliderIndex = 0;

    if (HasAuthority())
    {
        ForceNetUpdate();
    }

    RefreshSliderWidget();
}

bool AEMRUltrasoundMachine::TrySendExamGameplayEvent(AEMRPlayerCharacter* Operator, const FGameplayEventData& EventData)
{
    if (!Operator)
    {
        return false;
    }

    UAbilitySystemComponent* OperatorASC = Operator->GetAbilitySystemComponent();
    if (!OperatorASC)
    {
        return false;
    }

    FGameplayEventData EventPayload = EventData;
    if (!IsValid(EventPayload.Instigator))
    {
        EventPayload.Instigator = Operator;
    }

    const int32 TriggeredAbilities = OperatorASC->HandleGameplayEvent(EventPayload.EventTag, &EventPayload);
    return TriggeredAbilities > 0;
}

USkeletalMeshComponent* AEMRUltrasoundMachine::ResolvePatientMesh() const
{
    if (!CurrentPatient)
    {
        return nullptr;
    }

    const bool bCanCache = (CurrentPatient != nullptr);
    if (bCanCache && CachedTargetMesh.IsValid())
    {
        if (CachedTargetMesh->GetOwner() == CurrentPatient)
        {
            return CachedTargetMesh.Get();
        }
        CachedTargetMesh.Reset();
    }

    if (PatientMeshComponentTag != NAME_None)
    {
        const TArray<UActorComponent*> TaggedComponents = CurrentPatient->GetComponentsByTag(
            USkeletalMeshComponent::StaticClass(),
            PatientMeshComponentTag);
        if (TaggedComponents.Num() > 0)
        {
            if (USkeletalMeshComponent* TaggedMesh = Cast<USkeletalMeshComponent>(TaggedComponents[0]))
            {
                if (bCanCache)
                {
                    CachedTargetMesh = TaggedMesh;
                }
                return TaggedMesh;
            }
        }
    }

    if (PatientMeshComponentName != NAME_None)
    {
        TArray<USkeletalMeshComponent*> MeshComponents;
        CurrentPatient->GetComponents<USkeletalMeshComponent>(MeshComponents);
        for (USkeletalMeshComponent* MeshComponent : MeshComponents)
        {
            if (MeshComponent && MeshComponent->GetFName() == PatientMeshComponentName)
            {
                if (bCanCache)
                {
                    CachedTargetMesh = MeshComponent;
                }
                return MeshComponent;
            }
        }
    }

    USkeletalMeshComponent* DefaultMesh = CurrentPatient->GetMesh();
    if (bCanCache && DefaultMesh)
    {
        CachedTargetMesh = DefaultMesh;
    }
    return DefaultMesh;
}

UEMRUltrasoundSliderWidget* AEMRUltrasoundMachine::ResolveSliderWidget() const
{
    if (CachedSliderWidget.IsValid())
    {
        return CachedSliderWidget.Get();
    }

    if (!SliderWidgetComponent)
    {
        return nullptr;
    }

    if (!SliderWidgetComponent->GetUserWidgetObject())
    {
        SliderWidgetComponent->InitWidget();
    }

    UUserWidget* UserWidget = SliderWidgetComponent->GetUserWidgetObject();
    UEMRUltrasoundSliderWidget* SliderWidget = Cast<UEMRUltrasoundSliderWidget>(UserWidget);
    CachedSliderWidget = SliderWidget;
    return SliderWidget;
}

void AEMRUltrasoundMachine::RefreshSliderWidget()
{
    if (!SliderWidgetComponent)
    {
        return;
    }

    if (SliderWidgetClass)
    {
    SliderWidgetComponent->SetWidgetClass(SliderWidgetClass);
}

SliderWidgetComponent->InitWidget();
SliderWidgetComponent->SetHiddenInGame(false);
SliderWidgetComponent->SetVisibility(true);
SliderWidgetComponent->SetCollisionEnabled(bProbeLocked ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);

if (UEMRUltrasoundSliderWidget* SliderWidget = ResolveSliderWidget())
{
    SliderWidget->InitializeForMachine(this);
}
}

void AEMRUltrasoundMachine::UpdateSliderWidgetOwner()
{
    if (!SliderWidgetComponent || !CurrentOperator)
    {
        return;
    }

    APlayerController* PlayerController = Cast<APlayerController>(CurrentOperator->GetController());
    if (!PlayerController || !PlayerController->IsLocalController())
    {
        return;
    }

    SliderWidgetComponent->SetOwnerPlayer(PlayerController->GetLocalPlayer());
    SliderWidgetComponent->InitWidget();
}

void AEMRUltrasoundMachine::InitializeScreenMaterial()
{
    if (!MonitorScreenMesh || !UltrasoundScreenMaterial)
    {
        return;
    }

    MonitorMaterialInstance = MonitorScreenMesh->CreateDynamicMaterialInstance(0, UltrasoundScreenMaterial);
    UpdateScreenMaterial();
}

float AEMRUltrasoundMachine::GetSliderValueByIndex(const FVector& Values, int32 Index) const
{
    switch (Index)
    {
    case 0:
        return Values.X;
    case 1:
        return Values.Y;
    case 2:
        return Values.Z;
    default:
        return Values.X;
    }
}

void AEMRUltrasoundMachine::SetSliderValueByIndex(FVector& Values, int32 Index, float Value) const
{
    switch (Index)
    {
    case 0:
        Values.X = Value;
        break;
    case 1:
        Values.Y = Value;
        break;
    case 2:
        Values.Z = Value;
        break;
    default:
        Values.X = Value;
        break;
    }
}

float AEMRUltrasoundMachine::ComputeSliderNoise() const
{
    const float Range = FMath::Max(KINDA_SMALL_NUMBER, SliderMaxValue - SliderMinValue);
    const float Error = (FMath::Abs(SliderCurrents.X - SliderTargets.X)
        + FMath::Abs(SliderCurrents.Y - SliderTargets.Y)
        + FMath::Abs(SliderCurrents.Z - SliderTargets.Z)) / (3.0f * Range);
    return FMath::Clamp(Error, 0.0f, 1.0f);
}
