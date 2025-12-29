#include "DEPRECTAEDEMRSessionSubsystem.h"

#include "GameFramework/PlayerController.h"
#include "Online/OnlineSessionNames.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSubsystemUtils.h"

namespace
{
    static const FName EMRSessionName(TEXT("EMRSession"));
}

UDEPRECTAEDEMRSessionSubsystem::UDEPRECTAEDEMRSessionSubsystem()
{
}

void UDEPRECTAEDEMRSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    if (IOnlineSessionPtr SessionInterface = GetSessionInterface())
    {
        CreateSessionCompleteHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &UDEPRECTAEDEMRSessionSubsystem::HandleCreateSessionCompleted));
        StartSessionCompleteHandle = SessionInterface->AddOnStartSessionCompleteDelegate_Handle(FOnStartSessionCompleteDelegate::CreateUObject(this, &UDEPRECTAEDEMRSessionSubsystem::HandleStartSessionCompleted));
        DestroySessionCompleteHandle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateUObject(this, &UDEPRECTAEDEMRSessionSubsystem::HandleDestroySessionCompleted));
        FindSessionsCompleteHandle = SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateUObject(this, &UDEPRECTAEDEMRSessionSubsystem::HandleFindSessionsCompleted));
        JoinSessionCompleteHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &UDEPRECTAEDEMRSessionSubsystem::HandleJoinSessionCompleted));
    }
}

void UDEPRECTAEDEMRSessionSubsystem::Deinitialize()
{
    if (IOnlineSessionPtr SessionInterface = GetSessionInterface())
    {
        SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
        SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionCompleteHandle);
        SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
        SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteHandle);
        SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteHandle);
    }

    Super::Deinitialize();
}

bool UDEPRECTAEDEMRSessionSubsystem::HostLobbySession(int32 NumPublicConnections, bool bIsLANMatch, const FString& LobbyMapPath)
{
    PendingLobbyMap = LobbyMapPath;
    return CreateSessionInternal(NumPublicConnections, bIsLANMatch);
}

void UDEPRECTAEDEMRSessionSubsystem::FindSessions(int32 MaxSearchResults, bool bIsLANQuery)
{
	CachedSearchResults.Reset();

	if (!GetSessionInterface().IsValid())
	{
		OnSessionsFound.Broadcast({});
		return;
	}

	LastSessionSearch = MakeShared<FOnlineSessionSearch>();
	LastSessionSearch->MaxSearchResults = MaxSearchResults;
	LastSessionSearch->bIsLanQuery = bIsLANQuery;

	// Use the lobby-aware search key to align with the updated OSS contract.
	LastSessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);

	GetSessionInterface()->FindSessions(0, LastSessionSearch.ToSharedRef());
}

bool UDEPRECTAEDEMRSessionSubsystem::JoinSessionBySearchIndex(int32 ResultIndex)
{
    if (!CachedSearchResults.IsValidIndex(ResultIndex))
    {
        return false;
    }

    return JoinSession(CachedSearchResults[ResultIndex]);
}

bool UDEPRECTAEDEMRSessionSubsystem::JoinSession(const FOnlineSessionSearchResult& SessionResult)
{
    if (!GetSessionInterface().IsValid())
    {
        return false;
    }

    return GetSessionInterface()->JoinSession(0, EMRSessionName, SessionResult);
}

bool UDEPRECTAEDEMRSessionSubsystem::JoinSessionByAddress(const FString& ConnectionAddress)
{
    if (ConnectionAddress.IsEmpty())
    {
        return false;
    }

    TravelToAddress(ConnectionAddress);
    return true;
}

bool UDEPRECTAEDEMRSessionSubsystem::StartActiveSession()
{
    if (!GetSessionInterface().IsValid())
    {
        return false;
    }

    return GetSessionInterface()->StartSession(EMRSessionName);
}

bool UDEPRECTAEDEMRSessionSubsystem::DestroyActiveSession()
{
    if (!GetSessionInterface().IsValid())
    {
        return false;
    }

    return GetSessionInterface()->DestroySession(EMRSessionName);
}

bool UDEPRECTAEDEMRSessionSubsystem::CreateSessionInternal(int32 NumPublicConnections, bool bIsLANMatch)
{
    if (!GetSessionInterface().IsValid())
    {
        return false;
    }

    // Destroy any running session before creating a new one.
    if (FNamedOnlineSession* ExistingSession = GetSessionInterface()->GetNamedSession(EMRSessionName))
    {
        GetSessionInterface()->DestroySession(ExistingSession->SessionName);
    }

    LastSessionSettings = MakeShared<FOnlineSessionSettings>();
    LastSessionSettings->bIsLANMatch = bIsLANMatch;
    LastSessionSettings->NumPublicConnections = NumPublicConnections;
    LastSessionSettings->bShouldAdvertise = true;
    LastSessionSettings->bAllowJoinInProgress = true;
    LastSessionSettings->bAllowJoinViaPresence = true;
    LastSessionSettings->bUsesPresence = true;
    LastSessionSettings->bUseLobbiesIfAvailable = true;

    return GetSessionInterface()->CreateSession(0, EMRSessionName, *LastSessionSettings);
}

void UDEPRECTAEDEMRSessionSubsystem::TravelToLobby(const FString& LobbyMapPath)
{
    if (LobbyMapPath.IsEmpty())
    {
        return;
    }

    FString TravelURL = LobbyMapPath;
    if (!LobbyMapPath.Contains(TEXT("?")))
    {
        TravelURL += TEXT("?listen");
    }

    if (UWorld* World = GetWorld())
    {
        World->ServerTravel(TravelURL, true);
    }
}

void UDEPRECTAEDEMRSessionSubsystem::TravelToAddress(const FString& ConnectionAddress) const
{
    if (ConnectionAddress.IsEmpty())
    {
        return;
    }

    if (UWorld* World = GetWorld())
    {
        if (APlayerController* PlayerController = World->GetFirstPlayerController())
        {
            PlayerController->ClientTravel(ConnectionAddress, TRAVEL_Absolute);
        }
    }
}

void UDEPRECTAEDEMRSessionSubsystem::HandleCreateSessionCompleted(FName SessionName, bool bWasSuccessful)
{
    OnSessionCreated.Broadcast(bWasSuccessful);

    if (bWasSuccessful && !PendingLobbyMap.IsEmpty())
    {
        TravelToLobby(PendingLobbyMap);
    }
}

void UDEPRECTAEDEMRSessionSubsystem::HandleStartSessionCompleted(FName SessionName, bool bWasSuccessful)
{
    OnSessionStarted.Broadcast(bWasSuccessful);
}

void UDEPRECTAEDEMRSessionSubsystem::HandleDestroySessionCompleted(FName SessionName, bool bWasSuccessful)
{
    OnSessionDestroyed.Broadcast(bWasSuccessful);
}

void UDEPRECTAEDEMRSessionSubsystem::HandleFindSessionsCompleted(bool bWasSuccessful)
{
    CachedSearchResults.Reset();

    if (bWasSuccessful && LastSessionSearch.IsValid())
    {
        CachedSearchResults = LastSessionSearch->SearchResults;
    }

    TArray<FEMRSessionSearchEntry> BlueprintResults;
    BlueprintResults.Reserve(CachedSearchResults.Num());

    for (int32 Index = 0; Index < CachedSearchResults.Num(); ++Index)
    {
        BlueprintResults.Add(BuildBlueprintResult(CachedSearchResults[Index], Index));
    }

    OnSessionsFound.Broadcast(BlueprintResults);
}

void UDEPRECTAEDEMRSessionSubsystem::HandleJoinSessionCompleted(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
    FString ConnectionString;
    if (Result == EOnJoinSessionCompleteResult::Success && GetSessionInterface().IsValid())
    {
        GetSessionInterface()->GetResolvedConnectString(SessionName, ConnectionString);
        TravelToAddress(ConnectionString);
    }

    OnSessionJoined.Broadcast(ToEMRJoinResult(Result), ConnectionString);
}

IOnlineSessionPtr UDEPRECTAEDEMRSessionSubsystem::GetSessionInterface() const
{
    if (const IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetWorld()))
    {
        return OnlineSubsystem->GetSessionInterface();
    }

    return nullptr;
}

FEMRSessionSearchEntry UDEPRECTAEDEMRSessionSubsystem::BuildBlueprintResult(const FOnlineSessionSearchResult& Result, int32 Index) const
{
    FEMRSessionSearchEntry Entry;
    Entry.ResultIndex = Index;
    Entry.SessionId = Result.GetSessionIdStr();
    Entry.HostName = Result.Session.OwningUserName;
    Entry.PingInMs = Result.PingInMs;

    const int32 MaxPublicConnections = Result.Session.SessionSettings.NumPublicConnections;
    const int32 OpenPublicConnections = Result.Session.NumOpenPublicConnections;

    Entry.MaxPlayers = MaxPublicConnections;
    Entry.ConnectedPlayers = FMath::Clamp(MaxPublicConnections - OpenPublicConnections, 0, MaxPublicConnections);

    return Entry;
}

EEMRJoinSessionResult UDEPRECTAEDEMRSessionSubsystem::ToEMRJoinResult(EOnJoinSessionCompleteResult::Type Result) const
{
    switch (Result)
    {
    case EOnJoinSessionCompleteResult::Success:
        return EEMRJoinSessionResult::Success;
    case EOnJoinSessionCompleteResult::SessionIsFull:
        return EEMRJoinSessionResult::SessionIsFull;
    case EOnJoinSessionCompleteResult::SessionDoesNotExist:
        return EEMRJoinSessionResult::SessionDoesNotExist;
    case EOnJoinSessionCompleteResult::CouldNotRetrieveAddress:
        return EEMRJoinSessionResult::CouldNotRetrieveAddress;
    case EOnJoinSessionCompleteResult::AlreadyInSession:
        return EEMRJoinSessionResult::AlreadyInSession;
    default:
        return EEMRJoinSessionResult::UnknownError;
    }
}
