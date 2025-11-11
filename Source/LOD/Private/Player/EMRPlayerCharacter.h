
#pragma once

#include "CoreMinimal.h"
#include "Character/EMRBaseCharacter.h"

#include "EMRPlayerCharacter.generated.h"

class UEMRPlayerSystemGenerics;
class UEMRInventoryComponent;
class UMobaAttributeSet_Hero;
class UEMRCameraAimComponent;
struct FInputActionValue;
struct FGameplayAbilityInputBinds;
enum class EAbilityInputID : uint8;

class UEMRPatientAttributeSet;
class UEMRAbilitySystemComponent;
class UInputMappingContext;
class UCameraComponent;
class USpringArmComponent;
class UInputAction;

UCLASS()
class AEMRPlayerCharacter : public AEMRBaseCharacter
{
	GENERATED_BODY()

public:
	AEMRPlayerCharacter();
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const override;

protected:

	
private:
	UPROPERTY(VisibleAnywhere, Category = "EMR|Essential Variables")
	TWeakObjectPtr<APlayerController> CachedPlayerController;
	
	
	
	/**********************************************************************/
	/*                             Camera                                 */
	/**********************************************************************/

protected:
	
private:
	void InitializeCameraRig();

	

	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|View")
	TObjectPtr<USpringArmComponent> CameraBoom = nullptr;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|View")
	TObjectPtr<UCameraComponent> Camera = nullptr;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|View")
	TObjectPtr<UEMRCameraAimComponent> CameraAimComponent = nullptr;


	
	/**********************************************************************/
	/*                             Inputs                                 */
	/**********************************************************************/

public:
	
protected:
	
private:
	void AddGameplayMappingContext() const;
	void HandleLookInput(const FInputActionValue& InputActionValue);
	void HandleMoveInput(const FInputActionValue& InputActionValue);
	
	void UpgradeAbilityLeaderDownInput(const FInputActionValue& InputActionValue);
	void UpgradeAbilityLeaderUpInput(const FInputActionValue& InputActionValue);

	void HandleUseInventoryItem(const FInputActionValue& InputActionValue);

	void HandleAbilityInput(EAbilityInputID AbilityInputID);
	void SetInputEnabled(const bool bIsEnabled);
	
	bool bUpgradeAbilityLeaderDown = false;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputMappingContext> GameplayInputMappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> JumpInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> LookInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> MoveInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> UseInventoryItemInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> UpgradeAbilityLeaderInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Gameplay Abilities")
	TMap<EAbilityInputID, TObjectPtr<const UInputAction>> GameplayAbilityInputActions;

	

	/**********************************************************************/
	/*                           GAMEPLAY ABILITY                         */
	/**********************************************************************/
public:
	void GrantStartupAbilities();
	void GrantStartupEffects();
	
private:

	
	UFUNCTION(Server, Reliable)
	void Server_SendGameplayEvent(FGameplayTag EventTag);
	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Gameplay Ability System")
	TObjectPtr<UMobaAttributeSet_Hero> HeroAttributeSet = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Gameplay Ability System")
	TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Gameplay Ability System")
	TArray<TSubclassOf<UGameplayAbility>> PassiveAbilities;


	
	/**********************************************************************/
	/*                                 STUN                               */
	/**********************************************************************/

protected:
	virtual void OnStun() override;
	virtual void OnRecoverFromStun() override;
	
	

	

	/**********************************************************************/
	/*                             DEATH & RESPAWN                        */
	/**********************************************************************/

public:

protected:
	virtual void OnDead() override;
	virtual void OnRespawn() override;


	/**********************************************************************/
	/*                                UI                                  */
	/**********************************************************************/

private:
	UPROPERTY()
	TObjectPtr<UEMRInventoryComponent> PlayerInventoryComponent;
};

