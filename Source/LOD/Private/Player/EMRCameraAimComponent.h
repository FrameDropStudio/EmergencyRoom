
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "EMRCameraAimComponent.generated.h"


class UCameraComponent;
class UEMRAbilitySystemComponent;
class AEMRPlayerCharacter;
class UEMRCameraAimingProfile;


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LOD_API UEMRCameraAimComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEMRCameraAimComponent();
	void MoveCameraToTargetLocation(float DeltaTime);
	bool IsCameraTransitionFinished();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	void FindAimingProfileBasedOnChildGameplayTag();

private:
	void OnAimingTagChanged(const FGameplayTag AimingTag, const int32 AimingTagCount);
	
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Camera|Aim", meta = (Categories = "Ability.Aiming"))
	TMap<FGameplayTag, TObjectPtr<UEMRCameraAimingProfile>> CameraAimProfileMap;

	
	UPROPERTY(Transient)
	TObjectPtr<AEMRPlayerCharacter> OwnerCharacter = nullptr;
	
	UPROPERTY(Transient)
	TObjectPtr<UEMRAbilitySystemComponent> OwnerASC = nullptr;

	UPROPERTY(Transient)
	TWeakObjectPtr<UCameraComponent> OwnerCamera;

	UPROPERTY(Transient)
	TObjectPtr<UEMRCameraAimingProfile> CameraAimingProfile = nullptr;
	
	FVector CameraDefaultRelativeLocation = FVector::ZeroVector;
	FVector CachedCameraRelativeLocation = FVector::ZeroVector;
	FVector CameraTargetRelativeLocation = FVector::ZeroVector;
	FVector NewCameraRelativeLocation = FVector::ZeroVector;
	
	float LerpAlpha = 0.f;
	float AimTransitionSpeed = 0.f;
	
	bool bAiming = false;
	FGameplayTag LastAimingTag;
};
