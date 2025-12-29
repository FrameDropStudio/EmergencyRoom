

#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.h"

#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"


void UEMRFrontendLobbySocialsScreenWidget::SetFriendListItems(const TArray<UEMRListDataObjectLobbyFriend*>& InFriendListItems)
{
	if (!FriendList_LobbyFriends)
	{
		return;
	}

	FriendList_LobbyFriends->SetListItems(InFriendListItems);
	FriendList_LobbyFriends->RequestRefresh();
}


UWidget* UEMRFrontendLobbySocialsScreenWidget::NativeGetDesiredFocusTarget() const
{
	if (FriendList_LobbyFriends)
	{
		return FriendList_LobbyFriends;
	}

	return Super::NativeGetDesiredFocusTarget();
}
