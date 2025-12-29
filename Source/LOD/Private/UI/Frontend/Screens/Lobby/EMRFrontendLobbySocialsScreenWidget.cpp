

#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.h"

#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"


void UEMRFrontendLobbySocialsScreenWidget::SetFriendListItems(const TArray<UEMRListDataObjectLobbyFriend*>& InFriendListItems)
{
	if (!CommonListView_FriendList)
	{
		return;
	}

	CommonListView_FriendList->SetListItems(InFriendListItems);
	CommonListView_FriendList->RequestRefresh();
}


UWidget* UEMRFrontendLobbySocialsScreenWidget::NativeGetDesiredFocusTarget() const
{
	if (CommonListView_FriendList)
	{
		return CommonListView_FriendList;
	}

	return Super::NativeGetDesiredFocusTarget();
}
