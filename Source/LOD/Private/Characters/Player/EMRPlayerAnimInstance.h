// 

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "EMRPlayerAnimInstance.generated.h"

class UCharacterMovementComponent;
class AEMRPlayerCharacter;
/**
 * 
 */
UCLASS()
class LOD_API UEMRPlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UEMRPlayerAnimInstance();

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float GroundSpeed;
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool IsMoving;
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool IsFalling;
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool IsSeated;
	
        UPROPERTY(BlueprintReadOnly, Category = "Character")
        AEMRPlayerCharacter* PlayerCharacter;

        UPROPERTY(BlueprintReadOnly, Category = "Character")
        UCharacterMovementComponent* CharacterMovementComponent;

        UPROPERTY(BlueprintReadOnly, Category = "Character")
        FVector LookTargetLocation;
};
