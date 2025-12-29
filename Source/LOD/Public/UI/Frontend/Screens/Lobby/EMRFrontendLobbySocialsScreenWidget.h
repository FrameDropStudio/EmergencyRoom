#pragma once

#include "CoreMinimal.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRFrontendLobbySocialsScreenWidget.generated.h"

class UEMRFrontendLobbyFriendList;
class UEMRListDataObjectLobbyFriend;
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRFrontendLobbySocialsScreenWidget : public UEMRFrontendCommonActivatableWidgetBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void SetFriendListItems(const TArray<UEMRListDataObjectLobbyFriend*>& InFriendListItems);

protected:
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void HandleLobbyFriendsUpdated(const TArray<UEMRListDataObjectLobbyFriend*>& FriendList);

	//***** Bound Widgets *****//
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEMRFrontendLobbyFriendList> CommonListView_FriendList;
	//***** Bound Widgets *****//

	UPROPERTY()
	TObjectPtr<class UEMRLobbySessionSubsystem> LobbySessionSubsystem;
};
