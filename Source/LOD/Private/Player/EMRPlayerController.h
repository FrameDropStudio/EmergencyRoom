
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "GAS/Abilities/EMRGameplayTypes.h"
#include "Interfaces/EMRGameplayEventInterface.h"
#include "Data/Inventory/EMRShopTypes.h"
#include "EMRPlayerController.generated.h"


class UEMRMachineInteractionWidget;
class UEMRPatientFolderWidget;
class AEMRPatient;
struct FShoppingCartEntry;
class UInputAction;
class UInputMappingContext;
class UEMRGameplayWidget;
class AEMRPlayerCharacter;
class UEMRPatientUIController;



UCLASS()
class AEMRPlayerController : public APlayerController, public IGenericTeamAgentInterface, public IEMRGameplayEventInterface
{
	GENERATED_BODY()
public:
	// Only called on the server
	virtual void OnPossess(APawn* InPawn) override;
	
	// Only called on the client (or P2P listening server)
	virtual void AcknowledgePossession(class APawn* InPawn) override;

	UFUNCTION()
	virtual bool SendGameplayEvent(FGameplayTag EventTag, const FGameplayEventData& Payload) override;

	UFUNCTION()
	virtual bool SendGameplayEventToActor(AActor* TargetActor, FGameplayTag EventTag, const FGameplayEventData& Payload) override;
	

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void SetupInputComponent() override;

	void MatchFinished(AActor* ViewTarget, EEMRTeam WinningTeam);

	UFUNCTION(BlueprintPure, Category = "EMR|UI")
	bool IsMachineUIOpen() const;
	
        UFUNCTION(Server, Reliable)
        void Server_CompleteReceptionTask(AEMRPatient* Patient, const TArray<FGameplayTag>& Exams);

        UFUNCTION(Server, Reliable)
        void Server_RequestShopPurchase(const TArray<FShoppingCartEntry>& CartEntries, int32 ClientReportedCost);
	
private:
	void SpawnGameplayWidget();
	void ShowWinLoseState();

	UFUNCTION()
	void ToggleShopVisibility();

	UFUNCTION()
	void ToggleGameplayMenu();

	UFUNCTION()
	void OnRep_bHasWonMatch();

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Tag")
	FGameplayTag PlayerControllerTag;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
	TSubclassOf<UEMRGameplayWidget> GameplayWidgetClass;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Essential Variables")
	TObjectPtr<AEMRPlayerCharacter> PlayerCharacter = nullptr;
	
	UPROPERTY(VisibleDefaultsOnly)
	TObjectPtr<UEMRGameplayWidget> GameplayWidget = nullptr;

	UPROPERTY(Replicated)
	FGenericTeamId TeamID;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputMappingContext> UIInputMappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> ToggleShopInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> ToggleGameplayMenuInputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ViewTarget")
	float MatchFinishedBlendTimeDuration = 2.f;

	UPROPERTY(ReplicatedUsing = OnRep_bHasWonMatch)
	bool bWonMatch = false;


	/**************************/
	/*********PATIENT**********/
	/**************************/

public:
	UFUNCTION(BlueprintCallable, Category = "EMR|UI")
	void OpenMachineInteractionUI(AEMRPatient* Patient, FGameplayTag MachineType);
	
	UFUNCTION(BlueprintCallable, Category = "EMR|UI")
	void CloseMachineInteractionUI();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|UI")
	TSubclassOf<UEMRMachineInteractionWidget> MachineInteractionWidgetClass;

private:
	UPROPERTY()
	TObjectPtr<UEMRPatientUIController> PatientUIController;
	
	UPROPERTY()
	TObjectPtr<UEMRPatientFolderWidget> CurrentPatientWidget;

	UPROPERTY()
	TObjectPtr<UEMRMachineInteractionWidget> CurrentMachineWidget;

	void OnCloseMachineUI();
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
	TObjectPtr<UInputAction> CloseMachineUIInputAction;
};
