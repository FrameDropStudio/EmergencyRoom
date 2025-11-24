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
    GenerateModifierRequests(DeltaTime);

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

    ModifierStates.Reset();
    for (const FEMRNightShiftSpawnModifier& Modifier : Definition->SpawnProfile.SpawnModifiers)
    {
        FSpawnModifierState& ModifierState = ModifierStates.AddDefaulted_GetRef();
        ModifierState.ModifierDefinition = Modifier;
        ModifierState.SpawnCurve = Modifier.SpawnRateCurve.LoadSynchronous();
        ModifierState.bEnabled = Modifier.bEnabledByDefault;
        ModifierState.Accumulator = 0.f;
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
    ModifierStates.Reset();
    PendingSpawnRequests.Reset();
}


void UEMRNightShiftSpawnSubsystem::SetSpawnModifierEnabled(FGameplayTag ModifierTag, bool bEnabled)
{
    for (FSpawnModifierState& ModifierState : ModifierStates)
    {
        if (ModifierState.ModifierDefinition.ModifierTag == ModifierTag)
        {
            ModifierState.bEnabled = bEnabled;
            ModifierState.Accumulator = 0.f;
            break;
        }
    }
}


void UEMRNightShiftSpawnSubsystem::NotifyActivePatientReleased()
{
    ActivePatientCount = FMath::Max(0, ActivePatientCount - 1);
}


void UEMRNightShiftSpawnSubsystem::RequestImmediateSpawn(float AdditionalRewardScalar, const FGameplayTagContainer& SourceTags)
{
	if (!bSpawningEnabled)
	{
		return;
	}

	EnqueueImmediateRequest(AdditionalRewardScalar, SourceTags);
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
            EnqueueSpawnRequest(ModifierState.ModifierDefinition.AdditionalRewardScalar, FGameplayTagContainer(ModifierState.ModifierDefinition.ModifierTag));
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
    NewRequest.RequestedDifficulty = ActiveDefinition.IsValid() ? ActiveDefinition->DifficultyTier : EEMRNightShiftDifficultyTier::Standard;
    NewRequest.RewardScalar = BuildRewardScalar(AdditionalRewardScalar);
    NewRequest.SourceTags = SourceTags;

	PendingSpawnRequests.HeapPush(NewRequest);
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
