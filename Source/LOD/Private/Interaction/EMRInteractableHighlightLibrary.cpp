#include "Interaction/EMRInteractableHighlightLibrary.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

void UEMRInteractableHighlightLibrary::ApplyHighlight(AActor* ActorToHighlight, int32 CustomDepthStencilValue)
{
        if (!ActorToHighlight)
        {
                return;
        }

        TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(ActorToHighlight);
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

void UEMRInteractableHighlightLibrary::ClearHighlight(AActor* ActorToClear)
{
        if (!ActorToClear)
        {
                return;
        }

        TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(ActorToClear);
        for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
        {
                if (!PrimitiveComponent)
                {
                        continue;
                }

                PrimitiveComponent->SetRenderCustomDepth(false);
        }
}
