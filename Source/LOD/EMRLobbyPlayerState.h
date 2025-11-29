#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "EMRLobbyPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLobbyReadyStateChanged, bool, bIsReady);

UCLASS()
class LOD_API AEMRLobbyPlayerState : public APlayerState
{
    GENERATED_BODY()

public:
    AEMRLobbyPlayerState();

    UFUNCTION(BlueprintCallable, Category = "EMR|Lobby")
    void SetIsReady(bool bNewReady);

    UFUNCTION(BlueprintPure, Category = "EMR|Lobby")
    bool IsReady() const { return bReady; }

    /** Called on both server and clients when the ready flag changes. */
    UPROPERTY(BlueprintAssignable, Category = "EMR|Lobby")
    FOnLobbyReadyStateChanged OnReadyStateChanged;

protected:
    UPROPERTY(ReplicatedUsing = OnRep_ReadyState)
    bool bReady;

    UFUNCTION()
    void OnRep_ReadyState();

    // AActor
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
