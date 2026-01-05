// 

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EMRFrontendLobbyPlayerController.generated.h"

enum class ELobbyInviteJoinResult : uint8;

/**
 * 
 */
UCLASS()
class LOD_API AEMRFrontendLobbyPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void AcknowledgePossession(class APawn* P) override;

	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void ToggleLobbyReady();

	UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
	void RequestJoinLobbyByInviteCode(const FString& Code);

	UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
	void RequestRegenerateLobbyInviteCode();

	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void RequestStartGame();

private:
	UFUNCTION(Server, Reliable)
	void Server_RegenerateLobbyInviteCode();

	UFUNCTION(Server, Reliable)
	void Server_RequestStartGame();

	void HandleInviteJoinResult(ELobbyInviteJoinResult Result);
};
