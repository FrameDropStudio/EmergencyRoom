#pragma once

#include "CoreMinimal.h"
#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_PlaceItem.generated.h"

class AEMRItemBox;
class AEMRShopItemActor;
class UPrimitiveComponent;

UCLASS()
class UEMRGameplayAbility_PlaceItem : public UEMRGameplayAbility
{
        GENERATED_BODY()

public:
    UEMRGameplayAbility_PlaceItem();
    virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;



private:
    bool TryGetCarriedItem(const FGameplayAbilityActorInfo* ActorInfo, AEMRShopItemActor*& OutItem) const;
	bool TryGetCarriedItemBox(const FGameplayAbilityActorInfo* ActorInfo, AEMRItemBox*& OutItemBox) const;
    bool TryBuildPlacementTransform(ACharacter& Character, const AEMRShopItemActor& Item, FTransform& OutTransform) const;
    bool ValidatePlacementHit(const ACharacter& Character, const FHitResult& HitResult, FTransform& OutTransform) const;
    bool HasClearanceForPlacement(
            const UWorld& World,
            const FTransform& DesiredTransform,
            const AEMRShopItemActor& ClinicItem,
            const FVector& HalfExtent,
            const AActor* ActorToIgnore,
            const AActor* SurfaceActorToIgnore,
            const UPrimitiveComponent* SurfaceComponentToIgnore) const;
    FVector GetClinicItemHalfExtent(const AEMRShopItemActor& ClinicItem) const;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    float MaxPlacementDistance = 5000.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    float MaxSurfaceAngleDegrees = 60.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    float PlacementTraceLength = 4000.f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    FVector MinimumHalfExtent = FVector(20.f);

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
    float PlacementClearancePadding = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
	float DebugDrawDuration = 5.f;
};
