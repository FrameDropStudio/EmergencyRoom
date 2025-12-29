
#include "UI/Lobby/EMRLobbyMenuWidget.h"

#include "LOD/DEPRECTAEDEMRLobbyGameState.h"
#include "LOD/DEPRECTAEDEMRLobbyPlayerController.h"
#include "LOD/DEPRECTAEDEMRLobbyPlayerState.h"
#include "LOD/DEPRECTAEDEMRSessionSubsystem.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableTextBox.h"
#include "Components/ListView.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "UI/Lobby/EMRLobbySessionEntryWidget.h"


UEMRLobbyMenuWidget::UEMRLobbyMenuWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    LobbyMapPath = TEXT("/Game/EmergencyRoom/Maps/LobbyMap");
    DefaultPublicConnections = 4;
    bIsLANMatch = true;
    MaxSearchResults = 100;
}

void UEMRLobbyMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    BindWidgetCallbacks();
    BindToSessionSubsystem();
    BindToLobbyState();

    RefreshSessionList();
}

void UEMRLobbyMenuWidget::NativeDestruct()
{
    UnbindWidgetCallbacks();

    if (UDEPRECTAEDEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->OnSessionsFound.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleSessionsFound);
        SessionSubsystem->OnSessionCreated.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleSessionCreated);
        SessionSubsystem->OnSessionJoined.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleSessionJoined);
    }

    if (CachedLobbyPlayerState.IsValid())
    {
        CachedLobbyPlayerState->OnReadyStateChanged.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleLocalReadyStateChanged);
    }

    if (ADEPRECTAEDEMRLobbyGameState* LobbyGameState = GetWorld()->GetGameState<ADEPRECTAEDEMRLobbyGameState>())
    {
        LobbyGameState->OnLobbyReadinessChanged.RemoveDynamic(this, &UEMRLobbyMenuWidget::HandleLobbyReadinessChanged);
    }

    Super::NativeDestruct();
}


void UEMRLobbyMenuWidget::HostLobby()
{
    if (UDEPRECTAEDEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->HostLobbySession(DefaultPublicConnections, bIsLANMatch, LobbyMapPath);
    }
}


void UEMRLobbyMenuWidget::RefreshSessions()
{
    if (UDEPRECTAEDEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->FindSessions(MaxSearchResults, bIsLANMatch);
    }
}

void UEMRLobbyMenuWidget::JoinSessionFromEntry(const FEMRSessionSearchEntry& SessionEntry)
{
    if (UDEPRECTAEDEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->JoinSessionBySearchIndex(SessionEntry.ResultIndex);
    }
}

void UEMRLobbyMenuWidget::JoinByAddress(const FString& Address)
{
    if (UDEPRECTAEDEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->JoinSessionByAddress(Address);
    }
}

void UEMRLobbyMenuWidget::SetReadyState(bool bNewReady)
{
    if (ADEPRECTAEDEMRLobbyPlayerController* LobbyPC = GetLobbyPlayerController())
    {
        LobbyPC->ServerSetReadyState(bNewReady);
    }
}

void UEMRLobbyMenuWidget::RequestStartMatch()
{
    if (ADEPRECTAEDEMRLobbyPlayerController* LobbyPC = GetLobbyPlayerController())
    {
        LobbyPC->ServerRequestStartMatch();
    }
}

void UEMRLobbyMenuWidget::BindToSessionSubsystem()
{
    if (UDEPRECTAEDEMRSessionSubsystem* SessionSubsystem = GetSessionSubsystem())
    {
        SessionSubsystem->OnSessionsFound.AddDynamic(this, &UEMRLobbyMenuWidget::HandleSessionsFound);
        SessionSubsystem->OnSessionCreated.AddDynamic(this, &UEMRLobbyMenuWidget::HandleSessionCreated);
        SessionSubsystem->OnSessionJoined.AddDynamic(this, &UEMRLobbyMenuWidget::HandleSessionJoined);
    }
}

void UEMRLobbyMenuWidget::BindToLobbyState()
{
    if (ADEPRECTAEDEMRLobbyGameState* LobbyGameState = GetWorld()->GetGameState<ADEPRECTAEDEMRLobbyGameState>())
    {
        LobbyGameState->OnLobbyReadinessChanged.AddDynamic(this, &UEMRLobbyMenuWidget::HandleLobbyReadinessChanged);
        HandleLobbyReadinessChanged(LobbyGameState->GetReadyPlayerCount(), LobbyGameState->GetConnectedPlayerCount());
    }

    RegisterLocalPlayerStateCallbacks();
}

void UEMRLobbyMenuWidget::RegisterLocalPlayerStateCallbacks()
{
    if (ADEPRECTAEDEMRLobbyPlayerState* LobbyPlayerState = GetLobbyPlayerState())
    {
        CachedLobbyPlayerState = LobbyPlayerState;
        CachedLobbyPlayerState->OnReadyStateChanged.AddDynamic(this, &UEMRLobbyMenuWidget::HandleLocalReadyStateChanged);
        HandleLocalReadyStateChanged(CachedLobbyPlayerState->IsReady());
    }
}

void UEMRLobbyMenuWidget::HandleSessionsFound(const TArray<FEMRSessionSearchEntry>& SearchResults)
{
    CachedResults = SearchResults;

    RefreshSessionList();
    OnSessionsUpdated.Broadcast(CachedResults);

    const FString Status = CachedResults.Num() > 0
                               ? FString::Printf(TEXT("%d session(s) trouvée(s)."), CachedResults.Num())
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

void UEMRLobbyMenuWidget::HandleSessionJoined(EEMRJoinSessionResult Result, const FString& ConnectionInfo)
{
    const bool bSuccess = Result == EEMRJoinSessionResult::Success;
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

void UEMRLobbyMenuWidget::HandleSessionEntryGenerated(UUserWidget& Widget)
{
    UEMRLobbySessionEntryWidget* SessionEntryWidget = Cast<UEMRLobbySessionEntryWidget>(&Widget);
    UEMRLobbySessionEntryObject* EntryObject = SessionEntryWidget->GetListItem<UEMRLobbySessionEntryObject>();

    if (!SessionEntryWidget || !EntryObject)
    {
        return;
    }

    SessionEntryWidget->OnJoinClicked.RemoveDynamic(this, &ThisClass::HandleSessionJoinRequested);
    SessionEntryWidget->OnJoinClicked.AddDynamic(this, &ThisClass::HandleSessionJoinRequested);
}

void UEMRLobbyMenuWidget::HandleSessionJoinRequested(const FEMRSessionSearchEntry& SessionEntry)
{
    const bool bIsFull = SessionEntry.MaxPlayers > 0 && SessionEntry.ConnectedPlayers >= SessionEntry.MaxPlayers;
    if (bIsFull)
    {
        const FString Status = TEXT("Cette session est pleine.");
        UpdateStatusMessage(Status);
        OnStatusMessage.Broadcast(Status);
        return;
    }

    JoinSessionFromEntry(SessionEntry);
}

void UEMRLobbyMenuWidget::HandleHostButtonClicked()
{
    const FString Status = TEXT("Création de la session en cours…");
    UpdateStatusMessage(Status);
    OnStatusMessage.Broadcast(Status);

    HostLobby();
}

void UEMRLobbyMenuWidget::HandleRefreshButtonClicked()
{
    RefreshSessions();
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

void UEMRLobbyMenuWidget::RefreshSessionList()
{
    if (!ListView_Sessions)
    {
        return;
    }

    ListView_Sessions->ClearListItems();

    for (const FEMRSessionSearchEntry& SessionEntry : CachedResults)
    {
        UEMRLobbySessionEntryObject* EntryObject = NewObject<UEMRLobbySessionEntryObject>(this);
        EntryObject->Init(SessionEntry);
        ListView_Sessions->AddItem(EntryObject);
    }

    ListView_Sessions->RequestRefresh();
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

UDEPRECTAEDEMRSessionSubsystem* UEMRLobbyMenuWidget::GetSessionSubsystem() const
{
    return GetWorld() ? GetWorld()->GetGameInstance()->GetSubsystem<UDEPRECTAEDEMRSessionSubsystem>() : nullptr;
}

ADEPRECTAEDEMRLobbyPlayerController* UEMRLobbyMenuWidget::GetLobbyPlayerController() const
{
    return GetOwningPlayer<ADEPRECTAEDEMRLobbyPlayerController>();
}

ADEPRECTAEDEMRLobbyPlayerState* UEMRLobbyMenuWidget::GetLobbyPlayerState() const
{
    return GetOwningPlayerState<ADEPRECTAEDEMRLobbyPlayerState>();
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

    if (Button_JoinByAddress)
    {
        Button_JoinByAddress->OnClicked.AddDynamic(this, &ThisClass::HandleJoinByAddressButtonClicked);
    }

    if (Button_StartMatch)
    {
        Button_StartMatch->OnClicked.AddDynamic(this, &ThisClass::HandleStartMatchButtonClicked);
    }

    if (ListView_Sessions)
    {
        ListView_Sessions->OnEntryWidgetGenerated().AddUObject(this, &ThisClass::HandleSessionEntryGenerated);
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

    if (TextBox_Address && TextBox_Address->GetText().IsEmpty())
    {
        TextBox_Address->SetText(FText::FromString(TEXT("127.0.0.1")));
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

    if (Button_JoinByAddress)
    {
        Button_JoinByAddress->OnClicked.RemoveDynamic(this, &ThisClass::HandleJoinByAddressButtonClicked);
    }

    if (Button_StartMatch)
    {
        Button_StartMatch->OnClicked.RemoveDynamic(this, &ThisClass::HandleStartMatchButtonClicked);
    }

    if (ListView_Sessions)
    {
        ListView_Sessions->OnEntryWidgetGenerated().RemoveAll(this);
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
}
