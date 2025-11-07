
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimInstance.h"
#include "EMRAnimInstance.generated.h"


class AEMRPlayerCharacter;
class UCharacterMovementComponent;

UCLASS()
class UEMRAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

protected:
	UFUNCTION(BlueprintPure, Category = "EMR|Animation|Movement")
	float GetGroundSpeed() const { return GroundSpeed; };

	UFUNCTION(BlueprintPure, Category = "EMR|Animation|Movement")
	float GetLeanAmount() const { return LeanAmount; };

	
private:
	void HandleMovementDirection(float DeltaSeconds);
	void HandleLeaning(float DeltaSeconds);
	void HandleAimOffset(float DeltaSeconds);
	
	void OnAimingTagAdded(const FGameplayTag AimingTag, int32 AimingTagCount);
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation|Movement")
	float MovementDirectionInterpSpeed = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation|Lean")
	float LeanInterpRate = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation|Lean")
	float MovementThreshold = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation|Lean", meta=(AllowPrivateAccess = "true"))
	float MaxYawRateForFullLean = 360.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation|Aim", meta=(AllowPrivateAccess = "true"))
	float AimOffsetInterpSpeed = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation|Aim", meta=(AllowPrivateAccess = "true"))
	float AimOffsetStrength = 20.f;
	
	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Essential Variables",  meta=(AllowPrivateAccess = "true"))
	TObjectPtr<ACharacter> OwnerCharacter = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Essential Variables",  meta=(AllowPrivateAccess = "true"))
	TObjectPtr<AEMRPlayerCharacter> OwnerPlayerPawn= nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Essential Variables", meta=(AllowPrivateAccess = "true"))
	TObjectPtr<UCharacterMovementComponent> CharacterMovement = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	float GroundSpeed = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	FVector CharacterVelocity;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	float MovementDirectionInDegrees;
	
	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	bool bMoving = false;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	bool bInAir = false;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	bool bAiming = false;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	bool bAnimateFullBody = true;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	float CurrentYaw = 0.f;
	
	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Movement", meta=(AllowPrivateAccess = "true"))
	float CurrentPitch = 0.f;
	
	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Lean", meta=(AllowPrivateAccess = "true"))
	float LeanAmount = 0.f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|Animation|Aim", meta=(AllowPrivateAccess = "true"))
	float AimOffsetYaw = 0.f;
	
	UPROPERTY(Transient, BlueprintReadOnly, Category = "EMR|6Animation|Aim", meta=(AllowPrivateAccess = "true"))
	float AimOffsetPitch = 0.f;

	float AimOffsetYawClamp = 180.f;
	float AimOffsetPitchClamp = 90.f;
	
	float PreviousYaw = 0.f;
};
