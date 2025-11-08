
#include "Animation/EMRAnimInstance.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Character/EMRBaseCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KismetAnimationLibrary.h"
#include "EMRGameplayTagsDeprecated.h"
#include "Kismet/KismetMathLibrary.h"
#include "Player/EMRPlayerCharacter.h"


void UEMRAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	OwnerCharacter = Cast<AEMRBaseCharacter>(TryGetPawnOwner());
	if (OwnerCharacter)
	{
		CharacterMovement = OwnerCharacter->GetCharacterMovement();

		OwnerPlayerPawn = Cast<AEMRPlayerCharacter>(OwnerCharacter);
		
		UAbilitySystemComponent* OwnerASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerCharacter);
		if (OwnerASC)
		{
			OwnerASC->RegisterGameplayTagEvent(MobaStatusTags::Status_Aiming, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &UEMRAnimInstance::OnAimingTagAdded);
		}
	}
	
}



	
void UEMRAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (CharacterMovement)
	{
		CharacterVelocity = CharacterMovement->Velocity;
		GroundSpeed = CharacterVelocity.Size2D();
		bMoving = (GroundSpeed != 0);
		bAnimateFullBody = (GroundSpeed != 0) || (bAiming);
		bInAir = (CharacterMovement->IsFalling());
	}
	if (OwnerCharacter)
	{
		HandleLeaning(DeltaSeconds);
		HandleAimOffset(DeltaSeconds);
		HandleMovementDirection(DeltaSeconds);
	}
}




void UEMRAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
}




void UEMRAnimInstance::HandleMovementDirection(float DeltaSeconds)
{
	const float RawDirection = UKismetAnimationLibrary::CalculateDirection(CharacterVelocity, FRotator(0.f, CurrentYaw, 0.f));
	const FRotator InterpFrom = FRotator(0.f, MovementDirectionInDegrees, 0.f);
	const FRotator InterpTo = FRotator(0.f, RawDirection, 0.f);
	MovementDirectionInDegrees = FMath::RInterpTo(InterpFrom, InterpTo, DeltaSeconds, MovementDirectionInterpSpeed).Yaw;
}




void UEMRAnimInstance::HandleLeaning(float DeltaSeconds)
{
	CurrentYaw = OwnerCharacter->GetActorRotation().Yaw;
	const float DeltaYaw = FMath::FindDeltaAngleDegrees(CurrentYaw, PreviousYaw);
	const float YawRate = (DeltaYaw / DeltaSeconds);
	PreviousYaw = CurrentYaw;

	float LeanTarget = 0.f;
	LeanTarget = FMath::Clamp(YawRate / MaxYawRateForFullLean, -1.f, 1.f);
	LeanAmount = FMath::FInterpTo(LeanAmount, LeanTarget, DeltaSeconds, LeanInterpRate);
}




void UEMRAnimInstance::HandleAimOffset(float DeltaSeconds)
{
	const FRotator CameraRotation = OwnerCharacter->GetBaseAimRotation();
	const FRotator CharacterRotation = OwnerCharacter->GetActorRotation();
	const FRotator AimDeltaRotation = UKismetMathLibrary::NormalizedDeltaRotator(CameraRotation, CharacterRotation);

	const float TargetAimYaw = -FMath::Clamp(AimDeltaRotation.Yaw * AimOffsetStrength, -AimOffsetYawClamp, AimOffsetYawClamp);
	const float TargetAimPitch = FMath::Clamp(AimDeltaRotation.Pitch * AimOffsetStrength, -AimOffsetPitchClamp, AimOffsetPitchClamp);

	AimOffsetYaw = FMath::FInterpTo(AimOffsetYaw, TargetAimYaw, DeltaSeconds, AimOffsetInterpSpeed);
	AimOffsetPitch = FMath::FInterpTo(AimOffsetPitch, TargetAimPitch, DeltaSeconds, AimOffsetInterpSpeed);
}




void UEMRAnimInstance::OnAimingTagAdded(const FGameplayTag AimingTag, int32 AimingTagCount)
{
	bAiming = AimingTagCount > 0;
}
