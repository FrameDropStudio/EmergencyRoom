

#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.h"

#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"
#include "UI/Frontend/Utils/DebugHelper.h"
#include "Subsystems/EMRLobbyFriendsSubsystem.h"
#include "Engine/LocalPlayer.h"


void UEMRFrontendLobbySocialsScreenWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	RefreshFriendsList();
}

void UEMRFrontendLobbySocialsScreenWidget::RefreshFriendsList()
{
	if (APlayerController* OwningPC = GetOwningPlayer())
	{
		if (ULocalPlayer* LocalPlayer = OwningPC->GetLocalPlayer())
		{
			UEMRLobbyFriendsSubsystem* FriendsSubsystem = LocalPlayer->GetSubsystem<UEMRLobbyFriendsSubsystem>();
			if (!FriendsSubsystem)
			{
				return;
			}

			CachedFriendsSubsystem = FriendsSubsystem;
			FriendsSubsystem->OnFriendsListUpdated.RemoveAll(this);
			FriendsSubsystem->OnFriendsListUpdated.AddUObject(this, &ThisClass::HandleFriendsListUpdated);
			FriendsSubsystem->RequestFriendsList(OwningPC);
		}
	}
}

void UEMRFrontendLobbySocialsScreenWidget::HandleFriendsListUpdated()
{
	if (!CachedFriendsSubsystem.IsValid())
	{
		return;
	}

	SetFriendListItems(CachedFriendsSubsystem->GetFriendListItems());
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
