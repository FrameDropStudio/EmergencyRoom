#include "EMRLobbySessionSubsystem.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "AdvancedSteamFriendsLibrary.h"
#include "BlueprintDataDefinitions.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"
#include "UI/Frontend/Utils/DebugHelper.h"
#include "Engine/Texture2D.h"




void UEMRLobbySessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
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

	if (IOnlineFriendsPtr FriendsInterface = GetFriendsInterface())
	{
		// UE 5.7: bind completion delegate directly when issuing the async read
		const FString ListName = EFriendsLists::ToString(EFriendsLists::Default);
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

	RebuildFriendData(Friends);
}


void UEMRLobbySessionSubsystem::HandleReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr)
{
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
		
		UTexture2D* SteamAvatar = CreateSteamAvatarTexture(*Friend->GetUserId());
		if (SteamAvatar)
		{
			Debug::Print(TEXT("SteamAvatar: ") + SteamAvatar->GetName());
		}
		else
		{
			Debug::Print(TEXT("SteamAvatar nullptr"));
		}


		FriendData->SetFriendPortraitTexture(SteamAvatar);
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


UTexture2D* UEMRLobbySessionSubsystem::CreateSteamAvatarTexture(const FUniqueNetId& FriendNetId) const
{
	UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] CreateSteamAvatarTexture"))
	UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] Entry - FriendNetId Type: %s, IsValid: %d"), 
		*FriendNetId.GetType().ToString(), FriendNetId.IsValid());

	if (FriendNetId.GetType() != STEAM_SUBSYSTEM)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] Not a Steam ID, returning nullptr. Type was: %s"), 
			*FriendNetId.GetType().ToString());
		return nullptr;
	}

	UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] Creating BPUniqueNetId wrapper..."));
	FBPUniqueNetId BpUniqueNetId;
	BpUniqueNetId.SetUniqueNetId(&FriendNetId);

	UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] BPUniqueNetId created. IsValid: %d"), 
		BpUniqueNetId.IsValid());

	EBlueprintAsyncResultSwitch Result = EBlueprintAsyncResultSwitch::OnFailure;
	UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] Calling GetSteamFriendAvatar..."));
	
	UTexture2D* SteamAvatar = UAdvancedSteamFriendsLibrary::GetSteamFriendAvatar(
		BpUniqueNetId,
		Result,
		SteamAvatarSize::SteamAvatar_Medium);

	UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] GetSteamFriendAvatar returned. Result: %d, Avatar: %s"), 
		(int32)Result, SteamAvatar ? *SteamAvatar->GetName() : TEXT("nullptr"));

	if (Result == EBlueprintAsyncResultSwitch::OnSuccess)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] Success - returning valid avatar"));
		return SteamAvatar;
	}
	else if (Result == EBlueprintAsyncResultSwitch::AsyncLoading)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] Avatar is async loading - returning nullptr for now"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[CreateSteamAvatar] Failure - returning nullptr"));
	}

	return nullptr;
}
