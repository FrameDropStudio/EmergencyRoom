#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "EMRLobbyGameState.generated.h"

class AEMRLobbyPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLobbyReadinessChanged, int32, ReadyPlayers, int32, TotalPlayers);

UCLASS()
class LOD_API AEMRLobbyGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    AEMRLobbyGameState();

    UFUNCTION(BlueprintPure, Category = "EMR|Lobby")
    int32 GetReadyPlayerCount() const { return ReadyPlayerCount; }

    UFUNCTION(BlueprintPure, Category = "EMR|Lobby")
    int32 GetConnectedPlayerCount() const { return ConnectedPlayers; }

    UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby")
    FOnLobbyReadinessChanged OnLobbyReadinessChanged;

	UFUNCTION()
    void HandlePlayerReadyStateChanged(AEMRLobbyPlayerState* PlayerState);

	UFUNCTION()
    void HandlePlayerAdded(APlayerState* PlayerState);

	UFUNCTION()
    void HandlePlayerRemoved(APlayerState* PlayerState);

protected:
    UPROPERTY(ReplicatedUsing = OnRep_LobbyCounts)
    int32 ReadyPlayerCount;

    UPROPERTY(ReplicatedUsing = OnRep_LobbyCounts)
    int32 ConnectedPlayers;

    UFUNCTION()
    void OnRep_LobbyCounts();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
