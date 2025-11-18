#pragma once

#include "CoreMinimal.h"
#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_PlaceClinicItem.generated.h"

class AEMRItemBox;
class AEMRClinicItemActor;

UCLASS()
class UEMRGameplayAbility_PlaceClinicItem : public UEMRGameplayAbility
{
        GENERATED_BODY()

public:
    UEMRGameplayAbility_PlaceClinicItem();

    virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
        virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
    bool TryGetCarriedClinicItem(const FGameplayAbilityActorInfo* ActorInfo, AEMRClinicItemActor*& OutClinicItem) const;
	bool TryGetCarriedItemBox(const FGameplayAbilityActorInfo* ActorInfo, AEMRItemBox*& OutItemBox) const;
    bool TryBuildPlacementTransform(ACharacter& Character, const AEMRClinicItemActor& ClinicItem, FTransform& OutTransform) const;
    bool ValidatePlacementHit(const ACharacter& Character, const FHitResult& HitResult, FTransform& OutTransform) const;
    bool HasClearanceForPlacement(const UWorld& World, const FTransform& DesiredTransform, const AEMRClinicItemActor& ClinicItem, const FVector& HalfExtent, const AActor* ActorToIgnore) const;
    FVector GetClinicItemHalfExtent(const AEMRClinicItemActor& ClinicItem) const;
    void NotifyPlacementFailure(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo) const;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    float MaxPlacementDistance = 600.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    float MaxSurfaceAngleDegrees = 35.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    float PlacementTraceLength = 1200.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    FVector MinimumHalfExtent = FVector(20.f);

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    float PlacementClearancePadding = 5.f;

	
};
