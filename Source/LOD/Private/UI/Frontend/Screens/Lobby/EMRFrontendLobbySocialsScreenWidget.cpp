

#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.h"

#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"
#include "UI/Frontend/Utils/DebugHelper.h"


void UEMRFrontendLobbySocialsScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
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
