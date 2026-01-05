#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EMRLobbyGameMode.generated.h"

class AEMRLobbyGameState;
class AEMRLobbyPlayerSlot;
class APlayerState;

UCLASS()
class LOD_API AEMRLobbyGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AEMRLobbyGameMode();

    virtual void BeginPlay() override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;

private:
    void HandleLobbySlotRegistered(AEMRLobbyPlayerSlot* SlotActor);
    void RemovePendingPlayerState(APlayerState* PlayerState);
    void TryAssignPendingPlayers();

    UPROPERTY()
    TArray<TWeakObjectPtr<APlayerState>> PendingPlayerStates;

    AEMRLobbyGameState* GetLobbyGameState() const;
};
