#include "UI/Lobby/EMRLobbyMenuWidget.h"

#include "EMRLobbyGameState.h"
#include "EMRLobbyPlayerController.h"
#include "EMRLobbyPlayerState.h"
#include "EMRSessionSubsystem.h"
#include "LOD/EMRLobbyGameState.h"
#include "LOD/EMRLobbyPlayerController.h"
#include "LOD/EMRLobbyPlayerState.h"
#include "LOD/EMRSessionSubsystem.h"

UEMRLobbyMenuWidget::UEMRLobbyMenuWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    LobbyMapPath = TEXT("/Game/EmergencyRoom/Maps/Lobby/Lobby");
    DefaultPublicConnections = 4;
    bIsLANMatch = true;
    MaxSearchResults = 50;
}

void UEMRLobbyMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

	
    BindToSessionSubsystem();
    BindToLobbyState();
}

void UEMRLobbyMenuWidget::NativeDestruct()
{
    if (UEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->OnSessionsFound.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleSessionsFound);
        SessionSubsystem->OnSessionCreated.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleSessionCreated);
        SessionSubsystem->OnSessionJoined.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleSessionJoined);
    }

    if (CachedLobbyPlayerState.IsValid())
    {
        CachedLobbyPlayerState->OnReadyStateChanged.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleLocalReadyStateChanged);
    }

    if (AEMRLobbyGameState* LobbyGameState = GetWorld()->GetGameState<AEMRLobbyGameState>())
    {
        LobbyGameState->OnLobbyReadinessChanged.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleLobbyReadinessChanged);
    }

    Super::NativeDestruct();
}


void UEMRLobbyMenuWidget::HostLobby()
{
    if (UEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->HostLobbySession(DefaultPublicConnections, bIsLANMatch, LobbyMapPath);
    }
}


void UEMRLobbyMenuWidget::RefreshSessions()
{
    if (UEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->FindSessions(MaxSearchResults, bIsLANMatch);
    }
}

void UEMRLobbyMenuWidget::JoinSessionByIndex(int32 SearchResultIndex)
{
    if (!CachedResults.IsValidIndex(SearchResultIndex))
    {
        return;
    }

    if (UEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->JoinSession(CachedResults[SearchResultIndex]);
    }
}

void UEMRLobbyMenuWidget::JoinByAddress(const FString& Address)
{
    if (UEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->JoinSessionByAddress(Address);
    }
}

void UEMRLobbyMenuWidget::SetReadyState(bool bNewReady)
{
    if (AEMRLobbyPlayerController* LobbyPC = GetLobbyPlayerController())
    {
        LobbyPC->ServerSetReadyState(bNewReady);
    }
}

void UEMRLobbyMenuWidget::RequestStartMatch()
{
    if (AEMRLobbyPlayerController* LobbyPC = GetLobbyPlayerController())
    {
        LobbyPC->ServerRequestStartMatch();
    }
}

void UEMRLobbyMenuWidget::BindToSessionSubsystem()
{
    if (UEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->OnSessionsFound.AddDynamic(this, &UEMRLobbyMenuWidget::HandleSessionsFound);
        SessionSubsystem->OnSessionCreated.AddDynamic(this, &UEMRLobbyMenuWidget::HandleSessionCreated);
        SessionSubsystem->OnSessionJoined.AddDynamic(this, &UEMRLobbyMenuWidget::HandleSessionJoined);
    }
}

void UEMRLobbyMenuWidget::BindToLobbyState()
{
    if (AEMRLobbyGameState* LobbyGameState = GetWorld()->GetGameState<AEMRLobbyGameState>())
    {
        LobbyGameState->OnLobbyReadinessChanged.AddDynamic(this, &UEMRLobbyMenuWidget::HandleLobbyReadinessChanged);
        HandleLobbyReadinessChanged(LobbyGameState->GetReadyPlayerCount(), LobbyGameState->GetConnectedPlayerCount());
    }

    RegisterLocalPlayerStateCallbacks();
}

void UEMRLobbyMenuWidget::RegisterLocalPlayerStateCallbacks()
{
    if (AEMRLobbyPlayerState* LobbyPlayerState = GetLobbyPlayerState())
    {
        CachedLobbyPlayerState = LobbyPlayerState;
        CachedLobbyPlayerState->OnReadyStateChanged.AddDynamic(this, &UEMRLobbyMenuWidget::HandleLocalReadyStateChanged);
        HandleLocalReadyStateChanged(CachedLobbyPlayerState->IsReady());
    }
}

void UEMRLobbyMenuWidget::HandleSessionsFound(const TArray<FOnlineSessionSearchResult>& SearchResults)
{
    CachedResults = SearchResults;

    TArray<FEMRSessionSearchEntry> BlueprintResults;
    BlueprintResults.Reserve(CachedResults.Num());

    for (int32 Index = 0; Index < CachedResults.Num(); ++Index)
    {
        BlueprintResults.Add(BuildBlueprintEntry(CachedResults[Index], Index));
    }

    OnSessionsUpdated.Broadcast(BlueprintResults);

    if (BlueprintResults.Num() == 0)
    {
        OnStatusMessage.Broadcast(TEXT("Aucune session trouvée."));
    }
}

void UEMRLobbyMenuWidget::HandleSessionCreated(bool bWasSuccessful)
{
    const FString Status = bWasSuccessful ? TEXT("Session créée, voyage vers le lobby…") : TEXT("Échec de la création de la session.");
    OnStatusMessage.Broadcast(Status);
}

void UEMRLobbyMenuWidget::HandleSessionJoined(EOnJoinSessionCompleteResult::Type Result, const FString& ConnectionInfo)
{
    const bool bSuccess = Result == EOnJoinSessionCompleteResult::Success;
    const FString Status = bSuccess ? FString::Printf(TEXT("Connexion à %s en cours…"), *ConnectionInfo) : TEXT("Échec de la connexion à la session." );
    OnStatusMessage.Broadcast(Status);
}

void UEMRLobbyMenuWidget::HandleLobbyReadinessChanged(int32 ReadyPlayers, int32 ConnectedPlayers)
{
    OnLobbyCountsChanged.Broadcast(ReadyPlayers, ConnectedPlayers);
}

void UEMRLobbyMenuWidget::HandleLocalReadyStateChanged(bool bIsReady)
{
    OnLocalReadyStateChanged.Broadcast(bIsReady);
}

FEMRSessionSearchEntry UEMRLobbyMenuWidget::BuildBlueprintEntry(const FOnlineSessionSearchResult& Result, int32 Index) const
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

UEMRSessionSubsystem* UEMRLobbyMenuWidget::GetSessionSubsystem() const
{
    return GetWorld() ? GetWorld()->GetGameInstance()->GetSubsystem<UEMRSessionSubsystem>() : nullptr;
}

AEMRLobbyPlayerController* UEMRLobbyMenuWidget::GetLobbyPlayerController() const
{
    return GetOwningPlayer<AEMRLobbyPlayerController>();
}

AEMRLobbyPlayerState* UEMRLobbyMenuWidget::GetLobbyPlayerState() const
{
    return GetOwningPlayerState<AEMRLobbyPlayerState>();
}
