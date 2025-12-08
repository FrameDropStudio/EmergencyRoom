#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GAS/EMRGASConfig.h"

#include "EMRPlayerCharacter.generated.h"

class UGameplayAbility;
class UAbilitySystemComponent;
class UEMRPlayerSystemGenerics;
class UEMRInventoryComponent;
class UEMRTeamAttributeSet;
class UEMRCameraAimComponent;
struct FInputActionValue;
struct FGameplayAbilityInputBinds;

class UEMRPatientAttributeSet;
class UEMRAbilitySystemComponent;
class UInputMappingContext;
class UCameraComponent;
class USpringArmComponent;
class UInputAction;
class AEMRItemBox;
class UEMRInteractableDetectionComponent;
class UEMRInteractableNameWidget;
class UMaterialParameterCollection;
class UMaterialParameterCollectionInstance;

UCLASS()
class AEMRPlayerCharacter : public ACharacter
{
        GENERATED_BODY()

public:
        AEMRPlayerCharacter();
        virtual void PawnClientRestart() override;
        virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
        virtual void OnRep_PlayerState() override;
        virtual void BeginPlay() override;

	UAbilitySystemComponent* GetAbilitySystemComponent() const;


private:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Essential Variables")
    TWeakObjectPtr<APlayerController> CachedPlayerController;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
    TObjectPtr<UEMRInteractableDetectionComponent> InteractableDetectionComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Interaction|UI")
    TSubclassOf<UEMRInteractableNameWidget> InteractableNameWidgetClass = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Interaction|Highlight")
    TObjectPtr<UMaterialParameterCollection> InteractableHighlightMPC = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Interaction|Highlight")
    FName InteractableHighlightColorParameterName = TEXT("OutlineColor");

    UPROPERTY(Transient)
    TObjectPtr<UMaterialParameterCollectionInstance> InteractableHighlightMPCInstance = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UEMRInteractableNameWidget> InteractableNameWidgetInstance = nullptr;

    UFUNCTION()
    void HandleInteractableTargetChanged(AActor* NewTarget);

    void UpdateInteractableOutlineColor(const FLinearColor& HighlightColor);

    TWeakObjectPtr<AActor> PreviousInteractableTarget;
	
	
	
	/**********************************************************************/
	/*                             Camera                                 */
	/**********************************************************************/
	
private:
	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|View")
	TObjectPtr<USpringArmComponent> CameraBoom = nullptr;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|View")
	TObjectPtr<UCameraComponent> Camera = nullptr;

	UPROPERTY(EditAnywhere, Category="Camera", meta=(ClampMin="0.1", ClampMax="5.0", UIMin="0.1", UIMax="5.0"))
	float LookSensitivity = 1.0f;
	
	/**********************************************************************/
	/*                             Inputs                                 */
	/**********************************************************************/

	
private:
	void AddGameplayMappingContext() const;
    void HandleLookInput(const FInputActionValue& InputActionValue);
    void HandleMoveInput(const FInputActionValue& InputActionValue);
    void HandleAbilityInput(EAbilityInputID AbilityInputID);
   //void LogGrantedAbilities() const;
    void SetInputEnabled(const bool bIsEnabled);

	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputMappingContext> GameplayInputMappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> JumpInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> LookInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TObjectPtr<UInputAction> MoveInputAction = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
    TMap<EAbilityInputID, TObjectPtr<const UInputAction>> GameplayAbilityInputActions;

	

	/**********************************************************************/
	/*                           GAMEPLAY ABILITY                         */
	/**********************************************************************/
	
public:
	void GrantStartupAbilities();

private:
	UPROPERTY()
	mutable TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;
	
    void InvalidateAbilitySystemCache();

	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	TArray<TSubclassOf<UGameplayAbility>> PassiveAbilities;
};
