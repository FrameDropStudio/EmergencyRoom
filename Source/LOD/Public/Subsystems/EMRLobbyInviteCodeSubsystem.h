#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "EMRLobbyInviteCodeSubsystem.generated.h"

class APlayerController;

UENUM(BlueprintType)
enum class ELobbyInviteJoinResult : uint8
{
	Success,
	NotFound,
	InvalidCode,
	SearchFailed,
	JoinFailed
};

UCLASS(Config = Game)
class LOD_API UEMRLobbyInviteCodeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static const FName LobbyInviteCodeSessionKey;

	UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
	FString GenerateInviteCode(int32 Length = 5) const;

	UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
	bool IsInviteCodeValid(const FString& Code) const;

	UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
	bool UpdateSessionInviteCode(const FString& Code);

	UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
	void FindAndJoinSessionByInviteCode(const FString& Code, APlayerController* PlayerController);

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnInviteJoinResult, ELobbyInviteJoinResult);
	FOnInviteJoinResult OnInviteJoinResult;

private:
	void StartFindSessions(const FString& Code, APlayerController* PlayerController);
	void HandleDestroySessionComplete(FName SessionName, bool bWasSuccessful);
	void HandleFindSessionsComplete(bool bWasSuccessful);
	void HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	FName GetLobbySessionName() const;

	UPROPERTY(Config)
	FName LobbySessionName;

	TSharedPtr<class FOnlineSessionSearch> InviteCodeSearch;
	FDelegateHandle DestroySessionCompleteHandle;
	FDelegateHandle FindSessionsCompleteHandle;
	FDelegateHandle JoinSessionCompleteHandle;
	TWeakObjectPtr<APlayerController> PendingJoinPlayerController;
	FString PendingInviteCode;
};
