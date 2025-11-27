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

    /** Build the event payload consumed by the interact ability. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
    FGameplayEventData BuildInteractionEventData(AActor* InteractingActor, const FGameplayTag& OverrideEventTag = FGameplayTag()) const;

	
protected:
    /** Gameplay event sent to the interacting ability. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Interaction")
    FGameplayTag InteractionEventTag;
	
};
