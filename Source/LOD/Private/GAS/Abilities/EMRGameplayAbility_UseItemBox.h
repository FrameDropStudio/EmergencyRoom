// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "EMRGameplayAbility.h"
#include "EMRGameplayAbility_UseItemBox.generated.h"

class AEMRClinicItemActor;
/**
 * 
 */
UCLASS()
class LOD_API UEMRGameplayAbility_UseItemBox : public UEMRGameplayAbility
{
	GENERATED_BODY()

public:
	UEMRGameplayAbility_UseItemBox();
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
	bool TryGetCarriedClinicItem(const FGameplayAbilityActorInfo* ActorInfo, AEMRClinicItemActor*& OutClinicItem) const;
	bool TryBuildPlacementTransform(ACharacter& Character, const AEMRClinicItemActor& ClinicItem, FTransform& OutTransform) const;
	bool ValidatePlacementHit(const ACharacter& Character, const FHitResult& HitResult, FTransform& OutTransform) const;
	bool HasClearanceForPlacement(const UWorld& World, const FTransform& DesiredTransform, const AEMRClinicItemActor& ClinicItem, const FVector& HalfExtent, const AActor* ActorToIgnore) const;
	FVector GetClinicItemHalfExtent(const AEMRClinicItemActor& ClinicItem) const;


	UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
	float MaxPlacementDistance = 10000.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
	float MaxSurfaceAngleDegrees = 60.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
	float PlacementTraceLength = 10000.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
	FVector MinimumHalfExtent = FVector(20.f);

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
	float PlacementClearancePadding = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ClinicItem")
	float DebugDrawDuration = 3.f;
};
