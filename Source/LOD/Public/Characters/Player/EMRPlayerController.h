#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "Interfaces/EMRGameplayEventInterface.h"
#include "Shop/EMRShopTypes.h"
#include "Framework/EMRNightShiftGameState.h"
#include "UI/Reference/EMREmergencyBookWidget.h"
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
class UEMRCommonPrimaryLayoutWidget;
class UEMRFrontendCommonActivatableWidgetBase;
class UWidget;
class UUserWidget;
enum class EEmergencyBookDisplayMode : uint8;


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

	
        UFUNCTION(BlueprintCallable, Category = "EMR|UI")
        void ToggleEmergencyBook();

        void SetEmergencyBookDisplayMode(EEmergencyBookDisplayMode InMode);
	

        UFUNCTION(Server, Reliable)
        void Server_CompleteReceptionTask(AEMRPatient* Patient, const TArray<FGameplayTag>& Exams, bool bNoExamNeeded);

        UFUNCTION(Server, Reliable)
        void Server_RequestShopPurchase(const TArray<FShoppingCartEntry>& CartEntries, int32 ClientReportedCost);

        UFUNCTION(Server, Reliable)
        void Server_SelectNightShiftByIndex(int32 OfferIndex);

		void OpenEmergencyBook();
		void CloseEmergencyBook();

private:
        void SpawnHUDWidgets();
        void CleanupHubUI();
        void BindToRunState();
        void UnbindFromRunState();
        void HandleRunPhaseChanged(EER_RunPhase /*NewPhase*/, EER_RunPhase /*PreviousPhase*/);
		void EnsureReticleWidget();


        bool IsInHubPhase() const;



        UFUNCTION()
        virtual bool SendGameplayEvent(FGameplayTag EventTag, const FGameplayEventData& Payload) override;

        UFUNCTION()
        virtual bool SendGameplayEventToActor(AActor* TargetActor, FGameplayTag EventTag, const FGameplayEventData& Payload) override;


        UPROPERTY()
        TObjectPtr<AEMRPlayerCharacter> PlayerCharacter = nullptr;
	
		UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
		TSoftClassPtr<UEMRCommonPrimaryLayoutWidget> PrimaryLayoutWidgetClass;
	
        UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
        TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> NightShiftSelectionWidgetClass;
	
		UPROPERTY(EditDefaultsOnly, Category = "EMR|UI", meta = (Categories = "EMR.UI.WidgetStack"))
		FGameplayTag WidgetStackTag;


        UPROPERTY()
        TObjectPtr<UEMRCommonHubNightShiftSelectionWidget> NightShiftSelectionWidget = nullptr;

   
        UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
        TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> EmergencyBookWidgetClass;

        UPROPERTY(EditDefaultsOnly, Category = "EMR|UI", meta = (Categories = "EMR.UI.WidgetStack"))
        FGameplayTag EmergencyBookWidgetStackTag;

        UPROPERTY()
        TObjectPtr<UEMREmergencyBookWidget> EmergencyBookWidget = nullptr;

        UPROPERTY()
        EEmergencyBookDisplayMode LastEmergencyBookDisplayMode = EEmergencyBookDisplayMode::Exams;

        bool bEmergencyBookWidgetPushPending = false;
        bool bEmergencyBookClosePending = false;

		UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
		TSubclassOf<UUserWidget> ReticleWidgetClass;

		UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
		int32 ReticleZOrder = 100;

		UPROPERTY()
		TObjectPtr<UUserWidget> ReticleWidget = nullptr;
	
	
        bool bIsTraveling = false;
        bool bNightShiftWidgetPushPending = false;
        bool bIgnoreNightShiftWidgetPush = false;
        int32 NightShiftWidgetPushId = 0;

        mutable TWeakObjectPtr<AEMRNightShiftGameState> CachedNightShiftGameState;
        FDelegateHandle RunPhaseChangedHandle;

	
		UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "EMR|UI", meta = (AllowPrivateAccess = true))
		TObjectPtr<UEMRCommonPrimaryLayoutWidget> CachedPrimaryLayoutWidget;


        /**************************/
        /*********PATIENT**********/
        /**************************/


protected:
        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|UI")
        TSubclassOf<UEMRMachineInteractionWidget> MachineInteractionWidgetClass;

        UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|UI", meta = (Categories = "EMR.Machine"))
        TMap<FGameplayTag, TSubclassOf<UEMRBaseMachineTaskWidget>> MachineWidgetClassMap;

private:
        UPROPERTY()
        TObjectPtr<UEMRBaseMachineTaskWidget> ActiveMachineWidget;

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
