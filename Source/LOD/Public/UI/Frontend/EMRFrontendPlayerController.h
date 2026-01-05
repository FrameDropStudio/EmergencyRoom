// 

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EMRFrontendPlayerController.generated.h"

enum class ELobbyInviteJoinResult : uint8;

/**
 * 
 */
UCLASS()
class LOD_API AEMRFrontendPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void OnPossess(APawn* InPawn) override;

	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void ToggleLobbyReady();

	UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
	void RequestJoinLobbyByInviteCode(const FString& Code);

	UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
	void RequestRegenerateLobbyInviteCode();

private:
	UFUNCTION(Server, Reliable)
	void Server_RegenerateLobbyInviteCode();

	void HandleInviteJoinResult(enum class ELobbyInviteJoinResult Result);
};
