#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Data/EMRListDataObjectBase.h"
#include "EMRListDataObjectLobbyFriend.generated.h"

class UTexture2D;
/**
 * 
 */
UCLASS()
class LOD_API UEMRListDataObjectLobbyFriend : public UEMRListDataObjectBase
{
	GENERATED_BODY()

public:
	const FText& GetFriendName() const { return FriendName; }
	const TSoftObjectPtr<UTexture2D>& GetFriendPortrait() const { return FriendPortrait; }
	const FName& GetFriendId() const { return FriendId; }

	void SetFriendName(const FText& InFriendName);
	void SetFriendPortrait(const TSoftObjectPtr<UTexture2D>& InFriendPortrait);
	void SetFriendId(const FName& InFriendId);
	void SetFriendData(const FName& InFriendId, const FText& InFriendName, const TSoftObjectPtr<UTexture2D>& InFriendPortrait);

protected:
	virtual void OnDataObjectInitialized() override;

private:
	FName FriendId;
	FText FriendName;
	TSoftObjectPtr<UTexture2D> FriendPortrait;
};
