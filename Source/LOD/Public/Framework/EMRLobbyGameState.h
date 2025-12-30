#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "EMRLobbyGameState.generated.h"

class AEMRLobbyPlayerSlot;
class APlayerState;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLobbySlotRegistered, AEMRLobbyPlayerSlot*);

UCLASS()
class LOD_API AEMRLobbyGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    AEMRLobbyGameState();

    virtual void BeginPlay() override;

    FOnLobbySlotRegistered OnLobbySlotRegistered;

    void RegisterLobbySlot(AEMRLobbyPlayerSlot* SlotActor);
    void UnregisterLobbySlot(AEMRLobbyPlayerSlot* SlotActor);

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    bool AssignSlotToPlayer(APlayerState* PlayerState);

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    bool ClearSlotForPlayer(APlayerState* PlayerState);

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    AEMRLobbyPlayerSlot* FindSlotForPlayer(APlayerState* PlayerState) const;

    UFUNCTION(BlueprintCallable, Category = "Lobby")
    int32 GetRegisteredSlotCount() const;

private:
    void RebuildSlotCache();
    void SortSlotCache();

    UPROPERTY()
    TArray<TWeakObjectPtr<AEMRLobbyPlayerSlot>> LobbySlots;
};
