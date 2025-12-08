#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbilityTypes.h"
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

    /** Toggle custom depth highlight on this actor's primitive components. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
    void ApplyHighlight();

    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
    void ClearHighlight();

    /** Build the event payload consumed by the interact ability. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
    FGameplayEventData BuildInteractionEventData(AActor* InteractingActor, const FGameplayTag& OverrideEventTag = FGameplayTag()) const;

    UFUNCTION(BlueprintPure, Category = "EMR|Interaction")
    FText GetDisplayName() const { return DisplayName; }

    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
    void SetDisplayName(const FText& InDisplayName) { DisplayName = InDisplayName; }

    UFUNCTION(BlueprintPure, Category = "EMR|Interaction")
    FLinearColor GetHighlightColor() const { return HighlightColor; }

	UFUNCTION(BlueprintPure, Category = "EMR|Interaction")
	int32 GetCustomDepthStencilValue() const { return CustomDepthStencilValue; }

    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
    void SetHighlightColor(const FLinearColor& InHighlightColor) { HighlightColor = InHighlightColor; }

    UFUNCTION(BlueprintPure, Category = "EMR|Interaction")
    bool IsEnabled() const { return bIsEnabled; }

    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
    void SetEnabled(bool bInEnabled) { bIsEnabled = bInEnabled; }

    /** Fired when the hover state changes due to highlighting. */
    UPROPERTY(BlueprintAssignable, Category = "EMR|Interaction")
    FOnInteractableHoverChanged OnInteractableHoverChanged;


protected:
    /** Gameplay event sent to the interacting ability. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
    FGameplayTag InteractionEventTag;

    /** Name shown to players when targeting this interactable. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
    FText DisplayName;

    /** Outline color associated with this interactable. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
    FLinearColor HighlightColor = FLinearColor::White;

    /** Whether this interactable should be selectable. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
    bool bIsEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
	int32 CustomDepthStencilValue = 1;
};
