#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EMRLobbyGameMode.generated.h"

class AEMRLobbyGameState;

UCLASS()
class LOD_API AEMRLobbyGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AEMRLobbyGameMode();

    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;

private:
    AEMRLobbyGameState* GetLobbyGameState() const;
};
