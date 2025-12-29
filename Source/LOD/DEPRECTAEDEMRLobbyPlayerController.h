#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/PlayerController.h"
#include "DEPRECTAEDEMRLobbyPlayerController.generated.h"

class ADEPRECTAEDEMRLobbyGameMode;
class ADEPRECTAEDEMRLobbyPlayerState;
class UEMRCommonPrimaryLayoutWidget;
class UEMRFrontendCommonActivatableWidgetBase;
class UEMRLobbyMenuWidget;

UCLASS()
class LOD_API ADEPRECTAEDEMRLobbyPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UFUNCTION(Server, Reliable)
    void ServerSetReadyState(bool bIsReady);

    UFUNCTION(Server, Reliable)
    void ServerRequestStartMatch();

protected:
    virtual void BeginPlayingState() override;
    virtual void PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel) override;

    /** Spawn and display the lobby UI for the local player. */
    void ShowLobbyWidget();
    void CleanupLobbyUI();

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
    /** Widget class to instantiate when entering the lobby. */
    UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
    TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> LobbyMenuWidgetClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|UI", meta = (Categories = "EMR.UI.WidgetStack"))
	FGameplayTag WidgetStackTag;

	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
	TSoftClassPtr<UEMRCommonPrimaryLayoutWidget> PrimaryLayoutWidgetClass;

    /** Instance of the lobby UI for this player. */
    UPROPERTY()
    TObjectPtr<UEMRLobbyMenuWidget> LobbyMenuWidget;

    bool bIsTraveling = false;
};
