#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DEPRECTAEDEMRLobbyGameMode.generated.h"

class ADEPRECTAEDEMRLobbyGameState;
class UDEPRECTAEDEMRSessionSubsystem;

UCLASS()
class LOD_API ADEPRECTAEDEMRLobbyGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ADEPRECTAEDEMRLobbyGameMode();

    /** Called by the host to start the match and travel to the hub map. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void AttemptStartGame();

    /** Map path to travel to when the host starts the session. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Lobby")
    FString HubMapPath;

protected:
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;

private:
    bool AreAllPlayersReady() const;
    void TravelToHub();
};
