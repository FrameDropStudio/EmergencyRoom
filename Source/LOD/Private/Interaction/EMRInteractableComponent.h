#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "EMRInteractableComponent.generated.h"

class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractableHoverChanged, bool, bNowHighlighted);

/**
 * Lightweight component to expose interaction metadata and optional highlighting.
 */
UCLASS(ClassGroup = (EMR), Blueprintable, BlueprintType, meta = (BlueprintSpawnableComponent))
class LOD_API UEMRInteractableComponent : public UActorComponent
{
        GENERATED_BODY()

public:
        UEMRInteractableComponent();

        virtual void BeginPlay() override;

        UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
        void SetInteractionEventTag(const FGameplayTag& InTag);

        /** Build the event payload consumed by the interact ability. */
        UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
        FGameplayEventData BuildInteractionEventData(AActor* InteractingActor, const FGameplayTag& OverrideEventTag = FGameplayTag()) const;

        /** Optional highlight toggle (custom depth on VisualComponent). */
        UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
        void SetHighlighted(const bool bInHighlighted);

        UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
        bool IsHighlighted() const { return bHighlighted; }

        UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
        void SetVisualComponent(UPrimitiveComponent* InComponent);

        UPROPERTY(BlueprintAssignable, Category = "EMR|Interaction")
        FOnInteractableHoverChanged OnHoverChanged;

protected:
        /** Component used for highlighting (falls back to root primitive if unset). */
        UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
        TObjectPtr<UPrimitiveComponent> VisualComponent;

        /** Gameplay event sent to the interacting ability. */
        UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
        FGameplayTag InteractionEventTag;

private:
        bool bHighlighted = false;
};
