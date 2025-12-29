#include "EMRLobbySessionSubsystem.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "Online/CoreOnline.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"
#include "UI/Frontend/Utils/DebugHelper.h"


void UEMRLobbySessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		FriendsListChangedHandle = FriendsInterface->AddOnFriendsChangeDelegate_Handle(
			GetLocalUserNum(),
			FOnFriendsChangeDelegate::CreateUObject(this, &ThisClass::HandleFriendsListChanged));
	}

	RefreshFriendsList();
}


void UEMRLobbySessionSubsystem::Deinitialize()
{
	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		if (FriendsListChangedHandle.IsValid())
		{
			FriendsInterface->ClearOnFriendsChangeDelegate_Handle(GetLocalUserNum(), FriendsListChangedHandle);
			FriendsListChangedHandle.Reset();
		}
	}

	ReadFriendsListHandle.Reset();

	Super::Deinitialize();
}


void UEMRLobbySessionSubsystem::RefreshFriendsList()
{
	Debug::Print(TEXT("RefreshFriendsList"));

	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		// UE 5.7: bind completion delegate directly when issuing the async read
		const FString ListName = EFriendsLists::ToString(EFriendsLists::Default);
		FriendsInterface->ReadFriendsList(
			GetLocalUserNum(),
			ListName,
			FOnReadFriendsListComplete::CreateUObject(this, &ThisClass::HandleReadFriendsListComplete));
	}
}


void UEMRLobbySessionSubsystem::HandleFriendsListChanged()
{
	IOnlineFriendsPtr FriendsInterface = GetFriendsInterface();
	if (!FriendsInterface)
	{
		return;
	}

	const FString ListName = EFriendsLists::ToString(EFriendsLists::Default);
	TArray<TSharedRef<FOnlineFriend>> Friends;
	if (!FriendsInterface->GetFriendsList(GetLocalUserNum(), ListName, Friends))
	{
		return;
	}

	RebuildFriendData(Friends);
}


void UEMRLobbySessionSubsystem::HandleReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr)
{
	Debug::Print(TEXT("HandleReadFriendsListComplete"));
	if (!bWasSuccessful)
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbyFriends] ReadFriendsList failed. User=%d List=%s Error=%s"), LocalUserNum, *ListName, *ErrorStr);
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
	Debug::Print(TEXT("RebuildFriendData"));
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
	if (IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetWorld()))
	{
		return OnlineSubsystem->GetFriendsInterface();
	}

	return nullptr;
}
