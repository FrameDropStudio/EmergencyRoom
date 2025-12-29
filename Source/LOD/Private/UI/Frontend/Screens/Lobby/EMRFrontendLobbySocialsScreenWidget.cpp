

#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.h"

#include "UI/Frontend/Screens/Lobby/EMRLobbySessionSubsystem.h"
#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"
#include "UI/Frontend/Utils/DebugHelper.h"


void UEMRFrontendLobbySocialsScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!GetGameInstance())
	{
		Debug::Print(TEXT("[LobbyFriends] Socials screen missing GameInstance."));
		return;
	}

	LobbySessionSubsystem = GetGameInstance()->GetSubsystem<UEMRLobbySessionSubsystem>();
	if (!LobbySessionSubsystem)
	{
		Debug::Print(TEXT("[LobbyFriends] Socials screen missing LobbySessionSubsystem."));
		return;
	}

	LobbySessionSubsystem->OnLobbyFriendsUpdated.AddDynamic(this, &ThisClass::HandleLobbyFriendsUpdated);
	Debug::Print(TEXT("[LobbyFriends] Socials screen bound to LobbySessionSubsystem."));

	const TArray<TObjectPtr<UEMRListDataObjectLobbyFriend>>& CachedFriends = LobbySessionSubsystem->GetCachedFriendList();
	if (CachedFriends.Num() > 0)
	{
		TArray<UEMRListDataObjectLobbyFriend*> CachedItems;
		CachedItems.Reserve(CachedFriends.Num());
		for (UEMRListDataObjectLobbyFriend* FriendData : CachedFriends)
		{
			if (FriendData)
			{
				CachedItems.Add(FriendData);
			}
		}
		SetFriendListItems(CachedItems);
		Debug::Print(FString::Printf(TEXT("[LobbyFriends] Socials screen applied cached list (%d)."), CachedItems.Num()));
	}

	LobbySessionSubsystem->RefreshFriendsList();
}

void UEMRFrontendLobbySocialsScreenWidget::NativeDestruct()
{
	if (LobbySessionSubsystem)
	{
		LobbySessionSubsystem->OnLobbyFriendsUpdated.RemoveDynamic(this, &ThisClass::HandleLobbyFriendsUpdated);
	}

	Super::NativeDestruct();
}

void UEMRFrontendLobbySocialsScreenWidget::SetFriendListItems(const TArray<UEMRListDataObjectLobbyFriend*>& InFriendListItems)
{
	if (!CommonListView_FriendList)
	{
		Debug::Print(TEXT("[LobbyFriends] Friend list widget missing on socials screen."));
		return;
	}

	CommonListView_FriendList->SetListItems(InFriendListItems);
	CommonListView_FriendList->RequestRefresh();
	Debug::Print(FString::Printf(TEXT("[LobbyFriends] Friend list updated (%d)."), InFriendListItems.Num()));
}


UWidget* UEMRFrontendLobbySocialsScreenWidget::NativeGetDesiredFocusTarget() const
{
	if (CommonListView_FriendList)
	{
		return CommonListView_FriendList;
	}

	return Super::NativeGetDesiredFocusTarget();
}

void UEMRFrontendLobbySocialsScreenWidget::HandleLobbyFriendsUpdated(const TArray<UEMRListDataObjectLobbyFriend*>& FriendList)
{
	Debug::Print(FString::Printf(TEXT("[LobbyFriends] Friends updated broadcast received (%d)."), FriendList.Num()));
	SetFriendListItems(FriendList);
}
