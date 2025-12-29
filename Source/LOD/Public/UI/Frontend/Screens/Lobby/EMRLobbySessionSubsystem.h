#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineFriendsInterface.h"
#include "Templates/SharedPointer.h"
#include "EMRLobbySessionSubsystem.generated.h"

struct FBPUniqueNetId;
class UEMRFrontendLobbyFriendList;
class UEMRListDataObjectLobbyFriend;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLobbyFriendsUpdated, const TArray<UEMRListDataObjectLobbyFriend*>&, FriendList);

/**
 * Lightweight lobby subsystem focused on reading the Online Friends list and keeping the lobby UI in sync.
 */
UCLASS()
class LOD_API UEMRLobbySessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
	void RefreshFriendsList();
	
	const TArray<TObjectPtr<UEMRListDataObjectLobbyFriend>>& GetCachedFriendList() const { return CachedFriendData; }

	UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby")
	FOnLobbyFriendsUpdated OnLobbyFriendsUpdated;

private:
	UFUNCTION()
	void HandleReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr);

	UFUNCTION()
	void HandleFriendsListChanged();

	void RebuildFriendData(const TArray<TSharedRef<FOnlineFriend>>& Friends);
	int32 GetLocalUserNum() const;
	IOnlineFriendsPtr GetFriendsInterface() const;
	UTexture2D* CreateSteamAvatarTexture(const FUniqueNetId& FriendNetId) const;
	FText ResolveSteamFriendName(const FUniqueNetId& FriendNetId, const FString& FallbackName) const;
	bool IsSteamNetId(const FUniqueNetId& FriendNetId) const;
	bool TryBuildSteamUniqueNetId(const FUniqueNetId& FriendNetId, FBPUniqueNetId& OutUniqueNetId) const;
	void QueueSteamInfoRefresh();

	TArray<TObjectPtr<UEMRListDataObjectLobbyFriend>> CachedFriendData;
	TWeakObjectPtr<UEMRFrontendLobbyFriendList> BoundFriendListWidget;
	FDelegateHandle FriendsListChangedHandle;
	FDelegateHandle ReadFriendsListHandle; // reserved (not used in UE5.7 path)
	FTimerHandle SteamInfoRefreshHandle;
	bool bPendingSteamInfoRefresh = false;
	bool bTextFilteringReady = false;
};
