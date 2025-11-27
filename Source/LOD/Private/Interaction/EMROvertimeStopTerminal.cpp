#include "Interaction/EMROvertimeStopTerminal.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Framework/EMRRunGameState.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

using ThisClass = AEMROvertimeStopTerminal;

AEMROvertimeStopTerminal::AEMROvertimeStopTerminal()
{
    bReplicates = true;

    TerminalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TerminalMesh"));
    RootComponent = TerminalMesh;

    InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
    InteractableComponent->SetInteractionEventTag(FGameplayTag());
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

    if (HasAuthority())
    {
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().SetTimer(OvertimePollHandle, this, &ThisClass::UpdateInteractableState, 0.5f, true);
        }
    }
}

void AEMROvertimeStopTerminal::UpdateInteractableState()
{
    const bool bIsOvertime = IsNightShiftInOvertime();
    ApplyInteractionEnabledState(bIsOvertime);
}

void AEMROvertimeStopTerminal::ApplyInteractionEnabledState(bool bEnable)
{
    bInteractionEnabled = bEnable;

    if (InteractableComponent)
    {
        const FGameplayTag EventTag = bInteractionEnabled ? EMRTags::Abilities::StopNightShift : FGameplayTag();
        InteractableComponent->SetInteractionEventTag(EventTag);
        InteractableComponent->SetHighlighted(false);
    }

    if (TerminalMesh)
    {
        TerminalMesh->SetCollisionEnabled(bInteractionEnabled ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        TerminalMesh->SetHiddenInGame(!bInteractionEnabled);
    }
}

bool AEMROvertimeStopTerminal::IsNightShiftInOvertime() const
{
    if (const UWorld* World = GetWorld())
    {
        if (const AEMRRunGameState* RunGS = World->GetGameState<AEMRRunGameState>())
        {
            return RunGS->IsInNightShiftOvertime();
        }
    }

    return false;
}

void AEMROvertimeStopTerminal::OnRep_InteractionEnabled()
{
    ApplyInteractionEnabledState(bInteractionEnabled);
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

void AEMROvertimeStopTerminal::OnInteractionFocused_Implementation(AActor* InterActor)
{
    if (InteractableComponent && bInteractionEnabled)
    {
        InteractableComponent->SetHighlighted(true);
    }
}

void AEMROvertimeStopTerminal::OnInteractionFocusLost_Implementation(AActor* InterActor)
{
    if (InteractableComponent)
    {
        InteractableComponent->SetHighlighted(false);
    }
}
