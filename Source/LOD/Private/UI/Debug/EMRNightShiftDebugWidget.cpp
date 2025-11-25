#include "UI/Debug/EMRNightShiftDebugWidget.h"

#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRRunGameState.h"
#include "Subsystems/EMRNightShiftSpawnSubsystem.h"
#include "Subsystems/EMRPatientPoolSubsystem.h"
#include "Blueprint/WidgetTree.h"

UEMRNightShiftDebugWidget::UEMRNightShiftDebugWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
}

void UEMRNightShiftDebugWidget::NativeConstruct()
{
    Super::NativeConstruct();
    RefreshAccumulator = 0.f;
    EnsureWidgetHierarchy();
    RefreshDebugInfo();
}

void UEMRNightShiftDebugWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    RefreshAccumulator += InDeltaTime;
    if (RefreshAccumulator >= RefreshInterval)
    {
        RefreshAccumulator = 0.f;
        RefreshDebugInfo();
    }
}

void UEMRNightShiftDebugWidget::RefreshDebugInfo()
{
    TStringBuilder<2048> Builder;

    const UWorld* World = GetWorld();
    const AEMRRunGameState* RunGameState = World ? World->GetGameState<AEMRRunGameState>() : nullptr;
    const UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World ? World->GetSubsystem<UEMRNightShiftSpawnSubsystem>() : nullptr;
    const UEMRPatientPoolSubsystem* PoolSubsystem = World ? World->GetSubsystem<UEMRPatientPoolSubsystem>() : nullptr;

    AppendNightShiftSection(Builder, RunGameState);
    Builder.Append(TEXT("\n"));
    AppendSpawnSubsystemSection(Builder, RunGameState, SpawnSubsystem);
    Builder.Append(TEXT("\n"));
    AppendPatientPoolSection(Builder, RunGameState, PoolSubsystem);

    if (DebugTextBlock)
    {
        DebugTextBlock->SetText(FText::FromString(Builder.ToString()));
    }
}

void UEMRNightShiftDebugWidget::EnsureWidgetHierarchy()
{
    if (!WidgetTree)
    {
        return;
    }

    if (!DebugTextBlock)
    {
        DebugTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
        DebugTextBlock->SetAutoWrapText(true);
    }

    if (!ScrollBoxContainer)
    {
        ScrollBoxContainer = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
        ScrollBoxContainer->SetConsumeMouseWheel(EConsumeMouseWheel::WhenScrollingPossible);
        ScrollBoxContainer->AddChild(DebugTextBlock);
    }

    if (!WidgetTree->RootWidget)
    {
        WidgetTree->RootWidget = ScrollBoxContainer;
    }
}

void UEMRNightShiftDebugWidget::AppendNightShiftSection(FStringBuilderBase& Builder, const AEMRRunGameState* RunGameState) const
{
    Builder.Append(TEXT("=== NightShift ===\n"));

    if (!RunGameState)
    {
        Builder.Append(TEXT("No RunGameState available.\n"));
        return;
    }

    Builder.Appendf(TEXT("RunPhase: %d | RemainingTime: %.2fs\n"), static_cast<int32>(RunGameState->GetRunPhase()), RunGameState->GetRemainingTimeInNightShift());

    if (const UEMRNightShiftDefinition* Definition = RunGameState->GetCurrentNightShiftDefinition())
    {
        Builder.Appendf(TEXT("Definition: %s (%s)\n"), *Definition->GetName(), *Definition->GetEffectiveNightShiftId().ToString());
        Builder.Appendf(TEXT("Difficulty: %s | Revenue: %s | ExpectedDuration: %.0fs\n"),
            *StaticEnum<EEMRNightShiftDifficultyTier>()->GetValueAsString(Definition->DifficultyTier),
            *StaticEnum<EEMRNightShiftRevenuePotential>()->GetValueAsString(Definition->RevenuePotential),
            Definition->ExpectedDurationSeconds);
        Builder.Appendf(TEXT("RewardScalar: %.2f | Tags: %s\n"), Definition->SpawnProfile.NightShiftRewardScalar, *Definition->NightShiftTags.ToStringSimple());
        Builder.Appendf(TEXT("HospitalLevel: %s | ReceptionLayout: %s\n"), *Definition->HospitalLevel.ToString(), *Definition->ReceptionLayoutTag.ToString());
    }
    else
    {
        Builder.Append(TEXT("No active NightShift definition.\n"));
    }
}

void UEMRNightShiftDebugWidget::AppendSpawnSubsystemSection(FStringBuilderBase& Builder, const AEMRRunGameState* RunGameState, const UEMRNightShiftSpawnSubsystem* SpawnSubsystem) const
{
    Builder.Append(TEXT("=== Spawn Subsystem ===\n"));

    FEMRNightShiftSpawnDebugInfo DebugInfo;
    bool bHasInfo = false;

    if (RunGameState && RunGameState->HasReplicatedSpawnDebugInfo())
    {
        DebugInfo = RunGameState->GetReplicatedSpawnDebugInfo();
        bHasInfo = true;
    }
    else if (SpawnSubsystem)
    {
        DebugInfo = SpawnSubsystem->GetDebugInfo();
        bHasInfo = true;
    }

    if (!bHasInfo)
    {
        Builder.Append(TEXT("No debug info available.\n"));
        return;
    }

    Builder.Appendf(TEXT("Spawning: %s | Active: %d / %d | Pending: %d | SeqCounter: %d\n"),
        DebugInfo.bSpawningEnabled ? TEXT("ON") : TEXT("OFF"),
        DebugInfo.ActivePatientCount,
        DebugInfo.ActiveProfile.MaxConcurrentPatients,
        DebugInfo.PendingRequestCount,
        DebugInfo.SpawnSequenceCounter);

    Builder.Appendf(TEXT("Elapsed: %.2fs | BaseAcc: %.2f | Players: %d | Immediate: %s\n"),
        DebugInfo.ElapsedSeconds,
        DebugInfo.BaseAccumulator,
        DebugInfo.CachedPlayerCount,
        DebugInfo.bImmediateRequestPending ? TEXT("Yes") : TEXT("No"));

    Builder.Appendf(TEXT("BaseRateCurve: %s | PlayerMultCurve: %s | BaseReward: %.2f | NightShiftReward: %.2f\n"),
        *DebugInfo.ActiveProfile.SpawnRateCurve.ToString(),
        *DebugInfo.ActiveProfile.PlayerCountMultiplierCurve.ToString(),
        DebugInfo.ActiveProfile.BaseRewardScalar,
        DebugInfo.ActiveProfile.NightShiftRewardScalar);

    if (DebugInfo.ActiveProfile.SpawnModifiers.Num() > 0)
    {
        Builder.Append(TEXT("Modifiers:\n"));
        for (const FEMRNightShiftSpawnModifierDebug& ModifierDebug : DebugInfo.Modifiers)
        {
            Builder.Appendf(TEXT(" - %s | Enabled=%s | Curve=%s | Acc=%.2f | Reward+%.2f\n"),
                *ModifierDebug.ModifierDefinition.ModifierTag.ToString(),
                ModifierDebug.bEnabled ? TEXT("Yes") : TEXT("No"),
                *ModifierDebug.ModifierDefinition.SpawnRateCurve.ToString(),
                ModifierDebug.Accumulator,
                ModifierDebug.ModifierDefinition.AdditionalRewardScalar);
        }
    }
    else
    {
        Builder.Append(TEXT("Modifiers: none\n"));
    }

    if (DebugInfo.PendingRequests.Num() > 0)
    {
        Builder.Append(TEXT("Pending Requests (heap order):\n"));
        for (const FEMRNightShiftSpawnRequest& Request : DebugInfo.PendingRequests)
        {
            Builder.Appendf(TEXT(" - Seq=%d | Time=%.2f | Difficulty=%s | Reward=%.2f | Tags=%s\n"),
                Request.SequenceId,
                Request.RequestTimestamp,
                *StaticEnum<EEMRNightShiftDifficultyTier>()->GetValueAsString(Request.RequestedDifficulty),
                Request.RewardScalar,
                *Request.SourceTags.ToStringSimple());
        }
    }
    else
    {
        Builder.Append(TEXT("Pending Requests: none\n"));
    }
}

void UEMRNightShiftDebugWidget::AppendPatientPoolSection(FStringBuilderBase& Builder, const AEMRRunGameState* RunGameState, const UEMRPatientPoolSubsystem* PoolSubsystem) const
{
    Builder.Append(TEXT("=== Patient Pool ===\n"));

    FEMRPatientPoolDebugInfo DebugInfo;
    bool bHasInfo = false;

    if (RunGameState && RunGameState->HasReplicatedPatientPoolDebugInfo())
    {
        DebugInfo = RunGameState->GetReplicatedPatientPoolDebugInfo();
        bHasInfo = true;
    }
    else if (PoolSubsystem)
    {
        DebugInfo = PoolSubsystem->GetDebugInfo();
        bHasInfo = true;
    }

    if (!bHasInfo)
    {
        Builder.Append(TEXT("No debug info available.\n"));
        return;
    }

    Builder.Appendf(TEXT("TargetSize: %d | Inactive: %d | ActiveTracked: %d\n"), DebugInfo.TargetPoolSize, DebugInfo.InactivePatients, DebugInfo.ActiveTrackedPatients);
    Builder.Appendf(TEXT("CachedPatientData: %d | PatientClass: %s\n"), DebugInfo.CachedPatientData, *DebugInfo.PatientClassName);
    Builder.Appendf(TEXT("NightShift: %s | SpawnPrefTable: %s\n"), *DebugInfo.CurrentNightShiftName, *DebugInfo.SpawnPreferencesTableName);
}
