
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "GameFramework/Character.h"
#include "GAS/Abilities/EMRGameplayTypes.h"
#include "GAS/Attributes/EMRPatientAttributeSet.h"
#include "EMRBaseCharacter.generated.h"

class UAIPerceptionStimuliSourceComponent;
class UWidgetComponent;
class UEMROverheadResourceBarWidget;
class UEMRPatientAttributeSet;
class UEMRAbilitySystemComponent;
class UAbilitySystemComponent;

UCLASS()
class AEMRBaseCharacter : public ACharacter, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	AEMRBaseCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	bool IsLocallyControlledByPlayer() const;


protected:
	virtual void BeginPlay() override;
	
	TObjectPtr<UAnimInstance> GetAvatarAnimInstance();
	void RefreshAnimInstanceCache();


private:
	UPROPERTY(VisibleDefaultsOnly, Category = "Essential Variables")
	TWeakObjectPtr<UAnimInstance> CachedAvatarAnimInstance;

	FTransform MeshRelativeTransform;
};
