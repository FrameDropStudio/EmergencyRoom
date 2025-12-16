#include "Components/EMRAutomationDriverComponent.h"

#include "Characters/Player/EMRPlayerController.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GAS/EMRTags.h"
#include "Subsystems/EMRNavigationIntentSubsystem.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameplayMessageSubsystem.h"

UEMRAutomationDriverComponent::UEMRAutomationDriverComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.25f;
    SetComponentTickEnabled(false);
}

void UEMRAutomationDriverComponent::BeginPlay()
{
    Super::BeginPlay();

    CachedPlayerController = Cast<AEMRPlayerController>(GetOwner());
}

void UEMRAutomationDriverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopAutomation();
    Super::EndPlay(EndPlayReason);
}

void UEMRAutomationDriverComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!CanAutomate())
    {
        StopAutomation();
        return;
    }

    TickPhase(DeltaTime);
}

void UEMRAutomationDriverComponent::InitializeFromScenario(const UEMRAutomationScenario& Scenario, int32 InRunCountOverride)
{
    ActiveScenario = &Scenario;
    RunsToExecute = InRunCountOverride > 0 ? InRunCountOverride : Scenario.RunsToExecute;
    CurrentRunIndex = 0;

    SetComponentTickEnabled(true);
    StartNextRun();
}

void UEMRAutomationDriverComponent::StopAutomation()
{
    SetComponentTickEnabled(false);
    CurrentPhase = EEMRAutomationPhase::Idle;
}

bool UEMRAutomationDriverComponent::CanAutomate() const
{
    if (!GetOwner())
    {
        return false;
    }

    if (!GetOwner()->HasAuthority())
    {
        return false;
    }

    return CachedPlayerController.IsValid();
}

void UEMRAutomationDriverComponent::StartNextRun()
{
    if (!ActiveScenario)
    {
        StopAutomation();
        return;
    }

    if (CurrentRunIndex >= RunsToExecute)
    {
        StopAutomation();
        return;
    }

    RunStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    PhaseElapsed = 0.f;

    CurrentSnapshot = FEMRAutomationRunSnapshot();
    CurrentSnapshot.RunIndex = CurrentRunIndex;
    CurrentSnapshot.StartTime = RunStartTime;

    AdvancePhase(EEMRAutomationPhase::CallingPatient, TEXT("Starting new automation run"));
}

void UEMRAutomationDriverComponent::AdvancePhase(EEMRAutomationPhase NextPhase, const FString& Reason)
{
    CurrentPhase = NextPhase;
    PhaseElapsed = 0.f;

    FString PhaseLabel;
    switch (CurrentPhase)
    {
    case EEMRAutomationPhase::CallingPatient: PhaseLabel = TEXT("CallingPatient"); break;
    case EEMRAutomationPhase::Reception: PhaseLabel = TEXT("Reception"); break;
    case EEMRAutomationPhase::Exams: PhaseLabel = TEXT("Exams"); break;
    case EEMRAutomationPhase::Treatment: PhaseLabel = TEXT("Treatment"); break;
    case EEMRAutomationPhase::Exit: PhaseLabel = TEXT("Exit"); break;
    default: PhaseLabel = TEXT("Idle"); break;
    }

    CurrentSnapshot.Notes.Add(FString::Printf(TEXT("[%s] %s"), *PhaseLabel, *Reason));
}

void UEMRAutomationDriverComponent::TickPhase(float DeltaSeconds)
{
    PhaseElapsed += DeltaSeconds;

    // Each phase simply pushes the expected gameplay events and moves forward after a short delay to keep the loop simple.
    switch (CurrentPhase)
    {
    case EEMRAutomationPhase::CallingPatient:
    {
        TrySendGameplayEvent(EMRTags::Abilities::CallWaitingPatient, TEXT("CallWaitingPatient"));
        AdvancePhase(EEMRAutomationPhase::Reception, TEXT("Patient called"));
        break;
    }
    case EEMRAutomationPhase::Reception:
    {
        // Reception drives exam selection; we cannot guess the exact payload so we simply annotate the phase.
        AdvancePhase(EEMRAutomationPhase::Exams, TEXT("Reception interaction complete"));
        break;
    }
    case EEMRAutomationPhase::Exams:
    {
        for (const FEMRAutomationExamStep& Exam : ActiveScenario->ExamSteps)
        {
            TrySendGameplayEvent(Exam.ExamTag, TEXT("Exam step"));
        }
        AdvancePhase(EEMRAutomationPhase::Treatment, TEXT("Exam queue drained"));
        break;
    }
    case EEMRAutomationPhase::Treatment:
    {
        TrySendGameplayEvent(EMRTags::Abilities::Treatment::Root, TEXT("Treatment"));
        AdvancePhase(EEMRAutomationPhase::Exit, TEXT("Treatment processed"));
        break;
    }
    case EEMRAutomationPhase::Exit:
    {
        CurrentSnapshot.LastPhase = CurrentPhase;
        CurrentSnapshot.EndTime = GetWorld() ? GetWorld()->GetTimeSeconds() : CurrentSnapshot.StartTime;

        OnRunCompleted.Broadcast(CurrentSnapshot);
        ++CurrentRunIndex;

        if (ActiveScenario && PhaseElapsed >= ActiveScenario->DelayBetweenRuns)
        {
            StartNextRun();
        }
        break;
    }
    case EEMRAutomationPhase::Idle:
    default:
        break;
    }
}

void UEMRAutomationDriverComponent::TrySendGameplayEvent(const FGameplayTag& EventTag, const FString& DebugLabel)
{
    if (!EventTag.IsValid())
    {
        return;
    }

    if (!CachedPlayerController.IsValid())
    {
        return;
    }

    FGameplayEventData Payload;
    Payload.EventTag = EventTag;

    CachedPlayerController->SendGameplayEvent(EventTag, Payload);
    UE_LOG(LogTemp, Log, TEXT("[AutomationDriver] %s sent event %s"), *GetName(), *EventTag.ToString());
}

