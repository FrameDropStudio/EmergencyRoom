
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "DEPRECTAEDEMRSessionSubsystem.generated.h"


class UWorld;

UENUM(BlueprintType)
enum class EEMRJoinSessionResult : uint8
{
    Success,
    SessionIsFull,
    SessionDoesNotExist,
    CouldNotRetrieveAddress,
    AlreadyInSession,
    UnknownError
};

USTRUCT(BlueprintType)
struct LOD_API FEMRSessionSearchEntry
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Sessions")
    int32 ResultIndex = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Sessions")
    FString SessionId;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Sessions")
    FString HostName;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Sessions")
    int32 ConnectedPlayers = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Sessions")
    int32 MaxPlayers = 0;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Sessions")
    int32 PingInMs = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEMRSessionCreated, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEMRSessionStarted, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEMRSessionDestroyed, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEMRSessionSearched, const TArray<FEMRSessionSearchEntry>&, SearchResults);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEMRSessionJoined, EEMRJoinSessionResult, Result, const FString&, ConnectionInfo);

/**
 * Lightweight session manager built for hosting a lobby and traveling players to the hub map.
 * This subsystem centralizes creation, discovery, join and teardown of sessions so that UIs can
 * interact with a single blueprint-friendly API.
 */
UCLASS()
class LOD_API UDEPRECTAEDEMRSessionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    UDEPRECTAEDEMRSessionSubsystem();

    // UGameInstanceSubsystem
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Hosts a listen session and travels the owning world to the lobby. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Sessions")
    bool HostLobbySession(int32 NumPublicConnections, bool bIsLANMatch, const FString& LobbyMapPath);

    /** Starts search for advertised sessions. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Sessions")
    void FindSessions(int32 MaxSearchResults, bool bIsLANQuery);

    /** Joins an advertised session result and triggers a client travel. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Sessions")
    bool JoinSessionBySearchIndex(int32 ResultIndex);

    /** Low-level join helper used internally when a raw session result is available. */
    bool JoinSession(const FOnlineSessionSearchResult& SessionResult);

    /** Direct join using an IP address or URL string. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Sessions")
    bool JoinSessionByAddress(const FString& ConnectionAddress);

    /** Starts the active session before traveling to the hub. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Sessions")
    bool StartActiveSession();

    /** Tears down the current session if present. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Sessions")
    bool DestroyActiveSession();

    /** Returns the cached session search results. */
    const TArray<FOnlineSessionSearchResult>& GetCachedSearchResults() const { return CachedSearchResults; }

    /** Delegates for UI feedback. */
    UPROPERTY(BlueprintAssignable, Category = "EMR|Sessions")
    FOnEMRSessionCreated OnSessionCreated;

    UPROPERTY(BlueprintAssignable, Category = "EMR|Sessions")
    FOnEMRSessionStarted OnSessionStarted;

    UPROPERTY(BlueprintAssignable, Category = "EMR|Sessions")
    FOnEMRSessionDestroyed OnSessionDestroyed;

    UPROPERTY(BlueprintAssignable, Category = "EMR|Sessions")
    FOnEMRSessionSearched OnSessionsFound;

    UPROPERTY(BlueprintAssignable, Category = "EMR|Sessions")
    FOnEMRSessionJoined OnSessionJoined;

private:
    FEMRSessionSearchEntry BuildBlueprintResult(const FOnlineSessionSearchResult& Result, int32 Index) const;
    EEMRJoinSessionResult ToEMRJoinResult(EOnJoinSessionCompleteResult::Type Result) const;

    bool CreateSessionInternal(int32 NumPublicConnections, bool bIsLANMatch);
    void TravelToLobby(const FString& LobbyMapPath);
    void TravelToAddress(const FString& ConnectionAddress) const;

    /** Delegate callbacks from the Online Subsystem. */
    void HandleCreateSessionCompleted(FName SessionName, bool bWasSuccessful);
    void HandleStartSessionCompleted(FName SessionName, bool bWasSuccessful);
    void HandleDestroySessionCompleted(FName SessionName, bool bWasSuccessful);
    void HandleFindSessionsCompleted(bool bWasSuccessful);
    void HandleJoinSessionCompleted(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

    IOnlineSessionPtr GetSessionInterface() const;

private:
    TSharedPtr<FOnlineSessionSettings> LastSessionSettings;
    TSharedPtr<FOnlineSessionSearch> LastSessionSearch;

    TArray<FOnlineSessionSearchResult> CachedSearchResults;

    FDelegateHandle CreateSessionCompleteHandle;
    FDelegateHandle StartSessionCompleteHandle;
    FDelegateHandle DestroySessionCompleteHandle;
    FDelegateHandle FindSessionsCompleteHandle;
    FDelegateHandle JoinSessionCompleteHandle;

    FString PendingLobbyMap;
};
