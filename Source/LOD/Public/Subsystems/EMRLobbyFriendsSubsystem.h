#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "EMRLobbyFriendsSubsystem.generated.h"

class UEMRListDataObjectLobbyFriend;
struct FBPUniqueNetId;
class APlayerController;

DECLARE_MULTICAST_DELEGATE(FOnLobbyFriendsListUpdated);

UCLASS(Config = Game)
class LOD_API UEMRLobbyFriendsSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Lobby|Friends")
	void RequestFriendsList(APlayerController* OwningPC);

	UFUNCTION(BlueprintCallable, Category = "Lobby|Friends")
	bool SendLobbyInvite(const FBPUniqueNetId& FriendId, APlayerController* OwningPC);

	const TArray<UEMRListDataObjectLobbyFriend*>& GetFriendListItems() const;

	FOnLobbyFriendsListUpdated OnFriendsListUpdated;

private:
	FName GetLobbySessionName() const;
	void HandleReadFriendsListComplete(int32 LocalUserNum, bool bWasSuccessful, const FString& ListName, const FString& ErrorStr);
	void BuildFriendItems(const TArray<TSharedRef<class FOnlineFriend>>& Friends);

	UPROPERTY(Config)
	FName LobbySessionName;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UEMRListDataObjectLobbyFriend>> CachedFriendItems;

	UPROPERTY(Transient)
	TArray<UEMRListDataObjectLobbyFriend*> CachedFriendItemsView;
};
