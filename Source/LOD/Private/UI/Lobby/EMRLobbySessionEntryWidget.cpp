#include "UI/Lobby/EMRLobbySessionEntryWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UEMRLobbySessionEntryWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
    Super::NativeOnListItemObjectSet(ListItemObject);

    SessionEntryObject = Cast<UEMRLobbySessionEntryObject>(ListItemObject);

    if (Button_Join && !Button_Join->OnClicked.IsAlreadyBound(this, &ThisClass::HandleJoinClicked))
    {
        Button_Join->OnClicked.AddDynamic(this, &ThisClass::HandleJoinClicked);
    }

    RefreshFromEntry();
}

void UEMRLobbySessionEntryWidget::HandleJoinClicked()
{
    if (!SessionEntryObject)
    {
        return;
    }

    OnJoinClicked.Broadcast(SessionEntryObject->GetSessionEntry());
}

void UEMRLobbySessionEntryWidget::RefreshFromEntry()
{
    if (!SessionEntryObject)
    {
        return;
    }

    const FEMRSessionSearchEntry& SessionEntry = SessionEntryObject->GetSessionEntry();

    if (Text_HostName)
    {
        const FString HostLabel = !SessionEntry.HostName.IsEmpty() ? SessionEntry.HostName : TEXT("Inconnu");
        Text_HostName->SetText(FText::FromString(HostLabel));
    }

    if (Text_PlayerCount)
    {
        const FString PlayerCount = FString::Printf(TEXT("%d / %d"), SessionEntry.ConnectedPlayers, SessionEntry.MaxPlayers);
        Text_PlayerCount->SetText(FText::FromString(PlayerCount));
    }

    if (Text_Ping)
    {
        Text_Ping->SetText(FText::AsNumber(SessionEntry.PingInMs));
    }

    if (Button_Join)
    {
        Button_Join->SetIsEnabled(!SessionEntryObject->IsFull());
    }
}

void UEMRLobbySessionEntryObject::Init(const FEMRSessionSearchEntry& InEntry)
{
    SessionEntry = InEntry;
}

