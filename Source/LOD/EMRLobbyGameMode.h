#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EMRLobbyGameMode.generated.h"

class AEMRLobbyGameState;
class UEMRSessionSubsystem;

UCLASS()
class LOD_API AEMRLobbyGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AEMRLobbyGameMode();

    /** Called by the host to start the match and travel to the hub map. */
    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void AttemptStartGame();

    /** Map path to travel to when the host starts the session. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Lobby")
    FString HubMapPath;

protected:
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual bool ShouldUseSeamlessTravel() const override;

private:
    bool AreAllPlayersReady() const;
    void TravelToHub();
};
