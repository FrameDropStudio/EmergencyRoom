#include "EMRLobbySessionSubsystem.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "UI/Frontend/Data/EMRListDataObjectLobbyFriend.h"
#include "AdvancedSteamFriendsLibrary.h"
#include "BlueprintDataDefinitions.h"
#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyFriendList.h"
#include "UI/Frontend/Utils/DebugHelper.h"
#include "Engine/Texture2D.h"
#include "TimerManager.h"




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

	bTextFilteringReady = UAdvancedSteamFriendsLibrary::InitTextFiltering();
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
	bPendingSteamInfoRefresh = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SteamInfoRefreshHandle);
	}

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
	bool bHasPendingSteamInfo = false;

	for (const TSharedRef<FOnlineFriend>& Friend : Friends)
	{
		const FUniqueNetId& FriendNetId = *Friend->GetUserId();
		FBPUniqueNetId BpUniqueNetId;
		const bool bHasSteamUniqueNetId = TryBuildSteamUniqueNetId(FriendNetId, BpUniqueNetId);
		if (bHasSteamUniqueNetId)
		{
			UAdvancedSteamFriendsLibrary::RequestSteamFriendInfo(BpUniqueNetId);
		}
		UEMRListDataObjectLobbyFriend* FriendData = NewObject<UEMRListDataObjectLobbyFriend>(this);

		const FString FriendIdString = FriendNetId.ToString();
		const FString FallbackName = Friend->GetDisplayName();
		const FText FriendName = ResolveSteamFriendName(FriendNetId, FallbackName);

		FriendData->SetFriendData(
			FName(FriendIdString),
			FriendName,
			TSoftObjectPtr<UTexture2D>());
		if (bHasSteamUniqueNetId)
		{
			FriendData->SetFriendUniqueNetId(BpUniqueNetId);
		}
		
		UTexture2D* SteamAvatar = CreateSteamAvatarTexture(FriendNetId);
		if (!SteamAvatar && IsSteamNetId(FriendNetId))
		{
			bHasPendingSteamInfo = true;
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

	if (bHasPendingSteamInfo)
	{
		QueueSteamInfoRefresh();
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
	FBPUniqueNetId BpUniqueNetId;
	if (!TryBuildSteamUniqueNetId(FriendNetId, BpUniqueNetId))
	{
		return nullptr;
	}

	EBlueprintAsyncResultSwitch Result = EBlueprintAsyncResultSwitch::OnFailure;
	
	UTexture2D* SteamAvatar = UAdvancedSteamFriendsLibrary::GetSteamFriendAvatar(
		BpUniqueNetId,
		Result,
		SteamAvatarSize::SteamAvatar_Medium);

	if (Result == EBlueprintAsyncResultSwitch::OnSuccess)
	{
		return SteamAvatar;
	}

	return nullptr;
}

FText UEMRLobbySessionSubsystem::ResolveSteamFriendName(const FUniqueNetId& FriendNetId, const FString& FallbackName) const
{
	FBPUniqueNetId BpUniqueNetId;
	if (!TryBuildSteamUniqueNetId(FriendNetId, BpUniqueNetId))
	{
		return FText::FromString(FallbackName);
	}

	FString PersonaName = UAdvancedSteamFriendsLibrary::GetSteamPersonaName(BpUniqueNetId);
	if (PersonaName.IsEmpty())
	{
		PersonaName = FallbackName;
	}

	if (bTextFilteringReady)
	{
		FString FilteredText;
		if (UAdvancedSteamFriendsLibrary::FilterText(PersonaName, EBPTextFilteringContext::FContext_Name, BpUniqueNetId, FilteredText))
		{
			PersonaName = FilteredText;
		}
	}

	return FText::FromString(PersonaName);
}

bool UEMRLobbySessionSubsystem::IsSteamNetId(const FUniqueNetId& FriendNetId) const
{
	return FriendNetId.GetType() == STEAM_SUBSYSTEM;
}

bool UEMRLobbySessionSubsystem::TryBuildSteamUniqueNetId(const FUniqueNetId& FriendNetId, FBPUniqueNetId& OutUniqueNetId) const
{
	if (!IsSteamNetId(FriendNetId) || !FriendNetId.IsValid())
	{
		return false;
	}

	OutUniqueNetId.SetUniqueNetId(&FriendNetId);
	return OutUniqueNetId.IsValid();
}

void UEMRLobbySessionSubsystem::QueueSteamInfoRefresh()
{
	if (bPendingSteamInfoRefresh)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		bPendingSteamInfoRefresh = true;
		World->GetTimerManager().SetTimer(
			SteamInfoRefreshHandle,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				bPendingSteamInfoRefresh = false;
				RefreshFriendsList();
			}),
			1.0f,
			false);
	}
}
