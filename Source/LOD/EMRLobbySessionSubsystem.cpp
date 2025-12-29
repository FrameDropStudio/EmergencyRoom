

#include "EMRLobbySessionSubsystem.h"

#include "OnlineSubsystem.h"
#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"


void UEMRLobbySessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		ReadFriendsListHandle = FriendsInterface->AddOnReadFriendsListCompleteDelegate_Handle(
			GetLocalUserNum(),
			FOnReadFriendsListComplete::CreateUObject(this, &ThisClass::HandleReadFriendsListComplete));
	}

	RefreshFriendsList();
}


void UEMRLobbySessionSubsystem::Deinitialize()
{
	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		FriendsInterface->ClearOnReadFriendsListCompleteDelegate_Handle(GetLocalUserNum(), ReadFriendsListHandle);
	}

	Super::Deinitialize();
}


void UEMRLobbySessionSubsystem::RefreshFriendsList()
{
	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		FriendsInterface->ReadFriendsList(GetLocalUserNum(), EFriendsLists::ToString(EFriendsLists::Default));
	}
}


void UEMRLobbySessionSubsystem::SetFriendListWidget(UEMRFrontendLobbyFriendList* InFriendListWidget)
{
	BoundFriendListWidget = InFriendListWidget;

	if (BoundFriendListWidget.IsValid() && !CachedFriendData.IsEmpty())
	{
		TArray<UEMRListDataObjectLobbyFriend*> FriendItems;
		FriendItems.Reserve(CachedFriendData.Num());
		for (UEMRListDataObjectLobbyFriend* FriendData : CachedFriendData)
		{
			if (FriendData)
			{
				FriendItems.Add(FriendData);
			}
		}

		BoundFriendListWidget->SetListItems(FriendItems);
		BoundFriendListWidget->RequestRefresh();
	}
}


void UEMRLobbySessionSubsystem::HandleReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr)
{
	if (!bWasSuccessful)
	{
		return;
	}

	IOnlineFriendsPtr FriendsInterface = GetFriendsInterface();
	if (!FriendsInterface)
	{
		return;
	}

	TArray<TSharedRef<FOnlineFriend>> Friends;
	if (!FriendsInterface->GetFriendsList(LocalUserNum, ListName, Friends))
	{
		return;
	}

	RebuildFriendData(Friends);
}


void UEMRLobbySessionSubsystem::RebuildFriendData(const TArray<TSharedRef<FOnlineFriend>>& Friends)
{
	CachedFriendData.Reset();

	for (const TSharedRef<FOnlineFriend>& Friend : Friends)
	{
		UEMRListDataObjectLobbyFriend* FriendData = NewObject<UEMRListDataObjectLobbyFriend>(this);
		FriendData->SetFriendData(
			FName(Friend->GetUserId()->ToString()),
			FText::FromString(Friend->GetDisplayName()),
			TSoftObjectPtr<UTexture2D>());
		FriendData->InitDataObject();
		CachedFriendData.Add(FriendData);
	}

	TArray<UEMRListDataObjectLobbyFriend*> FriendItems;
	FriendItems.Reserve(CachedFriendData.Num());
	for (UEMRListDataObjectLobbyFriend* FriendData : CachedFriendData)
	{
		if (FriendData)
		{
			FriendItems.Add(FriendData);
		}
	}

	OnLobbyFriendsUpdated.Broadcast(FriendItems);

	if (BoundFriendListWidget.IsValid())
	{
		BoundFriendListWidget->SetListItems(FriendItems);
		BoundFriendListWidget->RequestRefresh();
	}
}


int32 UEMRLobbySessionSubsystem::GetLocalUserNum() const
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (const ULocalPlayer* LocalPlayer = GameInstance->GetFirstGamePlayer())
		{
			return LocalPlayer->GetControllerId();
		}
	}

	return 0;
}


IOnlineFriendsPtr UEMRLobbySessionSubsystem::GetFriendsInterface() const
{
	if (IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get())
	{
		return OnlineSubsystem->GetFriendsInterface();
	}

	return nullptr;
}
