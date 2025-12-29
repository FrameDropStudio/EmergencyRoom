#include "EMRLobbySessionSubsystem.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "AdvancedSteamFriendsLibrary.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"
#include "UI/Frontend/Utils/DebugHelper.h"
#include "Engine/Texture2D.h"




void UEMRLobbySessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		Debug::Print(TEXT("[LobbyFriends] Subsystem initialized. Binding friends list change delegate."));
		FriendsListChangedHandle = FriendsInterface->AddOnFriendsChangeDelegate_Handle(
			GetLocalUserNum(),
			FOnFriendsChangeDelegate::CreateUObject(this, &ThisClass::HandleFriendsListChanged));
	}
	else
	{
		Debug::Print(TEXT("[LobbyFriends] Subsystem initialized without friends interface."));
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
	Debug::Print(FString::Printf(TEXT("[LobbyFriends] RefreshFriendsList (LocalUser=%d)."), GetLocalUserNum()));

	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		// UE 5.7: bind completion delegate directly when issuing the async read
		const FString ListName = EFriendsLists::ToString(EFriendsLists::Default);
		Debug::Print(FString::Printf(TEXT("[LobbyFriends] ReadFriendsList requested. List=%s"), *ListName));
		FriendsInterface->ReadFriendsList(
			GetLocalUserNum(),
			ListName,
			FOnReadFriendsListComplete::CreateUObject(this, &ThisClass::HandleReadFriendsListComplete));
	}
	else
	{
		Debug::Print(TEXT("[LobbyFriends] RefreshFriendsList aborted: friends interface missing."));
	}
}


void UEMRLobbySessionSubsystem::HandleFriendsListChanged()
{
	IOnlineFriendsPtr FriendsInterface = GetFriendsInterface();
	if (!FriendsInterface)
	{
		Debug::Print(TEXT("[LobbyFriends] HandleFriendsListChanged aborted: friends interface missing."));
		return;
	}

	const FString ListName = EFriendsLists::ToString(EFriendsLists::Default);
	TArray<TSharedRef<FOnlineFriend>> Friends;
	if (!FriendsInterface->GetFriendsList(GetLocalUserNum(), ListName, Friends))
	{
		Debug::Print(TEXT("[LobbyFriends] HandleFriendsListChanged: GetFriendsList failed."));
		return;
	}

	Debug::Print(FString::Printf(TEXT("[LobbyFriends] HandleFriendsListChanged: %d friends found."), Friends.Num()));
	RebuildFriendData(Friends);
}


void UEMRLobbySessionSubsystem::HandleReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr)
{
	Debug::Print(FString::Printf(TEXT("[LobbyFriends] HandleReadFriendsListComplete (User=%d List=%s Success=%s)."),
		LocalUserNum,
		*ListName,
		bWasSuccessful ? TEXT("true") : TEXT("false")));
	if (!bWasSuccessful)
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbyFriends] ReadFriendsList failed. User=%d List=%s Error=%s"), LocalUserNum, *ListName, *ErrorStr);
		Debug::Print(FString::Printf(TEXT("[LobbyFriends] ReadFriendsList failed: %s"), *ErrorStr));
		return;
	}

	IOnlineFriendsPtr FriendsInterface = GetFriendsInterface();
	if (!FriendsInterface)
	{
		Debug::Print(TEXT("[LobbyFriends] HandleReadFriendsListComplete aborted: friends interface missing."));
		return;
	}

	TArray<TSharedRef<FOnlineFriend>> Friends;
	if (!FriendsInterface->GetFriendsList(LocalUserNum, ListName, Friends))
	{
		Debug::Print(TEXT("[LobbyFriends] HandleReadFriendsListComplete: GetFriendsList failed."));
		return;
	}

	Debug::Print(FString::Printf(TEXT("[LobbyFriends] HandleReadFriendsListComplete: %d friends found."), Friends.Num()));
	RebuildFriendData(Friends);
}


void UEMRLobbySessionSubsystem::RebuildFriendData(const TArray<TSharedRef<FOnlineFriend>>& Friends)
{
	Debug::Print(FString::Printf(TEXT("[LobbyFriends] RebuildFriendData (%d)."), Friends.Num()));
	CachedFriendData.Reset();

	for (const TSharedRef<FOnlineFriend>& Friend : Friends)
	{
		UEMRListDataObjectLobbyFriend* FriendData = NewObject<UEMRListDataObjectLobbyFriend>(this);
		FriendData->SetFriendData(
			FName(Friend->GetUserId()->ToString()),
			FText::FromString(Friend->GetDisplayName()),
			TSoftObjectPtr<UTexture2D>());
		if (UTexture2D* SteamAvatar = CreateSteamAvatarTexture(*Friend->GetUserId()))
		{
			FriendData->SetFriendPortraitTexture(SteamAvatar);
		}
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
	Debug::Print(FString::Printf(TEXT("[LobbyFriends] Broadcasted friends update (%d)."), FriendItems.Num()));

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


UTexture2D* UEMRLobbySessionSubsystem::CreateSteamAvatarTexture(const FUniqueNetId& FriendNetId) const
{
	if (FriendNetId.GetType() != STEAM_SUBSYSTEM)
	{
		return nullptr;
	}

	FBPUniqueNetId BpUniqueNetId;
	BpUniqueNetId.SetUniqueNetId(&FriendNetId);

	EBlueprintAsyncResultSwitch Result = EBlueprintAsyncResultSwitch::OnFailure;
	UTexture2D* AvatarTexture = UAdvancedSteamFriendsLibrary::GetSteamFriendAvatar(
		BpUniqueNetId,
		Result,
		SteamAvatarSize::SteamAvatar_Medium);

	return Result == EBlueprintAsyncResultSwitch::OnSuccess ? AvatarTexture : nullptr;
}
