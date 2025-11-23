#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "EMRNightShiftDefinition.generated.h"

class UWorld;

/**
 * Qualitative revenue potential for a NightShift.
 * This is used for UI and balancing, not as exact numeric values.
 */
UENUM(BlueprintType)
enum class EEMRRevenuePotential : uint8
{
    Low         UMETA(DisplayName = "Low"),
    Medium      UMETA(DisplayName = "Medium"),
    High        UMETA(DisplayName = "High"),
    VeryHigh    UMETA(DisplayName = "Very High")
};


/**
 * Data asset describing a single NightShift/contract offered by AI Boss.
 * A NightShift is basically: "One night in a specific hospital with a specific context".
 */
UCLASS(BlueprintType)
class LOD_API UEMRNightShiftDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
	/** Optional helper to get a stable identifier for this asset (can be used in save systems or logging). */
	UFUNCTION(BlueprintCallable, Category = "NightShift")
	FName GetEffectiveNightShiftId() const;

	
    /** Optional internal id if we don't use direct name. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift")
    FName NightShiftId;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift")
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift", meta=(MultiLine="true"))
    FText Description;

	
    // Hospital map to load for this NightShift.     
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift")
    TSoftObjectPtr<UWorld> HospitalLevel;

    // Qualitative danger rating for this NightShift. 1 = very calm, 5 = extremely chaotic.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift", meta=(ClampMin="1", ClampMax="5", UIMin="1", UIMax="5"))
    int32 DangerRating = 3;

	
    /**
     * Qualitative revenue potential.
     * This does NOT directly define quotas, it only helps choose NightShifts and tune spawn logic.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift")
    EEMRRevenuePotential RevenuePotential = EEMRRevenuePotential::Medium;

	
    /**
     * Optional tags to characterize this NightShift.
     * Example: NightShift.MatchFootball, NightShift.Strike, NightShift.Epidemic, NightShift.NightShift, etc.
     * These can drive patient composition, events, music, etc.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift", meta = (Categories = "EMR.GameMode.NightShift"))
    FGameplayTagContainer NightShiftTags;

	
    /**
     * Approximate duration of the NightShift in seconds (for UI and planning).
     * The actual gameplay timer can still be driven by GameMode/GameState.
     */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NightShift")
    float ExpectedDurationSeconds = 600.f;
};
