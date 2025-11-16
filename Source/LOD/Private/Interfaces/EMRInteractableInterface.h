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

        /** Optional hook called when a pawn starts looking at the interactable. */
        UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Interaction")
        void OnInteractionFocused(AActor* InterActor);

        /** Optional hook called when a pawn stops looking at the interactable. */
        UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Interaction")
        void OnInteractionFocusLost(AActor* InterActor);
};
