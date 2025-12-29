#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "LOD/DEPRECTAEDEMRSessionSubsystem.h"
#include "EMRLobbySessionEntryWidget.generated.h"

class UButton;
class UTextBlock;
class UEMRLobbySessionEntryObject;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLobbySessionJoinRequest, const FEMRSessionSearchEntry&, SessionEntry);

/**
 * List entry that displays a discoverable session and lets the player join it.
 */
UCLASS()
class LOD_API UEMRLobbySessionEntryWidget : public UUserWidget, public IUserObjectListEntry
{
    GENERATED_BODY()

public:
    virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

    /** Fired when the player clicks join on this entry. */
    UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby")
    FOnLobbySessionJoinRequest OnJoinClicked;

private:
    UFUNCTION()
    void HandleJoinClicked();

    void RefreshFromEntry();

    UPROPERTY()
    TObjectPtr<UEMRLobbySessionEntryObject> SessionEntryObject = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_HostName = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_PlayerCount = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_Ping = nullptr;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> Button_Join = nullptr;
};

/**
 * Lightweight list object that carries session search data to the entry widget.
 */
UCLASS()
class LOD_API UEMRLobbySessionEntryObject : public UObject
{
    GENERATED_BODY()

public:
    void Init(const FEMRSessionSearchEntry& InEntry);

    const FEMRSessionSearchEntry& GetSessionEntry() const { return SessionEntry; }

    bool IsFull() const { return SessionEntry.MaxPlayers > 0 && SessionEntry.ConnectedPlayers >= SessionEntry.MaxPlayers; }

private:
    UPROPERTY()
    FEMRSessionSearchEntry SessionEntry;
};

