// 

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "EMRPatientAnimInstance.generated.h"

class UCharacterMovementComponent;
class AEMRPatient;
/**
 * 
 */
UCLASS()
class LOD_API UEMRPatientAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	
	UEMRPatientAnimInstance();

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float GroundSpeed;
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool IsMoving;
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool IsFalling;
	
	UPROPERTY(BlueprintReadOnly, Category = "Character")
	AEMRPatient* PatientCharacter;

	UPROPERTY(BlueprintReadOnly, Category = "Character")
	UCharacterMovementComponent* CharacterMovementComponent;
};
