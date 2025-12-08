// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "UObject/Interface.h"
#include "EMRInteractableInterface.generated.h"

// This class does not need to be modified.
UINTERFACE()
class UEMRInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class LOD_API IEMRInteractableInterface
{
        GENERATED_BODY()

        // Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
        UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Interaction")
        FGameplayEventData GetInteractionEventData(AActor* InterActor) const;

        /**
         * User-facing display name for UI prompts.
         */
        UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Interaction")
        FText GetInteractableDisplayName() const;

        /**
         * Whether the interactable can currently be interacted with (for client-side filtering/highlighting).
         */
        UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Interaction")
        bool IsInteractableEnabled() const;

        /**
         * Optional highlight color to use when focused.
         */
        UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Interaction")
        FLinearColor GetInteractableHighlightColor() const;

};
