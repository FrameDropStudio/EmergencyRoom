 #pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "LOD/DEPRECTAEDEMRSessionSubsystem.h"
#include "EMRLobbyMenuWidget.generated.h"

class UDEPRECTAEDEMRSessionSubsystem;
class ADEPRECTAEDEMRLobbyPlayerController;
class ADEPRECTAEDEMRLobbyPlayerState;
class ADEPRECTAEDEMRLobbyGameState;
class UButton;
class UCheckBox;
class UEditableTextBox;
class UListView;
class USpinBox;
class UTextBlock;
class UEMRLobbySessionEntryObject;
class UEMRLobbySessionEntryWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLobbyWidgetSessionsUpdated, const TArray<FEMRSessionSearchEntry>&, Sessions);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLobbyWidgetCountsChanged, int32, ReadyPlayers, int32, ConnectedPlayers);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLobbyWidgetLocalReadyChanged, bool, bIsReady);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLobbyWidgetStatusMessage, const FString&, Message);

/**
 * Simple bridge widget to drive hosting, discovery, and lobby ready checks without console commands.
 */
UCLASS()
class LOD_API UEMRLobbyMenuWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

public:
    UEMRLobbyMenuWidget(const FObjectInitializer& ObjectInitializer);

    virtual void NativeOnInitialized() override;
    virtual void NativeDestruct() override;

    /** Host a listen server and travel to the lobby map. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void HostLobby();

    /** Query LAN/online sessions using the configured limits. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void RefreshSessions();

    /** Join the provided session search entry. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void JoinSessionFromEntry(const FEMRSessionSearchEntry& SessionEntry);

    /** Directly travel to an address (IP:Port or URL). */
    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void JoinByAddress(const FString& Address);

    /** Toggle the local player's ready state in the lobby. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void SetReadyState(bool bNewReady);

    /** Only the host should call this to travel everyone to the hub. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void RequestStartMatch();

    UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby")
    FOnLobbyWidgetSessionsUpdated OnSessionsUpdated;

    UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby")
    FOnLobbyWidgetCountsChanged OnLobbyCountsChanged;

    UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby")
    FOnLobbyWidgetLocalReadyChanged OnLocalReadyStateChanged;

    UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby")
    FOnLobbyWidgetStatusMessage OnStatusMessage;

protected:
    void BindToSessionSubsystem();
    void BindToLobbyState();
    void RegisterLocalPlayerStateCallbacks();

    void BindWidgetCallbacks();
    void UnbindWidgetCallbacks();

    UFUNCTION()
    void HandleSessionsFound(const TArray<FEMRSessionSearchEntry>& SearchResults);

    UFUNCTION()
    void HandleSessionCreated(bool bWasSuccessful);

    UFUNCTION()
    void HandleSessionJoined(EEMRJoinSessionResult Result, const FString& ConnectionInfo);

    UFUNCTION()
    void HandleLobbyReadinessChanged(int32 ReadyPlayers, int32 ConnectedPlayers);

    UFUNCTION()
    void HandleLocalReadyStateChanged(bool bIsReady);
	
    void HandleSessionEntryGenerated(UUserWidget& Widget);

    UFUNCTION()
    void HandleSessionJoinRequested(const FEMRSessionSearchEntry& SessionEntry);

    UFUNCTION()
    void HandleHostButtonClicked();

    UFUNCTION()
    void HandleRefreshButtonClicked();

    UFUNCTION()
    void HandleJoinByAddressButtonClicked();

    UFUNCTION()
    void HandleStartMatchButtonClicked();

    UFUNCTION()
    void HandleLANCheckChanged(bool bIsChecked);

    UFUNCTION()
    void HandleReadyCheckChanged(bool bIsChecked);

    UFUNCTION()
    void HandlePublicConnectionsChanged(float NewValue);

    void UpdateLobbyCounts(int32 ReadyPlayers, int32 ConnectedPlayers);
    void UpdateStatusMessage(const FString& Message);
    void UpdateReadyToggle(bool bIsReady);
    void RefreshSessionList();

    UDEPRECTAEDEMRSessionSubsystem* GetSessionSubsystem() const;
    ADEPRECTAEDEMRLobbyPlayerController* GetLobbyPlayerController() const;
    ADEPRECTAEDEMRLobbyPlayerState* GetLobbyPlayerState() const;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Lobby")
    FString LobbyMapPath;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Lobby", meta = (ClampMin = "1"))
    int32 DefaultPublicConnections;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Lobby")
    bool bIsLANMatch;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|Lobby", meta = (ClampMin = "1"))
    int32 MaxSearchResults;

private:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_HostLobby;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_RefreshSessions;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_JoinByAddress;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_StartMatch;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UListView> ListView_Sessions;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCheckBox> CheckBox_LANMatch;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCheckBox> CheckBox_Ready;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USpinBox> SpinBox_PublicConnections;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEditableTextBox> TextBox_Address;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_LobbyCounts;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_StatusMessage;

    TArray<FEMRSessionSearchEntry> CachedResults;

    TWeakObjectPtr<ADEPRECTAEDEMRLobbyPlayerState> CachedLobbyPlayerState;

    bool bApplyingReadyFromState = false;
};
