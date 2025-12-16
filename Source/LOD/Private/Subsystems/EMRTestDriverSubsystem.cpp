#include "Subsystems/EMRTestDriverSubsystem.h"

#include "Framework/EMRHubGameMode.h"
#include "Framework/EMRNightShiftGameMode.h"
#include "Framework/EMRNightShiftGameState.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"
#include "Subsystems/EMRRunRulesSubsystem.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "Data/EMRDifficultyTuningData.h"
#include "GAS/Attributes/EMRTeamAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

void UEMRTestDriverSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
}

bool UEMRTestDriverSubsystem::IsAutomationAllowed(const UWorld* World) const
{
#if UE_BUILD_SHIPPING
    return false;
#else
    return World != nullptr;
#endif
}

AEMRHubGameMode* UEMRTestDriverSubsystem::GetHubGameMode() const
{
    UWorld* World = GetWorld();
    if (!IsAutomationAllowed(World))
    {
        return nullptr;
    }

    return World->GetAuthGameMode<AEMRHubGameMode>();
}

AEMRNightShiftGameMode* UEMRTestDriverSubsystem::GetNightShiftGameMode() const
{
    UWorld* World = GetWorld();
    if (!IsAutomationAllowed(World))
    {
        return nullptr;
    }

    return World->GetAuthGameMode<AEMRNightShiftGameMode>();
}

AEMRNightShiftGameState* UEMRTestDriverSubsystem::GetRunGameState(const UWorld* World) const
{
    return World ? World->GetGameState<AEMRNightShiftGameState>() : nullptr;
}

UEMRNightShiftDefinition* UEMRTestDriverSubsystem::GetNightShiftDefinitionFromOffer(AEMRNightShiftGameState* GameState, int32 OfferIndex) const
{
    if (!GameState)
    {
        return nullptr;
    }

    const TArray<UEMRNightShiftDefinition*>& Offers = GameState->GetAvailableNextNightShifts();
    if (!Offers.IsValidIndex(OfferIndex))
    {
        return nullptr;
    }

    return Offers[OfferIndex];
}

void UEMRTestDriverSubsystem::EMR_Test_SelectNightShiftByIndex(int32 OfferIndex)
{
    UWorld* World = GetWorld();
    if (!IsAutomationAllowed(World))
    {
        return;
    }

    AEMRHubGameMode* HubGameMode = GetHubGameMode();
    AEMRNightShiftGameState* RunGS = GetRunGameState(World);
    if (!HubGameMode || !RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Automation] EMR_Test_SelectNightShiftByIndex aborted: missing HubGameMode or GameState"));
        return;
    }

    if (RunGS->IsNightShiftSelectionLocked())
    {
        UE_LOG(LogTemp, Warning, TEXT("[Automation] Selection locked; cannot start NightShift."));
        return;
    }

    UEMRNightShiftDefinition* Definition = GetNightShiftDefinitionFromOffer(RunGS, OfferIndex);
    if (!Definition)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Automation] Invalid NightShift offer index %d"), OfferIndex);
        return;
    }

    HubGameMode->StartNightShiftFromSelection(Definition);
    UE_LOG(LogTemp, Log, TEXT("[Automation] Requested NightShift start via offer %d (%s)"), OfferIndex, *Definition->GetName());
}

void UEMRTestDriverSubsystem::EMR_Test_FinishNightShift()
{
    AEMRNightShiftGameMode* NightShiftGameMode = GetNightShiftGameMode();
    if (!NightShiftGameMode)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Automation] EMR_Test_FinishNightShift aborted: NightShiftGameMode not available."));
        return;
    }

    NightShiftGameMode->NotifyNightShiftFinished();
    UE_LOG(LogTemp, Log, TEXT("[Automation] NightShift finish forced"));
}

void UEMRTestDriverSubsystem::EMR_Test_ForceReputationDrop(float ReputationDelta)
{
    UWorld* World = GetWorld();
    AEMRNightShiftGameState* RunGS = GetRunGameState(World);
    if (!IsAutomationAllowed(World) || !RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Automation] EMR_Test_ForceReputationDrop aborted: world or GameState unavailable."));
        return;
    }

    UAbilitySystemComponent* TeamASC = RunGS->GetAbilitySystemComponent();
    if (!TeamASC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Automation] Team ASC unavailable for reputation drop."));
        return;
    }

    const UEMRTeamAttributeSet* TeamAttributes = TeamASC->GetSet<UEMRTeamAttributeSet>();
    if (!TeamAttributes)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Automation] TeamAttributeSet missing; cannot modify reputation."));
        return;
    }

    const float NewValue = TeamAttributes->GetReputation() - ReputationDelta;
    TeamASC->ApplyModToAttributeUnsafe(TeamAttributes->GetReputationAttribute(), EGameplayModOp::Additive, -ReputationDelta);

    UE_LOG(LogTemp, Log, TEXT("[Automation] Reputation forced to %.2f (delta=%.2f)"), NewValue, ReputationDelta);
}

void UEMRTestDriverSubsystem::EMR_Test_LogRunState()
{
    UWorld* World = GetWorld();
    AEMRNightShiftGameState* RunGS = GetRunGameState(World);
    if (!IsAutomationAllowed(World) || !RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[Automation] EMR_Test_LogRunState aborted: GameState unavailable."));
        return;
    }

    const TCHAR* PhaseStr = *StaticEnum<EER_RunPhase>()->GetNameStringByValue(static_cast<int64>(RunGS->GetRunPhase()));
    UE_LOG(LogTemp, Log, TEXT("[Automation] RunPhase=%s Cycle=%d NightShift=%d Budget=%.2f Revenue=%.2f Rep=%.2f RemainingTime=%.2f"),
        PhaseStr,
        RunGS->GetCurrentCycleIndex(),
        RunGS->GetNightShiftIndexInCycle(),
        RunGS->GetBudget(),
        RunGS->GetTotalRevenue(),
        RunGS->GetReputation(),
        RunGS->GetRemainingTimeInNightShift());

    if (const UEMRRunProgressionSubsystem* Progression = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>() : nullptr)
    {
        Progression->LogAuthoritativeState(TEXT("Automation.LogRunState"), RunGS);
    }
}
