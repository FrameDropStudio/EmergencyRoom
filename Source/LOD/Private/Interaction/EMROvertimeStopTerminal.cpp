
#include "Interaction/EMROvertimeStopTerminal.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Framework/EMRRunGameState.h"
#include "GAS/EMRTags.h"
#include "Framework/EMRRunGameState.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Net/UnrealNetwork.h"


AEMROvertimeStopTerminal::AEMROvertimeStopTerminal()
{
    bReplicates = true;

    TerminalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TerminalMesh"));
    SetRootComponent(TerminalMesh);

    InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
}


void AEMROvertimeStopTerminal::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ThisClass, bInteractionEnabled);
}


void AEMROvertimeStopTerminal::BeginPlay()
{
    Super::BeginPlay();

    if (UWorld* World = GetWorld())
    {
        if (AEMRRunGameState* RunGS = World->GetGameState<AEMRRunGameState>())
        {
            OvertimeChangedHandle = RunGS->OnNightShiftOvertimeChanged().AddUObject(this, &ThisClass::HandleOvertimeStateChanged);
            HandleOvertimeStateChanged(RunGS->IsInNightShiftOvertime());
        }
    }
}


void AEMROvertimeStopTerminal::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        if (AEMRRunGameState* RunGS = World->GetGameState<AEMRRunGameState>())
        {
            RunGS->OnNightShiftOvertimeChanged().Remove(OvertimeChangedHandle);
        }
    }

    Super::EndPlay(EndPlayReason);
}


void AEMROvertimeStopTerminal::UpdateInteractableState()
{
    HandleOvertimeStateChanged(IsNightShiftInOvertime());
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


void AEMROvertimeStopTerminal::HandleOvertimeStateChanged(bool bIsOvertime)
{
    ApplyInteractionEnabledState(bIsOvertime);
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
