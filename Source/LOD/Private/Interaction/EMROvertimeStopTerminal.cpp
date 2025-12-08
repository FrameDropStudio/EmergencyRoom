
#include "Interaction/EMROvertimeStopTerminal.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Net/UnrealNetwork.h"


AEMROvertimeStopTerminal::AEMROvertimeStopTerminal()
{
    bReplicates = true;

    TerminalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TerminalMesh"));
    SetRootComponent(TerminalMesh);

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
            NightShiftGameState->OnNightShiftOvertimeStarted().AddUObject(this, &ThisClass::HandleNightShiftOvertimeStarted);
        }
    }
}


void AEMROvertimeStopTerminal::ApplyInteractionEnabledState(bool bEnable)
{
    bInteractionEnabled = bEnable;

    if (InteractableComponent)
    {
        const FGameplayTag EventTag = bInteractionEnabled ? EMRTags::Abilities::StopNightShift : FGameplayTag();
        InteractableComponent->SetInteractionEventTag(EventTag);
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

FLinearColor AEMROvertimeStopTerminal::GetInteractableHighlightColor_Implementation() const
{
        return InteractableComponent ? InteractableComponent->GetHighlightColor() : FLinearColor::White;
}


