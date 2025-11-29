#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EMRLobbyPlayerController.generated.h"

class AEMRLobbyGameMode;
class AEMRLobbyPlayerState;

UCLASS()
class LOD_API AEMRLobbyPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UFUNCTION(Server, Reliable)
    void ServerSetReadyState(bool bIsReady);

    UFUNCTION(Server, Reliable)
    void ServerRequestStartMatch();

protected:
    virtual void BeginPlayingState() override;
};
