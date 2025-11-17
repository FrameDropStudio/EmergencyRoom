#pragma once

#include "CoreMinimal.h"
#include "GAS/Abilities/EMRGameplayAbility.h"
#include "EMRGameplayAbility_PlaceItemBox.generated.h"

class AEMRItemBox;

UCLASS()
class UEMRGameplayAbility_PlaceItemBox : public UEMRGameplayAbility
{
        GENERATED_BODY()

public:
        UEMRGameplayAbility_PlaceItemBox();

        virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                        const FGameplayAbilityActorInfo* ActorInfo,
                                        const FGameplayTagContainer* SourceTags = nullptr,
                                        const FGameplayTagContainer* TargetTags = nullptr,
                                        FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
        virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                     const FGameplayAbilityActorInfo* ActorInfo,
                                     const FGameplayAbilityActivationInfo ActivationInfo,
                                     const FGameplayEventData* TriggerEventData) override;

private:
        bool TryGetCarriedItemBox(const FGameplayAbilityActorInfo* ActorInfo, AEMRItemBox*& OutItemBox) const;
        bool TryBuildPlacementTransform(ACharacter& Character, const AEMRItemBox& ItemBox, FTransform& OutTransform) const;
        bool ValidatePlacementHit(const ACharacter& Character, const FHitResult& HitResult, FTransform& OutTransform) const;
        bool HasClearanceForPlacement(const UWorld& World, const FTransform& DesiredTransform, const AEMRItemBox& ItemBox, const AActor* ActorToIgnore) const;
        void NotifyPlacementFailure(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo) const;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|ItemBox")
        float MaxPlacementDistance = 600.f;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|ItemBox")
        float MaxSurfaceAngleDegrees = 35.f;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|ItemBox")
        float PlacementTraceLength = 1200.f;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|ItemBox")
        FVector MinimumHalfExtent = FVector(40.f);
};
