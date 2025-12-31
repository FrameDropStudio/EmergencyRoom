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
class UStaticMeshComponent;
struct FTimerHandle;
class AActor;


USTRUCT(BlueprintType)
struct FPlayerInfos
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadWrite, Category = "Player Infos")
	FText PlayerName = FText::GetEmpty();

	UPROPERTY(BlueprintReadWrite, Category = "Player Infos")
	bool bIsPlayerReady = false;
	
	UPROPERTY(BlueprintReadWrite, Category = "Player Infos")
	TObjectPtr<APlayerController> PlayerController = nullptr;
	
	UPROPERTY(BlueprintReadWrite, Category = "Player Infos")
	TObjectPtr<APlayerState> PlayerState = nullptr;
};


UCLASS()
class AEMRPlayerCharacter : public ACharacter
{
        GENERATED_BODY()

public:
    AEMRPlayerCharacter();
    virtual void PawnClientRestart() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void OnRep_PlayerState() override;
    virtual void BeginPlay() override;

	UAbilitySystemComponent* GetAbilitySystemComponent() const;
	
	UFUNCTION(BlueprintCallable)
	FPlayerInfos GetPlayerInfos() const;

	UFUNCTION(BlueprintCallable, Category = "EMR|Movement")
	void SetIsSeated(bool bInIsSeated);

	UFUNCTION(BlueprintPure, Category = "EMR|Movement")
	bool IsSeated() const { return bIsSeated; }
	
	UFUNCTION(Server, Reliable)
	void Server_UpdatePlayerInfo(const FPlayerInfos& InPlayerInfos);

	UFUNCTION(BlueprintCallable, Category = "EMR|Widget")
	void UpdatePlayerInfo(const FPlayerInfos& InPlayerInfos);

	UFUNCTION(BlueprintImplementableEvent, Category = "EMR|Widget")
	void OnRep_PlayerInfos();

private:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Essential Variables")
    TWeakObjectPtr<APlayerController> CachedPlayerController;
	
	UPROPERTY(ReplicatedUsing = OnRep_PlayerInfos)
	FPlayerInfos PlayerInfos;

	UPROPERTY(BlueprintReadOnly, Category = "EMR|Movement", meta = (AllowPrivateAccess = "true"))
	bool bIsSeated = false;

	UPROPERTY(VisibleAnywhere, Category = "EMR|Interaction")
	TObjectPtr<UEMRInteractableDetectionComponent> InteractableDetectionComponent = nullptr;

	UFUNCTION()
	void HandleInteractableTargetChanged(AActor* NewTarget);

	TWeakObjectPtr<AActor> PreviousInteractableTarget;
	
	
	
	/**********************************************************************/
	/*                             Camera                                 */
	/**********************************************************************/



private:

	UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
	TObjectPtr<USpringArmComponent> CameraBoom = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|View")
	TObjectPtr<UCameraComponent> Camera = nullptr;
	
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Carry|FirstPerson")
    TObjectPtr<UStaticMeshComponent> FirstPersonCarriedItemMesh = nullptr;

    UPROPERTY(EditAnywhere, Category="Camera", meta=(ClampMin="0.1", ClampMax="5.0", UIMin="0.1", UIMax="5.0"))
    float LookSensitivity = 1.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Carry|FirstPerson", meta = (ClampMin = "0.05"))
    float FirstPersonCarriedItemRefreshInterval = 0.15f;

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

    void InitializeFirstPersonCarriedItemMesh();
    void StartCarriedItemRefreshTimer();
    void StopCarriedItemRefreshTimer();
    void RefreshFirstPersonCarriedItem();
    AActor* FindCarriedActor() const;

	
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

    UPROPERTY()
    FTimerHandle CarriedItemRefreshHandle;

    UPROPERTY()
    TWeakObjectPtr<AActor> CachedCarriedActor;

	

	/**********************************************************************/
	/*                           GAMEPLAY ABILITY                         */
	/**********************************************************************/
	
public:
	void GrantStartupAbilities();

private:
	UPROPERTY()
	mutable TObjectPtr<UAbilitySystemComponent> CachedAbilitySystemComponent;
	
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	TMap<EAbilityInputID, TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|GAS")
	TArray<TSubclassOf<UGameplayAbility>> PassiveAbilities;
};
