// 

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EMRFrontendLobbyPlayerController.generated.h"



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
};
