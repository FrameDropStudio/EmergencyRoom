
#include "Interaction/EMRInteractableComponent.h"

#include "Interfaces/EMRInteractableInterface.h"
#include "GAS/EMRTags.h"
#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"

UEMRInteractableComponent::UEMRInteractableComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(false);
    InteractionEventTag = EMRTags::Abilities::Interact;
}

void UEMRInteractableComponent::BeginPlay()
{
    Super::BeginPlay();

    if (DisplayName.IsEmpty() && GetOwner())
    {
            DisplayName = FText::FromString(GetOwner()->GetName());
    }
}


void UEMRInteractableComponent::SetInteractionEventTag(const FGameplayTag& InTag)
{
        InteractionEventTag = InTag;
}


void UEMRInteractableComponent::ApplyHighlight(int32 CustomDepthStencilValue)
{
    if (AActor* Owner = GetOwner())
    {
        TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(Owner);
        for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
        {
            if (!PrimitiveComponent)
            {
                continue;
            }

            PrimitiveComponent->SetRenderCustomDepth(true);
            PrimitiveComponent->SetCustomDepthStencilValue(CustomDepthStencilValue);
        }
    }

    OnInteractableHoverChanged.Broadcast(true);
}


void UEMRInteractableComponent::ClearHighlight()
{
    if (AActor* Owner = GetOwner())
    {
        TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(Owner);
        for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
        {
            if (!PrimitiveComponent)
            {
                continue;
            }

            PrimitiveComponent->SetRenderCustomDepth(false);
        }
    }

    OnInteractableHoverChanged.Broadcast(false);
}


FGameplayEventData UEMRInteractableComponent::BuildInteractionEventData(AActor* InteractingActor, const FGameplayTag& OverrideEventTag) const
{
    FGameplayEventData Data;
    Data.EventTag = InteractionEventTag;
    Data.Instigator = InteractingActor;
    Data.Target = GetOwner();
    return Data;
}



