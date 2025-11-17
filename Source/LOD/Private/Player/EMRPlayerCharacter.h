
#pragma once

#include "CoreMinimal.h"
#include "Character/EMRBaseCharacter.h"

#include "EMRPlayerCharacter.generated.h"

class UEMRPlayerSystemGenerics;
class UEMRInventoryComponent;
class UEMRTeamAttributeSet;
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
class AEMRItemBox;

UCLASS()
class AEMRPlayerCharacter : public AEMRBaseCharacter
{
        GENERATED_BODY()

public:
	AEMRPlayerCharacter();
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const;

	virtual void OnRep_PlayerState() override;
private:
	UPROPERTY(VisibleAnywhere, Category = "EMR|Essential Variables")
	TWeakObjectPtr<APlayerController> CachedPlayerController;
	
	
	
	/**********************************************************************/
	/*                             Camera                                 */
	/**********************************************************************/
	
private:
	void InitializeCameraRig();
	
	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|View")
	TObjectPtr<USpringArmComponent> CameraBoom = nullptr;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|View")
	TObjectPtr<UCameraComponent> Camera = nullptr;
	
	
	/**********************************************************************/
	/*                             Inputs                                 */
	/**********************************************************************/

	
private:
	void AddGameplayMappingContext() const;
        void HandleLookInput(const FInputActionValue& InputActionValue);
        void HandleMoveInput(const FInputActionValue& InputActionValue);
        void HandlePlaceItemBoxInput(const FInputActionValue& InputActionValue);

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
        TObjectPtr<UInputAction> PlaceItemBoxInputAction = nullptr;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|Gameplay Abilities")
        TMap<EAbilityInputID, TObjectPtr<const UInputAction>> GameplayAbilityInputActions;

	

	/**********************************************************************/
	/*                           GAMEPLAY ABILITY                         */
	/**********************************************************************/
public:
	void GrantStartupAbilities();

	
private:
	mutable TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;
	
        void InvalidateAbilitySystemCache();

        AEMRItemBox* GetCarriedItemBox() const;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Gameplay Ability System")
	TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Gameplay Ability System")
	TArray<TSubclassOf<UGameplayAbility>> PassiveAbilities;
};

