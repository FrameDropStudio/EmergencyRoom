#include "Subsystems/EMRNightShiftSpawnSubsystem.h"

#include "Characters/Patient/EMRPatient.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRBaseMachine.h"
#include "Curves/CurveFloat.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GameFramework/PlayerController.h"
#include "Environment/EMRPatientEntryPoint.h"
#include "Environment/EMRWaitingRoomArea.h"
#include "Environment/EMRWaitingRoomManagerComponent.h"
#include "Environment/EMRWaitingSeatComponent.h"
#include "GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.h"
#include "Subsystems/EMRNavigationIntentSubsystem.h"
#include "Subsystems/EMRPatientPoolSubsystem.h"
#include "Data/EMRNightShiftDifficultyRewards.h"
#include "Framework/EMRAssetManager.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffectTypes.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogNightShiftSpawn, Log, All);

namespace
{
    static constexpr float PlayerRefreshInterval = 1.0f;
}


void UEMRNightShiftSpawnSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
}


void UEMRNightShiftSpawnSubsystem::Deinitialize()
{
    StopNightShiftSpawning();
    Super::Deinitialize();
}


void UEMRNightShiftSpawnSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
}


TStatId UEMRNightShiftSpawnSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEMRNightShiftSpawnSubsystem, STATGROUP_Tickables);
}


FEMRNightShiftSpawnDebugInfo UEMRNightShiftSpawnSubsystem::GetDebugInfo() const
{
    FEMRNightShiftSpawnDebugInfo Info;
    Info.bSpawningEnabled = bSpawningEnabled;
    Info.ElapsedSeconds = ElapsedSeconds;
    Info.BaseAccumulator = BaseAccumulator;
    Info.ActivePatientCount = ActivePatientCount;
    Info.PendingRequestCount = PendingSpawnRequests.Num();
    Info.SpawnSequenceCounter = SpawnSequenceCounter;
    Info.CachedPlayerCount = CachedPlayerCount;
    Info.bImmediateRequestPending = bImmediateRequestPending;
    Info.ActiveProfile = ActiveProfile;

    Info.Modifiers.Reserve(ModifierStates.Num());
    for (const FSpawnModifierState& ModifierState : ModifierStates)
    {
        FEMRNightShiftSpawnModifierDebug& ModifierDebug = Info.Modifiers.AddDefaulted_GetRef();
        ModifierDebug.ModifierDefinition = ModifierState.ModifierDefinition;
        ModifierDebug.Accumulator = ModifierState.Accumulator;
        ModifierDebug.bEnabled = ModifierState.bEnabled;
    }

    Info.PendingRequests = PendingSpawnRequests;
    Algo::Sort(Info.PendingRequests, [](const FEMRNightShiftSpawnRequest& A, const FEMRNightShiftSpawnRequest& B)
    {
        return A.SequenceId < B.SequenceId;
    });

    return Info;
}


void UEMRNightShiftSpawnSubsystem::Tick(float DeltaTime)
{
    if (!bSpawningEnabled)
    {
        return;
    }

    if (!EnsureServerContext())
    {
        UE_LOG(LogNightShiftSpawn, Warning, TEXT("[Tick] Lost server context, stopping spawning."));
        StopNightShiftSpawning();
        return;
    }

    ElapsedSeconds += DeltaTime;
    PlayerRefreshAccumulator += DeltaTime;

    if (PlayerRefreshAccumulator >= PlayerRefreshInterval)
    {
        RefreshPlayerCount();
        PlayerRefreshAccumulator = 0.f;
    }

    GenerateBaseRequests(DeltaTime);
    GenerateModifierRequests(DeltaTime);

    if (bImmediateRequestPending)
    {
        UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Tick] Immediate request pending, forcing pump."));
        PumpQueue();
    }

    PumpQueue();
}


bool UEMRNightShiftSpawnSubsystem::StartNightShiftSpawning(const UEMRNightShiftDefinition* Definition)
{
    if (!Definition || !EnsureServerContext())
    {
        UE_LOG(LogNightShiftSpawn, Warning, TEXT("[Start] Failed to start spawning (Definition=%p, ServerContext=%d)."), Definition, EnsureServerContext());
        return false;
    }

    ActiveDefinition = Definition;
    ActiveProfile = Definition->SpawnProfile;
    LoadDifficultyRewardTable();

    UE_LOG(LogNightShiftSpawn, Log, TEXT("[Start] Starting NightShift \"%s\" | Difficulty=%s | MaxConcurrent=%d"),
        *Definition->GetName(), *StaticEnum<EEMRNightShiftDifficultyTier>()->GetValueAsString(Definition->DifficultyTier), ActiveProfile.MaxConcurrentPatients);

    ResetRuntimeState();

    BaseSpawnCurve = Definition->SpawnProfile.SpawnRateCurve.LoadSynchronous();
    PlayerCountMultiplierCurve = Definition->SpawnProfile.PlayerCountMultiplierCurve.LoadSynchronous();

    UE_LOG(LogNightShiftSpawn, Log, TEXT("[Start] BaseCurve=%s PlayerMultCurve=%s"),
        BaseSpawnCurve ? *BaseSpawnCurve->GetPathName() : TEXT("None"),
        PlayerCountMultiplierCurve ? *PlayerCountMultiplierCurve->GetPathName() : TEXT("None"));

    ModifierStates.Reset();
    for (const FEMRNightShiftSpawnModifier& Modifier : Definition->SpawnProfile.SpawnModifiers)
    {
        FSpawnModifierState& ModifierState = ModifierStates.AddDefaulted_GetRef();
        ModifierState.ModifierDefinition = Modifier;
        ModifierState.SpawnCurve = Modifier.SpawnRateCurve.LoadSynchronous();
        ModifierState.bEnabled = Modifier.bEnabledByDefault;
        ModifierState.Accumulator = 0.f;

        UE_LOG(LogNightShiftSpawn, Log, TEXT("[Start] Modifier %s | Enabled=%d | Curve=%s"),
            *Modifier.ModifierTag.ToString(), Modifier.bEnabledByDefault,
            ModifierState.SpawnCurve ? *ModifierState.SpawnCurve->GetPathName() : TEXT("None"));
    }

    RefreshPlayerCount();
    bSpawningEnabled = true;
    PumpQueue();
    return true;
}


void UEMRNightShiftSpawnSubsystem::StopNightShiftSpawning()
{
    if (bSpawningEnabled)
    {
        UE_LOG(LogNightShiftSpawn, Log, TEXT("[Stop] Stopping NightShift spawning."));
    }

    bSpawningEnabled = false;
    bImmediateRequestPending = false;
    ActiveDefinition.Reset();
    ModifierStates.Reset();
    PendingSpawnRequests.Reset();
}


void UEMRNightShiftSpawnSubsystem::SetSpawnModifierEnabled(FGameplayTag ModifierTag, bool bEnabled)
{
    for (FSpawnModifierState& ModifierState : ModifierStates)
    {
        if (ModifierState.ModifierDefinition.ModifierTag == ModifierTag)
        {
            UE_LOG(LogNightShiftSpawn, Log, TEXT("[Modifier] %s -> Enabled=%d"), *ModifierTag.ToString(), bEnabled);
            ModifierState.bEnabled = bEnabled;
            ModifierState.Accumulator = 0.f;
            break;
        }
    }
}


void UEMRNightShiftSpawnSubsystem::NotifyActivePatientReleased()
{
    ActivePatientCount = FMath::Max(0, ActivePatientCount - 1);
    UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Release] Active patients decremented -> %d"), ActivePatientCount);
}


void UEMRNightShiftSpawnSubsystem::RequestImmediateSpawn(const FGameplayTagContainer& SourceTags)
{
        if (!bSpawningEnabled)
        {
        UE_LOG(LogNightShiftSpawn, Warning, TEXT("[Immediate] Request ignored, spawning disabled."));
                return;
        }

    UE_LOG(LogNightShiftSpawn, Log, TEXT("[Immediate] Request queued | Tags=%s"),
        *SourceTags.ToStringSimple());

        EnqueueImmediateRequest(SourceTags);
}


void UEMRNightShiftSpawnSubsystem::ResetRuntimeState()
{
    BaseAccumulator = 0.f;
    PlayerRefreshAccumulator = 0.f;
    ElapsedSeconds = 0.f;
    PendingSpawnRequests.Reset();
    SpawnSequenceCounter = 0;
    ActivePatientCount = 0;
}

bool UEMRNightShiftSpawnSubsystem::EnsureServerContext() const
{
    const UWorld* World = GetWorld();
    return World && World->GetNetMode() != NM_Client;
}

void UEMRNightShiftSpawnSubsystem::RefreshPlayerCount()
{
    int32 PlayerCount = 0;
    if (const UWorld* World = GetWorld())
    {
        for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
        {
            ++PlayerCount;
        }
    }
    CachedPlayerCount = FMath::Max(PlayerCount, 1);
    UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Players] Count=%d"), CachedPlayerCount);
}

float UEMRNightShiftSpawnSubsystem::EvaluateRatePerSecond(const UCurveFloat* Curve) const
{
    if (!Curve || ActiveProfile.MaxConcurrentPatients <= 0)
    {
        return 0.f;
    }

    const float CurveValue = Curve ? Curve->GetFloatValue(ElapsedSeconds) : 1.f;
    float PlayerMult = 1.f;
    if (PlayerCountMultiplierCurve)
    {
        PlayerMult = PlayerCountMultiplierCurve->GetFloatValue(static_cast<float>(CachedPlayerCount));
    }

    float OvertimeMult = 1.f;
    if (const AEMRNightShiftGameState* NightShiftGameState = GetNightShiftGameState())
    {
        OvertimeMult = NightShiftGameState->GetOvertimeSpawnRateMultiplier();
    }

    return FMath::Max(CurveValue * PlayerMult * OvertimeMult, 0.f);
}

float UEMRNightShiftSpawnSubsystem::BuildNightShiftReward() const
{
    if (!ActiveDefinition.IsValid())
    {
        return 0.f;
    }

    const float DifficultyMultiplier = GetDifficultyRewardMultiplier(ActiveDefinition->DifficultyTier);
    const float Reward = FMath::Max(ActiveDefinition->NightShiftReward * DifficultyMultiplier, 0.f);
    return Reward;
}

void UEMRNightShiftSpawnSubsystem::LoadDifficultyRewardTable()
{
    if (CachedDifficultyRewardTable)
    {
        return;
    }

    TArray<const UEMRSubsystemConfig*> Configs;
    if (!UEMRAssetManager::Get().CollectLoadedSubsystemConfig(Configs) || Configs.Num() == 0)
    {
        return;
    }

    if (const UEMRSubsystemConfig* Config = Configs[0])
    {
        CachedDifficultyRewardTable = Config->GetNightShiftDifficultyRewardsTable();
    }
}

float UEMRNightShiftSpawnSubsystem::GetDifficultyRewardMultiplier(EEMRNightShiftDifficultyTier Difficulty) const
{
    if (!CachedDifficultyRewardTable)
    {
        return 1.f;
    }

    TArray<FEMRNightShiftDifficultyRewardRow*> AllRows;
    CachedDifficultyRewardTable->GetAllRows(TEXT("GetDifficultyRewardMultiplier"), AllRows);

    for (const FEMRNightShiftDifficultyRewardRow* Row : AllRows)
    {
        if (Row && Row->NightShiftDifficulty == Difficulty)
        {
            return Row->RewardMultiplier;
        }
    }

    return 1.f;
}

void UEMRNightShiftSpawnSubsystem::GenerateBaseRequests(float DeltaTime)
{
    if (!BaseSpawnCurve)
    {
        return;
    }

    const float RatePerSecond = EvaluateRatePerSecond(BaseSpawnCurve);
    if (RatePerSecond <= 0.f)
    {
        return;
    }

    BaseAccumulator += RatePerSecond * DeltaTime;
    while (BaseAccumulator >= 1.f)
    {
        BaseAccumulator -= 1.f;
        UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Base] Enqueue request | Rate=%.2f | Pending=%d"), RatePerSecond, PendingSpawnRequests.Num());
        EnqueueSpawnRequest({});
    }
}

void UEMRNightShiftSpawnSubsystem::GenerateModifierRequests(float DeltaTime)
{
    for (FSpawnModifierState& ModifierState : ModifierStates)
    {
        if (!ModifierState.bEnabled || !ModifierState.SpawnCurve)
        {
            continue;
        }

        const float RatePerSecond = EvaluateRatePerSecond(ModifierState.SpawnCurve);
        if (RatePerSecond <= 0.f)
        {
            continue;
        }

        ModifierState.Accumulator += RatePerSecond * DeltaTime;
        while (ModifierState.Accumulator >= 1.f)
        {
            ModifierState.Accumulator -= 1.f;
            UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Modifier] %s enqueued request | Rate=%.2f"), *ModifierState.ModifierDefinition.ModifierTag.ToString(), RatePerSecond);
            EnqueueSpawnRequest(FGameplayTagContainer(ModifierState.ModifierDefinition.ModifierTag));
        }
    }
}


void UEMRNightShiftSpawnSubsystem::PumpQueue()
{
    if (ActivePatientCount >= ActiveProfile.MaxConcurrentPatients)
    {
        UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Pump] Active=%d / %d, waiting."), ActivePatientCount, ActiveProfile.MaxConcurrentPatients);
        return;
    }

    while (PendingSpawnRequests.Num() > 0 && ActivePatientCount < ActiveProfile.MaxConcurrentPatients)
    {
        FEMRNightShiftSpawnRequest Request;
        PendingSpawnRequests.HeapPop(Request);
        UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Pump] Trying spawn | Seq=%d | Pending=%d"), Request.SequenceId, PendingSpawnRequests.Num());
        if (!TrySpawnPatient(Request))
        {
            UE_LOG(LogNightShiftSpawn, Warning, TEXT("[Pump] Spawn failed, requeue Seq=%d"), Request.SequenceId);
            PendingSpawnRequests.HeapPush(Request);
            break;
        }
    }

    bImmediateRequestPending = false;
}


void UEMRNightShiftSpawnSubsystem::EnqueueSpawnRequest(const FGameplayTagContainer& SourceTags)
{
    const int32 MaxPending = GetMaxPendingRequestCount();
    if (MaxPending > 0 && PendingSpawnRequests.Num() >= MaxPending)
    {
        UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Queue] Pending limit reached (%d). Dropping oldest request."), MaxPending);
        PendingSpawnRequests.HeapPopDiscard();
    }

    FEMRNightShiftSpawnRequest NewRequest;
    NewRequest.SequenceId = ++SpawnSequenceCounter;
    NewRequest.RequestTimestamp = ElapsedSeconds;
    NewRequest.RequestedDifficulty = ActiveDefinition.IsValid() ? ActiveDefinition->DifficultyTier : EEMRNightShiftDifficultyTier::Standard;
    NewRequest.NightShiftReward = BuildNightShiftReward();
    NewRequest.SourceTags = SourceTags;

    UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Queue] Enqueued Seq=%d | Difficulty=%s | NightShiftReward=%.2f | Tags=%s | Pending=%d"),
        NewRequest.SequenceId,
        *StaticEnum<EEMRNightShiftDifficultyTier>()->GetValueAsString(NewRequest.RequestedDifficulty),
        NewRequest.NightShiftReward,
        *SourceTags.ToStringSimple(),
        PendingSpawnRequests.Num() + 1);

	PendingSpawnRequests.HeapPush(NewRequest);
}


bool UEMRNightShiftSpawnSubsystem::TrySpawnPatient(const FEMRNightShiftSpawnRequest& Request)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        UE_LOG(LogNightShiftSpawn, Warning, TEXT("[Spawn] World missing for Seq=%d"), Request.SequenceId);
        return false;
    }

    UEMRPatientPoolSubsystem* PoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>();
    if (!PoolSubsystem)
    {
        UE_LOG(LogNightShiftSpawn, Warning, TEXT("[Spawn] PatientPoolSubsystem missing for Seq=%d"), Request.SequenceId);
        return false;
    }

    AEMRPatient* Patient = PoolSubsystem->AcquirePatient();
    if (!Patient)
    {
        UE_LOG(LogNightShiftSpawn, Warning, TEXT("[Spawn] AcquirePatient returned null for Seq=%d"), Request.SequenceId);
        return false;
    }

    FTransform SpawnTransform = BuildSpawnTransform();
    SpawnTransform.AddToTranslation(ComputeSpawnOffset());
    Patient->SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);

    UEMRWaitingRoomManagerComponent* WaitingRoomManager = nullptr;
    for (TActorIterator<AEMRWaitingRoomArea> It(World); It; ++It)
    {
        if (AEMRWaitingRoomArea* WaitingArea = *It)
        {
            WaitingRoomManager = WaitingArea->GetManagerComponent();
            if (WaitingRoomManager)
            {
                break;
            }
        }
    }

    if (WaitingRoomManager)
    {
        UEMRWaitingSeatComponent* AssignedSeat = nullptr;
        WaitingRoomManager->RequestSeatForPatient(Patient, AssignedSeat);

        if (UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent())
        {
            FGameplayEventData EventData;
            EventData.EventTag = EMRTags::Abilities::MoveToSeat;
            EventData.Target = Patient;
            EventData.OptionalObject = AssignedSeat;
            ASC->HandleGameplayEvent(EventData.EventTag, &EventData);
        }
    }

    ++ActivePatientCount;
    UE_LOG(LogNightShiftSpawn, Log, TEXT("[Spawn] Spawned Seq=%d | Active=%d | Location=%s"), Request.SequenceId, ActivePatientCount, *SpawnTransform.GetLocation().ToString());
    SpawnRequestNativeDelegate.Broadcast(Request);
    OnSpawnRequestReady_BP.Broadcast(Request);
    return true;
}


FTransform UEMRNightShiftSpawnSubsystem::BuildSpawnTransform() const
{
    FVector SpawnLocation = FVector::ZeroVector;
    FRotator SpawnRotation = FRotator::ZeroRotator;

    if (const UWorld* World = GetWorld())
    {
        bool bFoundEntryPoint = false;
        for (TActorIterator<AEMRPatientEntryPoint> It(World); It; ++It)
        {
            if (AEMRPatientEntryPoint* EntryPoint = *It)
            {
                const FTransform EntryTransform = EntryPoint->GetSpawnTransform();
                SpawnLocation = EntryTransform.GetLocation();
                SpawnRotation = EntryTransform.GetRotation().Rotator();
                bFoundEntryPoint = true;
                break;
            }
        }

        if (!bFoundEntryPoint)
        {
            AActor* ReferenceActor = nullptr;
            if (!ReferenceActor)
            {
                if (const APlayerController* PC = World->GetFirstPlayerController())
                {
                    ReferenceActor = PC->GetPawn();
                }
            }

            if (ReferenceActor)
            {
                if (const UGameInstance* GameInstance = World->GetGameInstance())
                {
                    if (const UEMRNavigationIntentSubsystem* NavigationSubsystem = GameInstance->GetSubsystem<UEMRNavigationIntentSubsystem>())
                    {
                        if (AEMRBaseMachine* ReceptionMachine = NavigationSubsystem->FindClosestMachine(ReferenceActor, EMRTags::Machine::Reception))
                        {
                            SpawnLocation = ReceptionMachine->GetActorLocation();
                            SpawnRotation = ReceptionMachine->GetActorRotation();
                        }
                    }
                }
            }
        }
    }

    return FTransform(SpawnRotation, SpawnLocation);
}


void UEMRNightShiftSpawnSubsystem::EnqueueImmediateRequest(const FGameplayTagContainer& SourceTags)
{
    EnqueueSpawnRequest(SourceTags);
    bImmediateRequestPending = true;
    UE_LOG(LogNightShiftSpawn, Verbose, TEXT("[Immediate] Flag set, queue size=%d"), PendingSpawnRequests.Num());
}


AEMRNightShiftGameState* UEMRNightShiftSpawnSubsystem::GetNightShiftGameState() const
{
    if (const UWorld* World = GetWorld())
    {
        return World->GetGameState<AEMRNightShiftGameState>();
    }
    return nullptr;
}

int32 UEMRNightShiftSpawnSubsystem::GetMaxPendingRequestCount() const
{
    return FMath::Max(ActiveProfile.MaxConcurrentPatients * 2, 0);
}

FVector UEMRNightShiftSpawnSubsystem::ComputeSpawnOffset() const
{
    if (SpawnOffsetSpacing <= 0.f || SpawnOffsetColumns <= 0)
    {
        return FVector::ZeroVector;
    }

    const int32 Index = SpawnOffsetCounter++;
    const int32 Column = Index % SpawnOffsetColumns;
    const int32 Row = Index / SpawnOffsetColumns;

    const float OffsetX = static_cast<float>(Row) * SpawnOffsetSpacing;
    const float OffsetY = static_cast<float>(Column) * SpawnOffsetSpacing;

    return FVector(OffsetX, OffsetY, 0.f);
}
