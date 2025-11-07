
#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetActor.h"
#include "EMRTargetActor_PickGroundTarget.generated.h"


UCLASS()
class AEMRTargetActor_PickGroundTarget : public AGameplayAbilityTargetActor
{
	GENERATED_BODY()

public:
	AEMRTargetActor_PickGroundTarget();
	
	virtual void Tick(float DeltaSeconds) override;
	virtual void ConfirmTargetingAndContinue() override;
	
	void SetTargetingAreaRadius(const float NewRadius);
	void SetShouldDrawDebug(const bool InbDrawDebug) { bDrawDebug = InbDrawDebug; }
	void SetTargetingMaxRange(const float InMaxRange) { TargetingMaxRange = InMaxRange; }
	void SetShouldTargetFriendly(const bool InbTargetFriendly) { bTargetFriendly = InbTargetFriendly; }
	void SetShouldTargetHostile(const bool InbTargetHostile) { bTargetHostile = InbTargetHostile; }
	
private:
	FVector GetTargetPoint() const;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Visual")
	TObjectPtr<UDecalComponent> DecalComponent;
	
	UPROPERTY(VisibleAnywhere, Category = "EMR|Targeting")
	float TargetingAreaRadius = 300.f;
	
	UPROPERTY(VisibleAnywhere, Category = "EMR|Targeting")
	float TargetingMaxRange = 2000.f;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Targeting")
	bool bTargetHostile = true;
	
	UPROPERTY(VisibleAnywhere, Category = "EMR|Targeting")
	bool bTargetFriendly = false;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Targeting")
	bool bDrawDebug = false;
};
