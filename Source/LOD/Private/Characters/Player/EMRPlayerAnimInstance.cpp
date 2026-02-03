// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRPlayerAnimInstance.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"



UEMRPlayerAnimInstance::UEMRPlayerAnimInstance()
{
    IsMoving = false;
    GroundSpeed = 0.f;
    LookTargetLocation = FVector::ZeroVector;
    ActiveSeatedAnimation = nullptr;
}




void UEMRPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	PlayerCharacter = Cast<AEMRPlayerCharacter>(TryGetPawnOwner());
	if (PlayerCharacter)
	{
		CharacterMovementComponent = PlayerCharacter->GetCharacterMovement();
	}
}

void UEMRPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (CharacterMovementComponent)
	{
		FVector Velocity = CharacterMovementComponent->Velocity;
		GroundSpeed = UKismetMathLibrary::VSizeXY(Velocity);
		if (GroundSpeed > 0)
		{
			IsMoving = true;
		}
		else
		{
			IsMoving = false;
		}
		
		IsFalling = CharacterMovementComponent->IsFalling();
	}
	
    if (PlayerCharacter)
    {
        IsSeated = PlayerCharacter->IsSeated();
        SeatedAnimationTag = PlayerCharacter->GetSeatedAnimationTag();
        LookTargetLocation = IsSeated ? PlayerCharacter->GetLookTargetLocation() : FVector::ZeroVector;
        bLookingAtWatch = PlayerCharacter->IsLookingAtWatch();
    }
    else
    {
        LookTargetLocation = FVector::ZeroVector;
        bLookingAtWatch = false;
    }

    if (IsSeated)
    {
        if (const TObjectPtr<UAnimSequenceBase>* FoundSequence = SeatedAnimationMap.Find(SeatedAnimationTag))
        {
            ActiveSeatedAnimation = *FoundSequence;
        }
        else
        {
            ActiveSeatedAnimation = DefaultSeatedAnimation;
        }
    }
    else
    {
        ActiveSeatedAnimation = nullptr;
    }
}
