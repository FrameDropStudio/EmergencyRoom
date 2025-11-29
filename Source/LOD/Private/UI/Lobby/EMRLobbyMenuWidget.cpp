#include "UI/Lobby/EMRLobbyMenuWidget.h"

#include "EMRLobbyGameState.h"
#include "EMRLobbyPlayerController.h"
#include "EMRLobbyPlayerState.h"
#include "EMRSessionSubsystem.h"
#include "LOD/EMRLobbyGameState.h"
#include "LOD/EMRLobbyPlayerController.h"
#include "LOD/EMRLobbyPlayerState.h"
#include "LOD/EMRSessionSubsystem.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableTextBox.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"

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

    BindWidgetCallbacks();
    BindToSessionSubsystem();
    BindToLobbyState();
}

void UEMRLobbyMenuWidget::NativeDestruct()
{
    UnbindWidgetCallbacks();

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

    const FString Status = BlueprintResults.Num() > 0
                               ? FString::Printf(TEXT("%d session(s) trouvée(s)."), BlueprintResults.Num())
                               : TEXT("Aucune session trouvée.");

    UpdateStatusMessage(Status);
    OnStatusMessage.Broadcast(Status);
}

void UEMRLobbyMenuWidget::HandleSessionCreated(bool bWasSuccessful)
{
    const FString Status = bWasSuccessful ? TEXT("Session créée, voyage vers le lobby…") : TEXT("Échec de la création de la session.");
    UpdateStatusMessage(Status);
    OnStatusMessage.Broadcast(Status);
}

void UEMRLobbyMenuWidget::HandleSessionJoined(EOnJoinSessionCompleteResult::Type Result, const FString& ConnectionInfo)
{
    const bool bSuccess = Result == EOnJoinSessionCompleteResult::Success;
    const FString Status = bSuccess ? FString::Printf(TEXT("Connexion à %s en cours…"), *ConnectionInfo) : TEXT("Échec de la connexion à la session." );
    UpdateStatusMessage(Status);
    OnStatusMessage.Broadcast(Status);
}

void UEMRLobbyMenuWidget::HandleLobbyReadinessChanged(int32 ReadyPlayers, int32 ConnectedPlayers)
{
    OnLobbyCountsChanged.Broadcast(ReadyPlayers, ConnectedPlayers);
    UpdateLobbyCounts(ReadyPlayers, ConnectedPlayers);
}

void UEMRLobbyMenuWidget::HandleLocalReadyStateChanged(bool bIsReady)
{
    OnLocalReadyStateChanged.Broadcast(bIsReady);
    UpdateReadyToggle(bIsReady);
}

void UEMRLobbyMenuWidget::HandleHostButtonClicked()
{
    HostLobby();
}

void UEMRLobbyMenuWidget::HandleRefreshButtonClicked()
{
    RefreshSessions();
}

void UEMRLobbyMenuWidget::HandleJoinByIndexButtonClicked()
{
    int32 SearchIndex = 0;
    if (TextBox_SearchIndex)
    {
        SearchIndex = FCString::Atoi(*TextBox_SearchIndex->GetText().ToString());
    }

    JoinSessionByIndex(SearchIndex);
}

void UEMRLobbyMenuWidget::HandleJoinByAddressButtonClicked()
{
    FString Address;
    if (TextBox_Address)
    {
        Address = TextBox_Address->GetText().ToString().TrimStartAndEnd();
    }

    if (!Address.IsEmpty())
    {
        JoinByAddress(Address);
    }
    else
    {
        const FString Status = TEXT("Veuillez saisir une adresse de session valide.");
        UpdateStatusMessage(Status);
        OnStatusMessage.Broadcast(Status);
    }
}

void UEMRLobbyMenuWidget::HandleStartMatchButtonClicked()
{
    RequestStartMatch();
}

void UEMRLobbyMenuWidget::HandleLANCheckChanged(bool bIsChecked)
{
    bIsLANMatch = bIsChecked;
}

void UEMRLobbyMenuWidget::HandleReadyCheckChanged(bool bIsChecked)
{
    if (bApplyingReadyFromState)
    {
        return;
    }

    SetReadyState(bIsChecked);
}

void UEMRLobbyMenuWidget::HandlePublicConnectionsChanged(float NewValue)
{
    DefaultPublicConnections = FMath::Max(1, FMath::RoundToInt(NewValue));
}

void UEMRLobbyMenuWidget::HandleMaxResultsChanged(float NewValue)
{
    MaxSearchResults = FMath::Max(1, FMath::RoundToInt(NewValue));
}

void UEMRLobbyMenuWidget::UpdateLobbyCounts(int32 ReadyPlayers, int32 ConnectedPlayers)
{
    if (Text_LobbyCounts)
    {
        const FString CountsText = FString::Printf(TEXT("Prêts : %d / Connectés : %d"), ReadyPlayers, ConnectedPlayers);
        Text_LobbyCounts->SetText(FText::FromString(CountsText));
    }
}

void UEMRLobbyMenuWidget::UpdateStatusMessage(const FString& Message)
{
    if (Text_StatusMessage)
    {
        Text_StatusMessage->SetText(FText::FromString(Message));
    }
}

void UEMRLobbyMenuWidget::UpdateReadyToggle(bool bIsReady)
{
    if (!CheckBox_Ready)
    {
        return;
    }

    const bool bAlreadyChecked = CheckBox_Ready->IsChecked();
    if (bAlreadyChecked != bIsReady)
    {
        bApplyingReadyFromState = true;
        CheckBox_Ready->SetIsChecked(bIsReady);
        bApplyingReadyFromState = false;
    }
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

void UEMRLobbyMenuWidget::BindWidgetCallbacks()
{
    if (Button_HostLobby)
    {
        Button_HostLobby->OnClicked.AddDynamic(this, &ThisClass::HandleHostButtonClicked);
    }

    if (Button_RefreshSessions)
    {
        Button_RefreshSessions->OnClicked.AddDynamic(this, &ThisClass::HandleRefreshButtonClicked);
    }

    if (Button_JoinByIndex)
    {
        Button_JoinByIndex->OnClicked.AddDynamic(this, &ThisClass::HandleJoinByIndexButtonClicked);
    }

    if (Button_JoinByAddress)
    {
        Button_JoinByAddress->OnClicked.AddDynamic(this, &ThisClass::HandleJoinByAddressButtonClicked);
    }

    if (Button_StartMatch)
    {
        Button_StartMatch->OnClicked.AddDynamic(this, &ThisClass::HandleStartMatchButtonClicked);
    }

    if (CheckBox_LANMatch)
    {
        CheckBox_LANMatch->OnCheckStateChanged.AddDynamic(this, &ThisClass::HandleLANCheckChanged);
        CheckBox_LANMatch->SetIsChecked(bIsLANMatch);
    }

    if (CheckBox_Ready)
    {
        CheckBox_Ready->OnCheckStateChanged.AddDynamic(this, &ThisClass::HandleReadyCheckChanged);
    }

    if (SpinBox_PublicConnections)
    {
        SpinBox_PublicConnections->SetValue(DefaultPublicConnections);
        SpinBox_PublicConnections->OnValueChanged.AddDynamic(this, &ThisClass::HandlePublicConnectionsChanged);
    }

    if (SpinBox_MaxResults)
    {
        SpinBox_MaxResults->SetValue(MaxSearchResults);
        SpinBox_MaxResults->OnValueChanged.AddDynamic(this, &ThisClass::HandleMaxResultsChanged);
    }

    if (TextBox_Address && TextBox_Address->GetText().IsEmpty())
    {
        TextBox_Address->SetText(FText::FromString(TEXT("127.0.0.1")));
    }

    if (TextBox_SearchIndex && TextBox_SearchIndex->GetText().IsEmpty())
    {
        TextBox_SearchIndex->SetText(FText::AsNumber(0));
    }
}

void UEMRLobbyMenuWidget::UnbindWidgetCallbacks()
{
    if (Button_HostLobby)
    {
        Button_HostLobby->OnClicked.RemoveDynamic(this, &ThisClass::HandleHostButtonClicked);
    }

    if (Button_RefreshSessions)
    {
        Button_RefreshSessions->OnClicked.RemoveDynamic(this, &ThisClass::HandleRefreshButtonClicked);
    }

    if (Button_JoinByIndex)
    {
        Button_JoinByIndex->OnClicked.RemoveDynamic(this, &ThisClass::HandleJoinByIndexButtonClicked);
    }

    if (Button_JoinByAddress)
    {
        Button_JoinByAddress->OnClicked.RemoveDynamic(this, &ThisClass::HandleJoinByAddressButtonClicked);
    }

    if (Button_StartMatch)
    {
        Button_StartMatch->OnClicked.RemoveDynamic(this, &ThisClass::HandleStartMatchButtonClicked);
    }

    if (CheckBox_LANMatch)
    {
        CheckBox_LANMatch->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandleLANCheckChanged);
    }

    if (CheckBox_Ready)
    {
        CheckBox_Ready->OnCheckStateChanged.RemoveDynamic(this, &ThisClass::HandleReadyCheckChanged);
    }

    if (SpinBox_PublicConnections)
    {
        SpinBox_PublicConnections->OnValueChanged.RemoveDynamic(this, &ThisClass::HandlePublicConnectionsChanged);
    }

    if (SpinBox_MaxResults)
    {
        SpinBox_MaxResults->OnValueChanged.RemoveDynamic(this, &ThisClass::HandleMaxResultsChanged);
    }
}
