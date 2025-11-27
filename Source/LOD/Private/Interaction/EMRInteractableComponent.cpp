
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
	
}


void UEMRInteractableComponent::SetInteractionEventTag(const FGameplayTag& InTag)
{
	InteractionEventTag = InTag;
}


FGameplayEventData UEMRInteractableComponent::BuildInteractionEventData(AActor* InteractingActor, const FGameplayTag& OverrideEventTag) const
{
    FGameplayEventData Data;
    Data.EventTag = InteractionEventTag;
    Data.Instigator = InteractingActor;
    Data.Target = GetOwner();
    return Data;
}



