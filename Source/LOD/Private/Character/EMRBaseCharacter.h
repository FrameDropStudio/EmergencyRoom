
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "GameFramework/Character.h"
#include "GAS/Abilities/EMRGameplayTypes.h"
#include "GAS/Attributes/EMRPatientAttributeSet.h"
#include "Interfaces/EMRRenderActorTargetInterface.h"
#include "EMRBaseCharacter.generated.h"

class UAIPerceptionStimuliSourceComponent;
class UWidgetComponent;
class UEMROverheadResourceBarWidget;
class UEMRPatientAttributeSet;
class UEMRAbilitySystemComponent;
class UAbilitySystemComponent;

UCLASS(Abstract)
class AEMRBaseCharacter : public ACharacter, public IAbilitySystemInterface, public IGenericTeamAgentInterface, public IEMRRenderActorTargetInterface
{
	GENERATED_BODY()

public:
	AEMRBaseCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	void InitializeAbilitySystemComponent_Server();
	void InitializeAbilitySystemComponent_Client();
	bool IsLocallyControlledByPlayer() const;


protected:
	virtual void BeginPlay() override;
	
	TObjectPtr<UAnimInstance> GetAvatarAnimInstance();
	void RefreshAnimInstanceCache();

	void UpgradeAbilityWithInputID(const EAbilityInputID AbilityInputID);

private:
	
	UPROPERTY(VisibleDefaultsOnly, Category = "Essential Variables")
	TWeakObjectPtr<UAnimInstance> CachedAvatarAnimInstance;

	FTransform MeshRelativeTransform;
	
	
	/**********************************************************************/
	/*                           GAMEPLAY ABILITY                         */
	/**********************************************************************/

	
public:
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

protected:

	
private:
	void BindToGASChangeDelegate();
	void CancelAllAbilities();

	void OnMaxHealthUpdated(const FOnAttributeChangeData& HealthData);
	void OnMaxManaUpdated(const FOnAttributeChangeData& ManaData);
	void OnMoveSpeedUpdated(const FOnAttributeChangeData& MoveSpeedData);
	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Gameplay Ability System")
	TObjectPtr<UEMRAbilitySystemComponent> AbilitySystemComponent = nullptr;

	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Gameplay Ability System")
	TObjectPtr<UEMRPatientAttributeSet> AttributeSet = nullptr;

	
	/**********************************************************************/
	/*                           User Interface                         */
	/**********************************************************************/

public:
	virtual FVector GetCaptureLocalPosition() const override;
	virtual FRotator GetCaptureLocalRotation() const override;

private:
	void ConfigureOverheadWidget();
	void UpdateOverheadResourceBarVisibility();
	void SetOverheadResourceBarWidgetEnabled(const bool bIsEnabled);


	UPROPERTY(EditDefaultsOnly, Category = "EMR|Capture")
	FVector HeroPortraitCaptureLocalPosition = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Capture")
	FRotator HeroPortraitCaptureLocalRotation = FRotator::ZeroRotator;

	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|UI|Combat")
	TObjectPtr<UWidgetComponent> OverheadWidgetComponent;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|Combat")
	float OverheadVisibilityUpdateFrequency = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|Combat")
	float OverheadVisibilityMaxRange = 5000.f;
	
	FTimerHandle OverheadVisibilityTimerHandle;


	
	/**********************************************************************/
	/*                               STUN                                 */
	/**********************************************************************/

protected:
	virtual void OnStun();
	virtual void OnRecoverFromStun();
	
	bool IsStun() { return bStun; }
	
private:
	void StunTagUpdated(const FGameplayTag Tag, const int32 StunTagCount);
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation|Stun")
	TObjectPtr<UAnimMontage> StunMontage;

	bool bStun = false;

	
	/**********************************************************************/
	/*                           DEATH & RESPAWN                          */
	/**********************************************************************/

protected:
	virtual void OnDead();
	virtual void OnRespawn();

	bool IsDead() { return bDead; }

private:
	void DeathTagUpdated(const FGameplayTag Tag, const int32 DeadTagCount);
	void StartDeathSequence();
	void StartRespawnSequence();
	void PlayDeathAnimation();
	void OnDeathMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);
	void SetRagdollEnabled(const bool bIsEnabled);

	bool bDead = false;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Animation|Death")
	TObjectPtr<UAnimMontage> DeathMontage;


	/**********************************************************************/
	/*                              TEAM                                  */
	/**********************************************************************/

public:
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
protected:
	UFUNCTION()
	virtual void OnRep_TeamID();
	
private:
	UPROPERTY(ReplicatedUsing = OnRep_TeamID, VisibleAnywhere, Category = "EMR|Team")
	FGenericTeamId TeamID;




	
	/**********************************************************************/
	/*                                AI                                  */
	/**********************************************************************/

public:

protected:

private:
	void SetAIPerceptionStimuliSourceEnabled(const bool bIsEnabled);
	
	UPROPERTY()
	TObjectPtr<UAIPerceptionStimuliSourceComponent> PerceptionStimuliSourceComp;
};
