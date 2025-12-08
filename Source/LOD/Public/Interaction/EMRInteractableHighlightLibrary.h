#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "EMRInteractableHighlightLibrary.generated.h"

/** Utility functions to toggle custom depth highlighting on interactable actors. */
UCLASS()
class LOD_API UEMRInteractableHighlightLibrary : public UBlueprintFunctionLibrary
{
        GENERATED_BODY()

public:
        UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
        static void ApplyHighlight(AActor* ActorToHighlight, int32 CustomDepthStencilValue = 252);

        UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
        static void ClearHighlight(AActor* ActorToClear);
};
