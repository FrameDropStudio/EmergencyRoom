#pragma once

#include "CoreMinimal.h"
#include "BlueprintDataDefinitions.h"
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
	UTexture2D* GetFriendPortraitTexture() const { return FriendPortraitTexture; }
	const FName& GetFriendId() const { return FriendId; }
	const FBPUniqueNetId& GetFriendUniqueNetId() const { return FriendUniqueNetId; }

	void SetFriendName(const FText& InFriendName);
	void SetFriendPortrait(const TSoftObjectPtr<UTexture2D>& InFriendPortrait);
	void SetFriendPortraitTexture(UTexture2D* InFriendPortraitTexture);
	void SetFriendId(const FName& InFriendId);
	void SetFriendUniqueNetId(const FBPUniqueNetId& InFriendUniqueNetId);
	void SetFriendData(const FName& InFriendId, const FText& InFriendName, const TSoftObjectPtr<UTexture2D>& InFriendPortrait);

protected:
	virtual void OnDataObjectInitialized() override;

private:
	FName FriendId;
	FText FriendName;
	TSoftObjectPtr<UTexture2D> FriendPortrait;
	FBPUniqueNetId FriendUniqueNetId;
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> FriendPortraitTexture;
};
