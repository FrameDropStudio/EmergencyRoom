#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "Interfaces/EMRGameplayEventInterface.h"
#include "Shop/EMRShopTypes.h"
#include "Framework/EMRNightShiftGameState.h"
#include "EMRPlayerController.generated.h"


class UEMRMachineInteractionWidget;
class UEMRBaseMachineTaskWidget;
class AEMRPatient;
struct FShoppingCartEntry;
class UInputAction;
class UInputMappingContext;
class UEMREmergencyBookWidget;
class AEMRPlayerCharacter;
class UEMRNightShiftDefinition;
class UEMRShopWidget;
class UEMRNightShiftStatusWidget;
class UEMRCommonHubNightShiftSelectionWidget;
class UDEPRECATEDEMRNightShiftSummaryWidget;
class AEMRNightShiftGameState;
class AEMRTriageSeat;
class UEMRCommonPrimaryLayoutWidget;
class UEMRFrontendCommonActivatableWidgetBase;
class UWidget;


UCLASS()
class AEMRPlayerController : public APlayerController, public IGenericTeamAgentInterface, public IEMRGameplayEventInterface
{
        GENERATED_BODY()


public:
        // Only called on the server
        virtual void OnPossess(APawn* InPawn) override;

        // Only called on the client (or P2P listening server)
        virtual void AcknowledgePossession(class APawn* InPawn) override;

        virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

        // For UI Only
        virtual void SetupInputComponent() override;


        UFUNCTION(BlueprintPure, Category = "EMR|UI")
        bool IsMachineUIOpen() const;

        UFUNCTION(BlueprintCallable, Category = "EMR|UI")
        void ToggleEmergencyBook();

        UFUNCTION(BlueprintCallable, Category = "EMR|UI")
        void ShowTriageWidget(TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> TriageWidgetClass, FGameplayTag TriageStackTag, AEMRPlayerCharacter* PlayerCharacter, AEMRTriageSeat* SeatActor);

        UFUNCTION(Server, Reliable)
        void Server_CompleteReceptionTask(AEMRPatient* Patient, const TArray<FGameplayTag>& Exams, bool bNoExamNeeded);

        UFUNCTION(Server, Reliable)
        void Server_RequestShopPurchase(const TArray<FShoppingCartEntry>& CartEntries, int32 ClientReportedCost);

        UFUNCTION(Server, Reliable)
        void Server_SelectNightShiftByIndex(int32 OfferIndex);

private:
        void SpawnHUDWidgets();
        void BindToRunState();
        void UnbindFromRunState();
        void HandleRunPhaseChanged(EER_RunPhase /*NewPhase*/, EER_RunPhase /*PreviousPhase*/);
        void UpdateNightShiftWidgetsVisibility();
        void UpdateInputStateForHub(bool bIsInHub);
        UWidget* GetHubWidgetToFocus() const;

        UFUNCTION()
        void ToggleShopVisibility();
        void OpenShop();
        void CloseShop();
        void ApplyInputModeForShop();
        bool IsInHubPhase() const;

        void OpenEmergencyBook();
        void CloseEmergencyBook();

        UFUNCTION()
        virtual bool SendGameplayEvent(FGameplayTag EventTag, const FGameplayEventData& Payload) override;

        UFUNCTION()
        virtual bool SendGameplayEventToActor(AActor* TargetActor, FGameplayTag EventTag, const FGameplayEventData& Payload) override;


        UPROPERTY()
        TObjectPtr<AEMRPlayerCharacter> PlayerCharacter = nullptr;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
        TSubclassOf<UEMRShopWidget> ShopWidgetClass;

		UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
		TSoftClassPtr<UEMRCommonPrimaryLayoutWidget> PrimaryLayoutWidgetClass;
	
        UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
        TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> NightShiftSelectionWidgetClass;
	
		UPROPERTY(EditDefaultsOnly, Category = "EMR|UI", meta = (Categories = "EMR.UI.WidgetStack"))
		FGameplayTag WidgetStackTag;

        UPROPERTY()
        TObjectPtr<UEMRShopWidget> ShopWidget = nullptr;
	
        UPROPERTY()
        TObjectPtr<UEMRCommonHubNightShiftSelectionWidget> NightShiftSelectionWidget = nullptr;

   
        UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
        TSubclassOf<UEMREmergencyBookWidget> EmergencyBookWidgetClass;

        UPROPERTY()
        TObjectPtr<UEMREmergencyBookWidget> EmergencyBookWidget = nullptr;

        bool bEmergencyBookCursorVisibleBeforeOpen = false;
        bool bWasIgnoringMoveInputBeforeMachineUI = false;
        bool bWasIgnoringLookInputBeforeMachineUI = false;
        bool bIsShopOpen = false;

        TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;
        FDelegateHandle RunPhaseChangedHandle;


        UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
        TObjectPtr<UInputMappingContext> UIInputMappingContext = nullptr;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
        TObjectPtr<UInputAction> ToggleShopInputAction = nullptr;
	
	
		UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "EMR|UI", meta = (AllowPrivateAccess = true))
		TObjectPtr<UEMRCommonPrimaryLayoutWidget> CachedPrimaryLayoutWidget;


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

        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|UI", meta = (Categories = "EMR.Machine"))
        TMap<FGameplayTag, TSubclassOf<UEMRBaseMachineTaskWidget>> MachineWidgetClassMap;

private:
        UPROPERTY()
        TObjectPtr<UEMRBaseMachineTaskWidget> ActiveMachineWidget;

        void OnCloseMachineUI();

        UPROPERTY(EditDefaultsOnly, Category = "EMR|Input")
        TObjectPtr<UInputAction> CloseMachineUIInputAction;

protected:
    virtual void BeginPlay() override;
    virtual void OnRep_PlayerState() override;
    virtual void PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel) override;

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    void HandlePendingTravelUpdated();

    FDelegateHandle PendingTravelDelegateHandle;

public:
    UFUNCTION(Server, Reliable)
    void Server_CallWaitingPatient(AEMRPatient* Patient);
};
