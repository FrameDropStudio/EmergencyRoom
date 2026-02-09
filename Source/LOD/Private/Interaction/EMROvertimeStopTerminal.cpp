
#include "Interaction/EMROvertimeStopTerminal.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
    constexpr float CoverRotationToleranceDegrees = 0.1f;
}


AEMROvertimeStopTerminal::AEMROvertimeStopTerminal()
{
    bReplicates = true;
    PrimaryActorTick.bCanEverTick = true;
    SetActorTickEnabled(false);

    TerminalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TerminalMesh"));
    SetRootComponent(TerminalMesh);
    TerminalMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TerminalMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    TerminalMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    TerminalMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

    CoverMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoverMesh"));
    CoverMesh->SetupAttachment(TerminalMesh);
    CoverMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
    InteractableComponent->SetDisplayName(FText::FromString(TEXT("Stop Overtime")));
}


void AEMROvertimeStopTerminal::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ThisClass, bInteractionEnabled);
}


void AEMROvertimeStopTerminal::BeginPlay()
{
    Super::BeginPlay();

    ApplyInteractionEnabledState(IsNightShiftInOvertime());

    if (UWorld* World = GetWorld())
    {
        if (AEMRNightShiftGameState* NightShiftGameState = World->GetGameState<AEMRNightShiftGameState>())
        {
            if (!OvertimeStartedHandle.IsValid())
            {
                OvertimeStartedHandle = NightShiftGameState->OnNightShiftOvertimeStarted().AddUObject(this, &ThisClass::HandleNightShiftOvertimeStarted);
            }
        }
    }
}


void AEMROvertimeStopTerminal::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (OvertimeStartedHandle.IsValid())
    {
        if (UWorld* World = GetWorld())
        {
            if (AEMRNightShiftGameState* NightShiftGameState = World->GetGameState<AEMRNightShiftGameState>())
            {
                NightShiftGameState->OnNightShiftOvertimeStarted().Remove(OvertimeStartedHandle);
            }
        }
        OvertimeStartedHandle.Reset();
    }

    Super::EndPlay(EndPlayReason);
}


void AEMROvertimeStopTerminal::ApplyInteractionEnabledState(bool bEnable)
{
    bInteractionEnabled = bEnable;

    if (InteractableComponent)
    {
        const FGameplayTag EventTag = bInteractionEnabled ? EMRTags::Machine::OvertimeStopTerminal : FGameplayTag();
        InteractableComponent->SetInteractionEventTag(EventTag);
        InteractableComponent->SetEnabled(bInteractionEnabled);
    }

    ApplyCoverRotation(bInteractionEnabled);
}


bool AEMROvertimeStopTerminal::IsNightShiftInOvertime() const
{
    if (const UWorld* World = GetWorld())
    {
        if (const AEMRNightShiftGameState* RunGS = World->GetGameState<AEMRNightShiftGameState>())
        {
            return RunGS->IsInNightShiftOvertime();
        }
    }

    return false;
}


void AEMROvertimeStopTerminal::HandleNightShiftOvertimeStarted()
{
    ApplyInteractionEnabledState(true);
}


void AEMROvertimeStopTerminal::OnRep_InteractionEnabled()
{
    ApplyInteractionEnabledState(bInteractionEnabled);
}


void AEMROvertimeStopTerminal::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bIsCoverAnimating)
    {
        UpdateCoverRotation(DeltaSeconds);
    }
}


void AEMROvertimeStopTerminal::ApplyCoverRotation(bool bOpen)
{
    if (!CoverMesh)
    {
        return;
    }

    const FRotator TargetCoverRotation = bOpen ? CoverOpenRotation : CoverClosedRotation;
    TargetCoverRotationQuat = TargetCoverRotation.Quaternion();

    const FQuat CurrentCoverRotationQuat = CoverMesh->GetRelativeTransform().GetRotation();
    const float AngleDeltaRadians = CurrentCoverRotationQuat.AngularDistance(TargetCoverRotationQuat);
    if (CoverInterpSpeed <= 0.0f || AngleDeltaRadians <= FMath::DegreesToRadians(CoverRotationToleranceDegrees))
    {
        CoverMesh->SetRelativeRotation(TargetCoverRotationQuat, false, nullptr, ETeleportType::None);
        bIsCoverAnimating = false;
        UpdateTickEnabled();
        return;
    }

    bIsCoverAnimating = true;
    UpdateTickEnabled();
}


void AEMROvertimeStopTerminal::UpdateCoverRotation(float DeltaSeconds)
{
    if (!CoverMesh)
    {
        bIsCoverAnimating = false;
        UpdateTickEnabled();
        return;
    }

    const FQuat CurrentRotationQuat = CoverMesh->GetRelativeTransform().GetRotation();
    const float InterpAlpha = FMath::Clamp(DeltaSeconds * CoverInterpSpeed, 0.0f, 1.0f);
    const FQuat NewRotationQuat = FQuat::Slerp(CurrentRotationQuat, TargetCoverRotationQuat, InterpAlpha).GetNormalized();
    CoverMesh->SetRelativeRotation(NewRotationQuat, false, nullptr, ETeleportType::None);

    const float AngleDeltaRadians = NewRotationQuat.AngularDistance(TargetCoverRotationQuat);
    if (AngleDeltaRadians <= FMath::DegreesToRadians(CoverRotationToleranceDegrees))
    {
        CoverMesh->SetRelativeRotation(TargetCoverRotationQuat, false, nullptr, ETeleportType::None);
        bIsCoverAnimating = false;
        UpdateTickEnabled();
    }
}


void AEMROvertimeStopTerminal::UpdateTickEnabled()
{
    SetActorTickEnabled(bIsCoverAnimating);
}
FGameplayEventData AEMROvertimeStopTerminal::GetInteractionEventData_Implementation(AActor* InterActor) const
{
    if (InteractableComponent)
    {
        FGameplayEventData EventData = InteractableComponent->BuildInteractionEventData(InterActor);
        if (!bInteractionEnabled)
        {
            EventData.EventTag = FGameplayTag();
        }
        return EventData;
    }

    return FGameplayEventData();
}

FText AEMROvertimeStopTerminal::GetInteractableDisplayName_Implementation() const
{
        return InteractableComponent ? InteractableComponent->GetDisplayName() : FText::FromString(GetName());
}

bool AEMROvertimeStopTerminal::IsInteractableEnabled_Implementation() const
{
        return bInteractionEnabled && (InteractableComponent ? InteractableComponent->IsEnabled() : true);
}


