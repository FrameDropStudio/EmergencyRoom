#include "Subsystems/EMRLobbyFriendsSubsystem.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemImpl.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSubsystemUtils.h"
#include "BlueprintDataDefinitions.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"

void UEMRLobbyFriendsSubsystem::RequestFriendsList(APlayerController* OwningPC)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		return;
	}

	IOnlineFriendsPtr FriendsInterface = Subsystem->GetFriendsInterface();
	if (!FriendsInterface.IsValid())
	{
		return;
	}

	const int32 LocalUserNum = OwningPC && OwningPC->GetLocalPlayer()
		? OwningPC->GetLocalPlayer()->GetControllerId()
		: 0;

	const FString ListName = EFriendsLists::ToString(EFriendsLists::Default);
	const FOnReadFriendsListComplete ReadDelegate = FOnReadFriendsListComplete::CreateUObject(
		this, &ThisClass::HandleReadFriendsListComplete);

	if (!FriendsInterface->ReadFriendsList(LocalUserNum, ListName, ReadDelegate))
	{
	}
}

void UEMRLobbyFriendsSubsystem::HandleReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	IOnlineFriendsPtr FriendsInterface = Subsystem ? Subsystem->GetFriendsInterface() : nullptr;
	CachedFriendItems.Reset();
	CachedFriendItemsView.Reset();

	if (!bWasSuccessful || !FriendsInterface.IsValid())
	{
		OnFriendsListUpdated.Broadcast();
		return;
	}

	TArray<TSharedRef<FOnlineFriend>> Friends;
	if (!FriendsInterface->GetFriendsList(LocalUserNum, ListName, Friends))
	{
		OnFriendsListUpdated.Broadcast();
		return;
	}

	BuildFriendItems(Friends);
	OnFriendsListUpdated.Broadcast();
}

void UEMRLobbyFriendsSubsystem::BuildFriendItems(const TArray<TSharedRef<FOnlineFriend>>& Friends)
{
	for (const TSharedRef<FOnlineFriend>& Friend : Friends)
	{
		UEMRListDataObjectLobbyFriend* FriendItem = NewObject<UEMRListDataObjectLobbyFriend>(this);

		const TSharedPtr<const FUniqueNetId> UniqueNetId = Friend->GetUserId();
		if (UniqueNetId.IsValid())
		{
			FBPUniqueNetId BPUniqueNetId;
			BPUniqueNetId.SetUniqueNetId(UniqueNetId);
			FriendItem->SetFriendUniqueNetId(BPUniqueNetId);
		}

		FriendItem->SetFriendName(FText::FromString(Friend->GetDisplayName()));
		FriendItem->SetFriendId(FName(*Friend->GetDisplayName()));

		CachedFriendItems.Add(FriendItem);
	}

	for (const TObjectPtr<UEMRListDataObjectLobbyFriend>& Item : CachedFriendItems)
	{
		CachedFriendItemsView.Add(Item.Get());
	}
}

bool UEMRLobbyFriendsSubsystem::SendLobbyInvite(const FBPUniqueNetId& FriendId, APlayerController* OwningPC)
{
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	if (!Subsystem)
	{
		return false;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		return false;
	}

	const FUniqueNetId* UniqueNetId = FriendId.GetUniqueNetId();
	if (!UniqueNetId)
	{
		return false;
	}

	const int32 LocalUserNum = OwningPC && OwningPC->GetLocalPlayer()
		? OwningPC->GetLocalPlayer()->GetControllerId()
		: 0;

	return SessionInterface->SendSessionInviteToFriend(LocalUserNum, GetLobbySessionName(), *UniqueNetId);
}

const TArray<UEMRListDataObjectLobbyFriend*>& UEMRLobbyFriendsSubsystem::GetFriendListItems() const
{
	return CachedFriendItemsView;
}

FName UEMRLobbyFriendsSubsystem::GetLobbySessionName() const
{
	return LobbySessionName.IsNone() ? NAME_GameSession : LobbySessionName;
}
