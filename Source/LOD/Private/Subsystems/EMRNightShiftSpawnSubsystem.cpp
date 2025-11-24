#include "Subsystems/EMRNightShiftSpawnSubsystem.h"

#include "Curves/CurveFloat.h"
#include "Framework/EMRRunGameState.h"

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

void UEMRNightShiftSpawnSubsystem::Tick(float DeltaTime)
{
    if (!bSpawningEnabled)
    {
        return;
    }

    if (!EnsureServerContext())
    {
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
    GenerateLayerRequests(DeltaTime);

    if (bImmediateRequestPending)
    {
        PumpQueue();
    }

    PumpQueue();
}

bool UEMRNightShiftSpawnSubsystem::StartNightShiftSpawning(const UEMRNightShiftDefinition* Definition)
{
    if (!Definition || !EnsureServerContext())
    {
        return false;
    }

    ActiveDefinition = Definition;
    ActiveProfile = Definition->SpawnProfile;

    ResetRuntimeState();

    BaseSpawnCurve = Definition->SpawnProfile.SpawnRateCurve.LoadSynchronous();
    PlayerCountMultiplierCurve = Definition->SpawnProfile.PlayerCountMultiplierCurve.LoadSynchronous();

    LayerStates.Reset();
    for (const FEMRNightShiftSpawnLayer& Layer : Definition->SpawnProfile.Layers)
    {
        FSpawnLayerState& LayerState = LayerStates.AddDefaulted_GetRef();
        LayerState.LayerDefinition = Layer;
        LayerState.SpawnCurve = Layer.SpawnRateCurve.LoadSynchronous();
        LayerState.bEnabled = Layer.bEnabledByDefault;
        LayerState.Accumulator = 0.f;
    }

    RefreshPlayerCount();
    bSpawningEnabled = true;
    PumpQueue();
    return true;
}

void UEMRNightShiftSpawnSubsystem::StopNightShiftSpawning()
{
    bSpawningEnabled = false;
    bImmediateRequestPending = false;
    ActiveDefinition.Reset();
    LayerStates.Reset();
    PendingSpawnRequests.Reset();
}

void UEMRNightShiftSpawnSubsystem::SetSpawnLayerEnabled(FGameplayTag LayerTag, bool bEnabled)
{
    for (FSpawnLayerState& LayerState : LayerStates)
    {
        if (LayerState.LayerDefinition.ActivationTag == LayerTag)
        {
            LayerState.bEnabled = bEnabled;
            LayerState.Accumulator = 0.f;
            break;
        }
    }
}

void UEMRNightShiftSpawnSubsystem::NotifyActivePatientReleased()
{
    ActivePatientCount = FMath::Max(0, ActivePatientCount - 1);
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

    return FMath::Max(CurveValue * PlayerMult, 0.f);
}

float UEMRNightShiftSpawnSubsystem::BuildRewardScalar(float AdditionalScalar) const
{
    float Scalar = ActiveProfile.BaseRewardScalar + AdditionalScalar;
    Scalar = FMath::Max(Scalar, 0.f);
    return Scalar;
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
        EnqueueSpawnRequest(0.f, {});
    }
}

void UEMRNightShiftSpawnSubsystem::GenerateLayerRequests(float DeltaTime)
{
    for (FSpawnLayerState& LayerState : LayerStates)
    {
        if (!LayerState.bEnabled || !LayerState.SpawnCurve)
        {
            continue;
        }

        const float RatePerSecond = EvaluateRatePerSecond(LayerState.SpawnCurve);
        if (RatePerSecond <= 0.f)
        {
            continue;
        }

        LayerState.Accumulator += RatePerSecond * DeltaTime;
        while (LayerState.Accumulator >= 1.f)
        {
            LayerState.Accumulator -= 1.f;
            EnqueueSpawnRequest(LayerState.LayerDefinition.AdditionalRewardScalar, FGameplayTagContainer(LayerState.LayerDefinition.ActivationTag));
        }
    }
}

void UEMRNightShiftSpawnSubsystem::PumpQueue()
{
    if (ActivePatientCount >= ActiveProfile.MaxConcurrentPatients)
    {
        return;
    }

    while (PendingSpawnRequests.Num() > 0 && ActivePatientCount < ActiveProfile.MaxConcurrentPatients)
    {
        FEMRNightShiftSpawnRequest Request;
        PendingSpawnRequests.HeapPop(Request);
        ++ActivePatientCount;
        SpawnRequestNativeDelegate.Broadcast(Request);
        OnSpawnRequestReady_BP.Broadcast(Request);
    }

    bImmediateRequestPending = false;
}

void UEMRNightShiftSpawnSubsystem::EnqueueSpawnRequest(float AdditionalRewardScalar, const FGameplayTagContainer& SourceTags)
{
    FEMRNightShiftSpawnRequest NewRequest;
    NewRequest.SequenceId = ++SpawnSequenceCounter;
    NewRequest.RequestTimestamp = ElapsedSeconds;
    NewRequest.RequestedDifficulty = ActiveProfile.DifficultyTier;
    NewRequest.RewardScalar = BuildRewardScalar(AdditionalRewardScalar);
    NewRequest.SourceTags = SourceTags;

    PendingSpawnRequests.HeapPush(NewRequest, [](const FEMRNightShiftSpawnRequest& A, const FEMRNightShiftSpawnRequest& B)
    {
        return A.SequenceId > B.SequenceId;
    });
}

void UEMRNightShiftSpawnSubsystem::EnqueueImmediateRequest(float AdditionalRewardScalar, const FGameplayTagContainer& SourceTags)
{
    EnqueueSpawnRequest(AdditionalRewardScalar, SourceTags);
    bImmediateRequestPending = true;
}

AEMRRunGameState* UEMRNightShiftSpawnSubsystem::GetRunGameState() const
{
    if (const UWorld* World = GetWorld())
    {
        return World->GetGameState<AEMRRunGameState>();
    }
    return nullptr;
}
