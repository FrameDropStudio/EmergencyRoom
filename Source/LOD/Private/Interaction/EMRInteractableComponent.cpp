#include "Interaction/EMRInteractableComponent.h"

#include "Interfaces/EMRInteractableInterface.h"
#include "EMRTags.h"
#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"

UEMRInteractableComponent::UEMRInteractableComponent()
{
        PrimaryComponentTick.bCanEverTick = false;
        SetIsReplicatedByDefault(false);
        InteractionEventTag = EMRTags::Abilities::Player::Interact;
}

void UEMRInteractableComponent::BeginPlay()
{
        Super::BeginPlay();

        if (!VisualComponent)
        {
                VisualComponent = Cast<UPrimitiveComponent>(GetOwner() ? GetOwner()->GetRootComponent() : nullptr);
        }
}

void UEMRInteractableComponent::SetInteractionEventTag(const FGameplayTag& InTag)
{
        InteractionEventTag = InTag;
}

FGameplayEventData UEMRInteractableComponent::BuildInteractionEventData(AActor* InteractingActor, const FGameplayTag& OverrideEventTag) const
{
        FGameplayEventData Data;
        Data.EventTag = OverrideEventTag.IsValid() ? OverrideEventTag : InteractionEventTag;
        Data.Instigator = InteractingActor;
        Data.Target = GetOwner();
        Data.OptionalObject = GetOwner();
        return Data;
}

void UEMRInteractableComponent::SetHighlighted(const bool bInHighlighted)
{
        bHighlighted = bInHighlighted;

        if (VisualComponent)
        {
                VisualComponent->SetRenderCustomDepth(bHighlighted);
        }

        if (AActor* OwnerActor = GetOwner())
        {
                if (OwnerActor->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
                {
                        if (bHighlighted)
                        {
                                IEMRInteractableInterface::Execute_OnInteractionFocused(OwnerActor, nullptr);
                        }
                        else
                        {
                                IEMRInteractableInterface::Execute_OnInteractionFocusLost(OwnerActor, nullptr);
                        }
                }
        }

        OnHoverChanged.Broadcast(bHighlighted);
}

void UEMRInteractableComponent::SetVisualComponent(UPrimitiveComponent* InComponent)
{
        VisualComponent = InComponent;
}
