#include "Interaction/EMRLabAnalyzerMachine.h"

#include "AbilitySystemComponent.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "EMRLabAnalyzerLog.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Interaction/EMRLabAnalyzerTube.h"
#include "Interaction/EMRLabAnalyzerTubeSpawnPoint.h"
#include "LOD/EMRCollisionChannels.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Subsystems/EMRExamQueueSubsystem.h"

AEMRLabAnalyzerMachine::AEMRLabAnalyzerMachine()
{
    PrimaryActorTick.bCanEverTick = true;
    SetActorTickEnabled(false);
    bReplicates = true;

    MachineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MachineMesh"));
    SetRootComponent(MachineMesh);
    MachineMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    MachineMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    MachineMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

    CentrifugeRotorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CentrifugeRotorMesh"));
    CentrifugeRotorMesh->SetupAttachment(GetRootComponent());
    CentrifugeRotorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CentrifugeRotorMesh->SetMobility(EComponentMobility::Movable);

    LidMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LidMesh"));
    LidMesh->SetupAttachment(GetRootComponent());
    LidMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    LidMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    LidMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    LidMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel3, ECR_Block);
    LidMesh->SetMobility(EComponentMobility::Movable);

    StartButtonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StartButtonMesh"));
    StartButtonMesh->SetupAttachment(GetRootComponent());
    StartButtonMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    StartButtonMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    StartButtonMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    StartButtonMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel3, ECR_Block);
    StartButtonMesh->SetMobility(EComponentMobility::Movable);

    BalanceTubeSpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("BalanceTubeSpawnPoint"));
    BalanceTubeSpawnPoint->SetupAttachment(GetRootComponent());

    InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
    if (InteractableComponent)
    {
        InteractableComponent->SetDisplayName(FText::FromString(TEXT("Lab Analyzer")));
        InteractableComponent->SetInteractionEventTag(EMRTags::Machine::LabAnalyzer);
    }
}

void AEMRLabAnalyzerMachine::BeginPlay()
{
    Super::BeginPlay();

    EMR_LAB_LOG(Log, "Machine BeginPlay %s", *GetNameSafe(this));
    ApplyLidRotation();
    ApplyTestButtonColors();
    UpdateTickEnabled();

    if (InteractableComponent)
    {
        InteractableComponent->SetInteractionEventTag(EMRTags::Machine::LabAnalyzer);
    }

    for (const FEMRLabAnalyzerTestButtonDef& ButtonDef : TestButtons)
    {
        UPrimitiveComponent* ButtonComponent = Cast<UPrimitiveComponent>(ButtonDef.ButtonMesh.GetComponent(this));
        if (!ButtonComponent || !ButtonDef.TestTag.IsValid())
        {
            EMR_LAB_LOG(Warning, "Invalid test button entry on %s (component=%s tag=%s)",
                *GetNameSafe(this),
                *GetNameSafe(ButtonComponent),
                *ButtonDef.TestTag.ToString());
        }
    }

    CacheTubeSlotAnchors();
    if (TubeSlots.IsEmpty() && CachedTubeSlotAnchors.Num() > 0)
    {
        const int32 SlotCount = FMath::Min(CachedTubeSlotAnchors.Num(), 14);
        TubeSlots.SetNum(SlotCount);
    }

    EMR_LAB_LOG(Log, "Machine slot anchors cached=%d slots=%d", CachedTubeSlotAnchors.Num(), TubeSlots.Num());

    if (UEMRExamQueueSubsystem* QueueSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UEMRExamQueueSubsystem>())
    {
        QueueSubsystem->OnPatientQueuedForExam.AddDynamic(this, &ThisClass::HandlePatientQueuedForExam);
    }

    CacheSpawnPoint();
    SpawnBalanceTube();
}

void AEMRLabAnalyzerMachine::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    ApplyTestButtonColors();
}

void AEMRLabAnalyzerMachine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRLabAnalyzerMachine, bLidClosed);
    DOREPLIFETIME(AEMRLabAnalyzerMachine, bIsSpinning);
    DOREPLIFETIME(AEMRLabAnalyzerMachine, SelectedTests);
}

FGameplayEventData AEMRLabAnalyzerMachine::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    FGameplayEventData EventData;
    EventData.EventTag = EMRTags::Machine::LabAnalyzer;
    EventData.Instigator = InterActor;
    EventData.Target = const_cast<AEMRLabAnalyzerMachine*>(this);
    EventData.OptionalObject = const_cast<AEMRLabAnalyzerMachine*>(this);
    return EventData;
}

FText AEMRLabAnalyzerMachine::GetInteractableDisplayName_Implementation() const
{
    if (InteractableComponent)
    {
        return InteractableComponent->GetDisplayName();
    }

    return FText::FromString(GetName());
}

bool AEMRLabAnalyzerMachine::IsInteractableEnabled_Implementation() const
{
    return InteractableComponent ? InteractableComponent->IsEnabled() : true;
}

void AEMRLabAnalyzerMachine::TryStartExam(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    if (CurrentOperator.IsValid() && CurrentOperator.Get() != Player)
    {
        EMR_LAB_LOG(Log, "StartExam rejected: operator already %s", *GetNameSafe(CurrentOperator.Get()));
        return;
    }

    CurrentOperator = Player;
    EMR_LAB_LOG(Log, "StartExam operator=%s machine=%s", *GetNameSafe(Player), *GetNameSafe(this));
    Player->Client_BeginLabAnalyzerExam(this, ExamInputMappingContext);
}

void AEMRLabAnalyzerMachine::StopExam(AEMRPlayerCharacter* Player, bool bFromCancel)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    if (CurrentOperator.Get() != Player)
    {
        return;
    }

    EMR_LAB_LOG(Log, "StopExam operator=%s cancel=%s", *GetNameSafe(Player), bFromCancel ? TEXT("true") : TEXT("false"));
    Player->Client_EndLabAnalyzerExam(this);
    CurrentOperator = nullptr;
}

void AEMRLabAnalyzerMachine::HandleStartButtonPressed(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    if (bIsSpinning || !bLidClosed)
    {
        EMR_LAB_LOG(Log, "StartButton ignored: spinning=%s lidClosed=%s", bIsSpinning ? TEXT("true") : TEXT("false"), bLidClosed ? TEXT("true") : TEXT("false"));
        PlayCueForNearbyPlayers(StartRejectedCueTag);
        return;
    }

    bool bHasPatientTube = false;
    const bool bBalanced = IsCentrifugeBalanced(bHasPatientTube);
    if (!bBalanced || !bHasPatientTube)
    {
        EMR_LAB_LOG(Log, "StartButton unbalanced: balanced=%s hasPatientTube=%s totalInserted=%d",
            bBalanced ? TEXT("true") : TEXT("false"),
            bHasPatientTube ? TEXT("true") : TEXT("false"),
            InsertedTubes.Num());
        PlayCueForNearbyPlayers(StartRejectedCueTag);
        PlayCueForNearbyPlayers(UnbalancedCueTag);
        return;
    }

    EMR_LAB_LOG(Log, "StartButton accepted: tests=%s", *SelectedTests.ToStringSimple());
    CurrentOperator = Player;
    bIsSpinning = true;
    OnRep_SpinState();
    UpdateTubeInteractionLocks();
    ForceNetUpdate();
    PlayCueForNearbyPlayers(StartAcceptedCueTag);
    PlayCueForNearbyPlayers(RunningCueTag);

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(SpinTimerHandle, this, &ThisClass::HandleSpinCompleted, SpinDuration, false);
    }
}

void AEMRLabAnalyzerMachine::HandleLidTogglePressed(AEMRPlayerCharacter* Player)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    if (bIsSpinning)
    {
        EMR_LAB_LOG(Log, "LidToggle ignored: spinning");
        return;
    }

    bLidClosed = !bLidClosed;
    EMR_LAB_LOG(Log, "LidToggle nowClosed=%s", bLidClosed ? TEXT("true") : TEXT("false"));
    OnRep_LidState();
    PlayCueForNearbyPlayers(bLidClosed ? LidCloseCueTag : LidOpenCueTag);
    UpdateTubeInteractionLocks();
    ForceNetUpdate();
}

void AEMRLabAnalyzerMachine::HandleTestButtonPressed(AEMRPlayerCharacter* Player, const FGameplayTag& TestTag)
{
    if (!HasAuthority() || !Player)
    {
        return;
    }

    if (bIsSpinning)
    {
        EMR_LAB_LOG(Log, "TestButton ignored: spinning");
        return;
    }

    if (!TestTag.IsValid() || !TestTag.MatchesTag(EMRTags::Abilities::Exam::LabAnalyzer::Root))
    {
        return;
    }

    if (SelectedTests.HasTagExact(TestTag))
    {
        SelectedTests.RemoveTag(TestTag);
        EMR_LAB_LOG(Log, "TestButton deselected %s", *TestTag.ToString());
    }
    else
    {
        SelectedTests.AddTag(TestTag);
        EMR_LAB_LOG(Log, "TestButton selected %s", *TestTag.ToString());
    }

    OnRep_SelectedTests();
    PlayCueForNearbyPlayers(TestButtonCueTag);
    ForceNetUpdate();
}

bool AEMRLabAnalyzerMachine::TryInsertTube(AEMRLabAnalyzerTube* Tube)
{
    if (!HasAuthority() || !Tube)
    {
        return false;
    }

    if (bIsSpinning || bLidClosed)
    {
        EMR_LAB_LOG(Log, "InsertTube rejected: spinning=%s lidClosed=%s tube=%s", bIsSpinning ? TEXT("true") : TEXT("false"),
            bLidClosed ? TEXT("true") : TEXT("false"), *GetNameSafe(Tube));
        return false;
    }

    if (InsertedTubes.Contains(Tube))
    {
        EMR_LAB_LOG(Log, "InsertTube rejected: already inserted tube=%s", *GetNameSafe(Tube));
        return false;
    }

    if (CachedTubeSlotAnchors.IsEmpty() && TubeSlotAnchors.Num() > 0)
    {
        CacheTubeSlotAnchors();
    }

    if (TubeSlots.IsEmpty() && CachedTubeSlotAnchors.Num() > 0)
    {
        const int32 SlotCount = FMath::Min(CachedTubeSlotAnchors.Num(), 14);
        TubeSlots.SetNum(SlotCount);
    }

    const int32 SlotIndex = FindAvailableSlotIndex();
    if (SlotIndex == INDEX_NONE)
    {
        EMR_LAB_LOG(Log, "InsertTube rejected: no free slots tube=%s", *GetNameSafe(Tube));
        return false;
    }

    AssignTubeToSlot(Tube, SlotIndex);
    EMR_LAB_LOG(Log, "InsertTube ok: tube=%s slot=%d", *GetNameSafe(Tube), SlotIndex);
    PlayCueForNearbyPlayers(TubeInsertedCueTag);
    return true;
}

bool AEMRLabAnalyzerMachine::TryTrashTube(AEMRLabAnalyzerTube* Tube, AEMRPlayerCharacter* Player)
{
    (void)Player;
    if (!HasAuthority() || !Tube)
    {
        return false;
    }

    if (!Tube->CanBeTrashed())
    {
        EMR_LAB_LOG(Log, "TrashTube rejected: tube=%s", *GetNameSafe(Tube));
        return false;
    }

    RemoveTubeFromSlot(Tube);
    EMR_LAB_LOG(Log, "TrashTube ok: tube=%s", *GetNameSafe(Tube));
    Tube->Destroy();
    return true;
}

bool AEMRLabAnalyzerMachine::IsStartButtonComponent(const UPrimitiveComponent* Component) const
{
    return Component && StartButtonMesh && Component == StartButtonMesh;
}

bool AEMRLabAnalyzerMachine::IsLidComponent(const UPrimitiveComponent* Component) const
{
    return Component && LidMesh && Component == LidMesh;
}

bool AEMRLabAnalyzerMachine::GetTestTagForComponent(const UPrimitiveComponent* Component, FGameplayTag& OutTag) const
{
    if (!Component)
    {
        return false;
    }

    for (const FEMRLabAnalyzerTestButtonDef& ButtonDef : TestButtons)
    {
        UPrimitiveComponent* ButtonComponent = Cast<UPrimitiveComponent>(ButtonDef.ButtonMesh.GetComponent(const_cast<AEMRLabAnalyzerMachine*>(this)));
        if (ButtonComponent && Component == ButtonComponent)
        {
            OutTag = ButtonDef.TestTag;
            return OutTag.IsValid();
        }
    }

    return false;
}

void AEMRLabAnalyzerMachine::HandleTubePickedUp(AEMRLabAnalyzerTube* Tube)
{
    if (!HasAuthority() || !Tube)
    {
        return;
    }

    EMR_LAB_LOG(Log, "TubePickedUp: tube=%s", *GetNameSafe(Tube));
    RemoveTubeFromSlot(Tube);
}

void AEMRLabAnalyzerMachine::OnRep_LidState()
{
    HandleLidStateChanged(bLidClosed);
    ApplyLidRotation();
}

void AEMRLabAnalyzerMachine::OnRep_SpinState()
{
    HandleSpinStateChanged(bIsSpinning);
    UpdateTickEnabled();
}

void AEMRLabAnalyzerMachine::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bIsLidAnimating)
    {
        UpdateLidRotation(DeltaSeconds);
    }

    if (bIsSpinning)
    {
        RotateRotor(DeltaSeconds);
    }
}

void AEMRLabAnalyzerMachine::OnRep_SelectedTests()
{
    HandleSelectedTestsChanged();
}

void AEMRLabAnalyzerMachine::HandlePatientQueuedForExam(AEMRPatient* Patient, FGameplayTag ExamTag)
{
    if (!HasAuthority() || !Patient)
    {
        return;
    }

    if (!ExamTag.MatchesTag(EMRTags::Abilities::Exam::LabAnalyzer::Root))
    {
        return;
    }

    EMR_LAB_LOG(Log, "PatientQueued: patient=%s exam=%s", *GetNameSafe(Patient), *ExamTag.ToString());
    if (const TObjectPtr<AEMRLabAnalyzerTube>* ExistingTube = SpawnedTubesByPatient.Find(Patient))
    {
        if (IsValid(*ExistingTube))
        {
            return;
        }

        SpawnedTubesByPatient.Remove(Patient);
    }

    if (!PatientTubeClass)
    {
        EMR_LAB_LOG(Warning, "PatientTubeClass missing on %s", *GetNameSafe(this));
        return;
    }

    const FGameplayTagContainer RequiredTests = GetLabTestsForPatient(Patient, ExamTag);
    if (RequiredTests.IsEmpty())
    {
        EMR_LAB_LOG(Log, "PatientQueued: no required tests for patient=%s", *GetNameSafe(Patient));
        return;
    }

    const FTransform SpawnTransform = GetSpawnPointTransform();
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AEMRLabAnalyzerTube* Tube = GetWorld()->SpawnActor<AEMRLabAnalyzerTube>(PatientTubeClass, SpawnTransform, SpawnParams);
    if (!Tube)
    {
        EMR_LAB_LOG(Warning, "Tube spawn failed for patient=%s", *GetNameSafe(Patient));
        return;
    }

    Tube->InitializeTube(Patient, RequiredTests);
    EMR_LAB_LOG(Log, "Tube spawned=%s patient=%s tests=%s", *GetNameSafe(Tube), *GetNameSafe(Patient), *RequiredTests.ToStringSimple());
    Tube->OnDestroyed.AddDynamic(this, &ThisClass::HandleSpawnedTubeDestroyed);
    SpawnedTubesByPatient.Add(Patient, Tube);
}

void AEMRLabAnalyzerMachine::HandleSpawnedTubeDestroyed(AActor* DestroyedActor)
{
    AEMRLabAnalyzerTube* Tube = Cast<AEMRLabAnalyzerTube>(DestroyedActor);
    if (!Tube)
    {
        return;
    }

    EMR_LAB_LOG(Log, "Tube destroyed: %s", *GetNameSafe(Tube));
    for (auto It = SpawnedTubesByPatient.CreateIterator(); It; ++It)
    {
        if (It.Value() == Tube)
        {
            It.RemoveCurrent();
        }
    }

    RemoveTubeFromSlot(Tube);
}

void AEMRLabAnalyzerMachine::CacheSpawnPoint()
{
    if (CachedSpawnPoint.IsValid())
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    float BestDistanceSq = MAX_flt;
    AEMRLabAnalyzerTubeSpawnPoint* BestPoint = nullptr;

    for (TActorIterator<AEMRLabAnalyzerTubeSpawnPoint> It(World); It; ++It)
    {
        AEMRLabAnalyzerTubeSpawnPoint* SpawnPoint = *It;
        if (!SpawnPoint)
        {
            continue;
        }

        const float DistSq = FVector::DistSquared(SpawnPoint->GetActorLocation(), GetActorLocation());
        if (DistSq < BestDistanceSq)
        {
            BestDistanceSq = DistSq;
            BestPoint = SpawnPoint;
        }
    }

    if (BestPoint)
    {
        CachedSpawnPoint = BestPoint;
        EMR_LAB_LOG(Log, "SpawnPoint cached: %s", *GetNameSafe(BestPoint));
    }
    else
    {
        EMR_LAB_LOG(Log, "SpawnPoint not found, using machine transform");
    }
}

void AEMRLabAnalyzerMachine::CacheTubeSlotAnchors()
{
    CachedTubeSlotAnchors.Reset();

    for (const FComponentReference& AnchorRef : TubeSlotAnchors)
    {
        UActorComponent* Component = AnchorRef.GetComponent(this);
        USceneComponent* SceneComponent = Cast<USceneComponent>(Component);
        if (SceneComponent)
        {
            CachedTubeSlotAnchors.Add(SceneComponent);
        }
    }

    EMR_LAB_LOG(Log, "Cached %d tube slot anchors", CachedTubeSlotAnchors.Num());
    for (int32 Index = 0; Index < CachedTubeSlotAnchors.Num(); ++Index)
    {
        if (USceneComponent* Anchor = CachedTubeSlotAnchors[Index].Get())
        {
            EMR_LAB_LOG(Log, "SlotAnchor[%d]=%s loc=%s", Index, *GetNameSafe(Anchor), *Anchor->GetComponentLocation().ToString());
        }
    }
}

USceneComponent* AEMRLabAnalyzerMachine::GetTubeSlotAnchor(int32 Index) const
{
    if (CachedTubeSlotAnchors.IsValidIndex(Index))
    {
        return CachedTubeSlotAnchors[Index].Get();
    }

    return nullptr;
}

FTransform AEMRLabAnalyzerMachine::GetSpawnPointTransform() const
{
    if (CachedSpawnPoint.IsValid())
    {
        return CachedSpawnPoint->GetActorTransform();
    }

    return GetActorTransform();
}

void AEMRLabAnalyzerMachine::SpawnBalanceTube()
{
    if (!HasAuthority() || BalanceTubeClass == nullptr)
    {
        return;
    }

    if (BalanceTube.IsValid())
    {
        return;
    }

    const USceneComponent* SpawnRoot = BalanceTubeSpawnPoint;
    const FTransform SpawnTransform = SpawnRoot ? SpawnRoot->GetComponentTransform() : GetActorTransform();

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AEMRLabAnalyzerTube* Tube = GetWorld()->SpawnActor<AEMRLabAnalyzerTube>(BalanceTubeClass, SpawnTransform, SpawnParams);
    if (!Tube)
    {
        EMR_LAB_LOG(Warning, "Balance tube spawn failed");
        return;
    }

    Tube->SetBalanceTube(true);
    BalanceTube = Tube;
    EMR_LAB_LOG(Log, "Balance tube spawned: %s", *GetNameSafe(Tube));
}

void AEMRLabAnalyzerMachine::HandleSpinCompleted()
{
    if (!HasAuthority())
    {
        return;
    }

    bIsSpinning = false;
    OnRep_SpinState();

    UEMRExamQueueSubsystem* QueueSubsystem = nullptr;
    if (UWorld* World = GetWorld())
    {
        if (UGameInstance* GameInstance = World->GetGameInstance())
        {
            QueueSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>();
        }
    }

    EMR_LAB_LOG(Log, "SpinCompleted tests=%s tubes=%d", *SelectedTests.ToStringSimple(), InsertedTubes.Num());
    for (AEMRLabAnalyzerTube* Tube : InsertedTubes)
    {
        if (!Tube || Tube->IsBalanceTube())
        {
            continue;
        }

        Tube->MarkTestsCompleted(SelectedTests);

        if (!QueueSubsystem || Tube->HasTriggeredExamCompletion() || Tube->IsAbandoned())
        {
            continue;
        }

        if (!Tube->AreAllTestsCompleted())
        {
            continue;
        }

        AEMRPatient* Patient = Tube->GetOwningPatient();
        if (!Patient)
        {
            continue;
        }

        const FGameplayTagContainer& RequiredTests = Tube->GetRequiredTests();
        for (const FGameplayTag& TestTag : RequiredTests)
        {
            if (!TestTag.IsValid())
            {
                continue;
            }

            QueueSubsystem->CompleteExamForPatient(Patient, TestTag, true);
        }

        Tube->MarkExamCompletionTriggered();
    }

    SelectedTests.Reset();
    OnRep_SelectedTests();
    PlayCueForNearbyPlayers(CompletedCueTag);
    CurrentOperator = nullptr;
    UpdateTubeInteractionLocks();
    ForceNetUpdate();
}

void AEMRLabAnalyzerMachine::UpdateTubeInteractionLocks()
{
    const bool bShouldLock = bLidClosed || bIsSpinning;
    for (AEMRLabAnalyzerTube* Tube : InsertedTubes)
    {
        if (Tube)
        {
            Tube->SetInteractionLocked(bShouldLock);
        }
    }
}

bool AEMRLabAnalyzerMachine::IsCentrifugeBalanced(bool& bHasPatientTube) const
{
    int32 TotalTubes = 0;
    bHasPatientTube = false;

    for (const AEMRLabAnalyzerTube* Tube : InsertedTubes)
    {
        if (!Tube)
        {
            continue;
        }

        ++TotalTubes;
        if (!Tube->IsBalanceTube())
        {
            bHasPatientTube = true;
        }
    }

    return TotalTubes > 0 && (TotalTubes % 2 == 0);
}

int32 AEMRLabAnalyzerMachine::FindAvailableSlotIndex() const
{
    if (TubeSlots.IsEmpty())
    {
        return INDEX_NONE;
    }

    for (int32 Index = 0; Index < TubeSlots.Num(); ++Index)
    {
        if (!TubeSlots[Index])
        {
            return Index;
        }
    }

    return INDEX_NONE;
}

void AEMRLabAnalyzerMachine::AssignTubeToSlot(AEMRLabAnalyzerTube* Tube, int32 SlotIndex)
{
    if (!Tube || SlotIndex == INDEX_NONE)
    {
        return;
    }

    USceneComponent* Anchor = GetTubeSlotAnchor(SlotIndex);
    if (!Anchor)
    {
        EMR_LAB_LOG(Log, "AssignTubeToSlot failed: no anchor slot=%d cached=%d", SlotIndex, CachedTubeSlotAnchors.Num());
        return;
    }

    if (UEMRCarryableComponent* Carryable = Tube->GetCarryableComponent())
    {
        Carryable->DropAtLocation(Anchor->GetComponentLocation());
    }

    Tube->AttachToComponent(Anchor, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    Tube->SetActorTransform(Anchor->GetComponentTransform());
    EMR_LAB_LOG(Log, "AssignTubeToSlot attached tube=%s slot=%d anchor=%s loc=%s",
        *GetNameSafe(Tube),
        SlotIndex,
        *GetNameSafe(Anchor),
        *Anchor->GetComponentLocation().ToString());
    Tube->SetInsertedInMachine(this);
    Tube->SetInteractionLocked(bLidClosed || bIsSpinning);

    if (TubeSlots.IsValidIndex(SlotIndex))
    {
        TubeSlots[SlotIndex] = Tube;
    }

    InsertedTubes.AddUnique(Tube);
}

void AEMRLabAnalyzerMachine::RemoveTubeFromSlot(AEMRLabAnalyzerTube* Tube)
{
    if (!Tube)
    {
        return;
    }

    InsertedTubes.Remove(Tube);

    for (int32 Index = 0; Index < TubeSlots.Num(); ++Index)
    {
        if (TubeSlots[Index] == Tube)
        {
            TubeSlots[Index] = nullptr;
        }
    }

    Tube->SetInsertedInMachine(nullptr);
    Tube->SetInteractionLocked(false);
    if (UEMRCarryableComponent* Carryable = Tube->GetCarryableComponent())
    {
        if (Carryable->IsCarried())
        {
            return;
        }
    }

    Tube->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Tube->SetReplicateMovement(true);
}

void AEMRLabAnalyzerMachine::PlayCue(AEMRPlayerCharacter* Player, const FGameplayTag& CueTag)
{
    if (!Player || !CueTag.IsValid())
    {
        return;
    }

    if (UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent())
    {
        FGameplayCueParameters CueParams;
        CueParams.Location = GetActorLocation();
        CueParams.SourceObject = this;
        CueParams.EffectCauser = this;
        ASC->ExecuteGameplayCue(CueTag, CueParams);
    }
}

void AEMRLabAnalyzerMachine::ApplyTestButtonColors()
{
    if (TestButtons.IsEmpty())
    {
        return;
    }

    for (const FEMRLabAnalyzerTestButtonDef& ButtonDef : TestButtons)
    {
        UPrimitiveComponent* ButtonComponent = Cast<UPrimitiveComponent>(ButtonDef.ButtonMesh.GetComponent(this));
        if (!ButtonComponent)
        {
            continue;
        }

        if (TestButtonMaterial)
        {
            ButtonComponent->SetMaterial(0, TestButtonMaterial);
        }

        if (TestButtonColorParameterName.IsNone())
        {
            continue;
        }

        UMaterialInstanceDynamic* MID = ButtonComponent->CreateDynamicMaterialInstance(0);
        if (MID)
        {
            MID->SetVectorParameterValue(TestButtonColorParameterName, ButtonDef.ButtonColor);
        }
    }
}

void AEMRLabAnalyzerMachine::ApplyLidRotation()
{
    if (!LidMesh)
    {
        return;
    }

    TargetLidRotation = bLidClosed ? LidClosedRotation : LidOpenRotation;
    if (LidInterpSpeed <= 0.0f || LidMesh->GetRelativeRotation().Equals(TargetLidRotation, 0.1f))
    {
        LidMesh->SetRelativeRotation(TargetLidRotation, false, nullptr, ETeleportType::None);
        bIsLidAnimating = false;
        UpdateTickEnabled();
        return;
    }

    bIsLidAnimating = true;
    UpdateTickEnabled();
}

void AEMRLabAnalyzerMachine::UpdateLidRotation(float DeltaSeconds)
{
    if (!LidMesh)
    {
        bIsLidAnimating = false;
        UpdateTickEnabled();
        return;
    }

    const FRotator CurrentRotation = LidMesh->GetRelativeRotation();
    const FRotator NewRotation = FMath::RInterpTo(CurrentRotation, TargetLidRotation, DeltaSeconds, LidInterpSpeed);
    LidMesh->SetRelativeRotation(NewRotation, false, nullptr, ETeleportType::None);

    if (NewRotation.Equals(TargetLidRotation, 0.1f))
    {
        LidMesh->SetRelativeRotation(TargetLidRotation, false, nullptr, ETeleportType::None);
        bIsLidAnimating = false;
        UpdateTickEnabled();
    }
}

void AEMRLabAnalyzerMachine::RotateRotor(float DeltaSeconds)
{
    if (!CentrifugeRotorMesh || RotorDegreesPerSecond <= 0.0f)
    {
        return;
    }

    const float DeltaYaw = RotorDegreesPerSecond * DeltaSeconds;
    const FRotator DeltaRotation(0.0f, DeltaYaw, 0.0f);
    CentrifugeRotorMesh->AddRelativeRotation(DeltaRotation, false, nullptr, ETeleportType::None);
}

void AEMRLabAnalyzerMachine::UpdateTickEnabled()
{
    SetActorTickEnabled(bIsSpinning || bIsLidAnimating);
}

void AEMRLabAnalyzerMachine::PlayCueForNearbyPlayers(const FGameplayTag& CueTag)
{
    if (!HasAuthority() || !CueTag.IsValid())
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const FVector Origin = GetActorLocation();
    const float Radius = FMath::Max(0.0f, CueRadius);
    const float RadiusSq = Radius * Radius;

    for (TActorIterator<AEMRPlayerCharacter> It(World); It; ++It)
    {
        AEMRPlayerCharacter* Player = *It;
        if (!Player)
        {
            continue;
        }

        if (FVector::DistSquared(Player->GetActorLocation(), Origin) > RadiusSq)
        {
            continue;
        }

        if (UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent())
        {
            FGameplayCueParameters CueParams;
            CueParams.Location = Origin;
            CueParams.SourceObject = this;
            CueParams.EffectCauser = this;
            ASC->ExecuteGameplayCue(CueTag, CueParams);
        }
    }
}

FGameplayTagContainer AEMRLabAnalyzerMachine::GetLabTestsForPatient(AEMRPatient* Patient, const FGameplayTag& ExamTag) const
{
    FGameplayTagContainer Result;

    if (!Patient)
    {
        return Result;
    }

    const UEMRExamQueueSubsystem* QueueSubsystem = GetWorld() ? GetWorld()->GetGameInstance()->GetSubsystem<UEMRExamQueueSubsystem>() : nullptr;
    if (!QueueSubsystem)
    {
        return Result;
    }

    const FGameplayTagContainer MissingTests = QueueSubsystem->GetMissingRequiredExamsForPatient(Patient);
    for (const FGameplayTag& MissingTag : MissingTests)
    {
        if (MissingTag.MatchesTag(EMRTags::Abilities::Exam::LabAnalyzer::Root))
        {
            Result.AddTag(MissingTag);
        }
    }

    if (Result.IsEmpty() && ExamTag.MatchesTag(EMRTags::Abilities::Exam::LabAnalyzer::Root))
    {
        Result.AddTag(ExamTag);
    }

    return Result;
}
