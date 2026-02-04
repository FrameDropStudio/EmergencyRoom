#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EMRHubGameMode.generated.h"

class AEMRPatient;
class UEMRNightShiftDefinition;
class AEMRNightShiftGameState;
class UEMRRunProgressionSubsystem;
class UEMRRunRulesSubsystem;
class UEMRPatientPoolSubsystem;
class AEMRPlayerController;
class UWorld;
class UEMRLobbyCharacterCatalog;
class AEMRHubGameState;
class AEMRHubPlayerSlot;
class AController;
class APlayerState;

/**
 * GameMode used in the Hub level to manage the run loop (cycle setup, mission selection,
 * travel to NightShift levels).
 */
UCLASS()
class LOD_API AEMRHubGameMode : public AGameModeBase
{
        GENERATED_BODY()

public:
    AEMRHubGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void BeginPlay() override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void HandleSeamlessTravelPlayer(AController*& C) override;
    virtual void Logout(AController* Exiting) override;

    /** Ask the GameMode to start a NightShift using the selected definition. */
    UFUNCTION(BlueprintCallable, Category="EMR|Server")
    void StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift);

    virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;

protected:
    AEMRNightShiftGameState* GetNightShiftGameState() const;
    UEMRRunProgressionSubsystem* GetRunProgressionSubsystem() const;
    UEMRRunRulesSubsystem* GetRunRulesSubsystem() const;
    void SyncRunStateToSubsystem();
    UClass* ResolvePlayerStateClass() const;

    void StartNewRun();
    void SetupCycle(int32 CycleIndex);

    /** Build the list of available NightShifts for the next selection in the hub. */
    void PrepareNextNightShiftSelection();

    void StartNightShift(UEMRNightShiftDefinition* NightShiftDefinition);
    bool TravelToNightShiftLevel(UEMRNightShiftDefinition* NightShiftDefinition);
    void NotifyControllersOfPendingTravel(const FString& TravelURL);

    void HandleRestoredRunState();

    void HandleHubSlotRegistered(AEMRHubPlayerSlot* SlotActor);
    void AssignSlotsForExistingPlayers();
    void RemovePendingPlayerState(APlayerState* PlayerState);
    void TryAssignPendingPlayers();

    AEMRHubGameState* GetHubGameState() const;

    /*-------------------------------------------------
        Data & configuration
    --------------------------------------------------*/

    /** Pool of NightShift definitions (contracts) that can be offered to the players in the hub. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    TArray<TSoftObjectPtr<UEMRNightShiftDefinition>> NightShiftDefinitionsPool;

    /** Hub offers this many NightShifts per selection. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    int32 NightShiftsOfferedPerSelection = 3;

	
    /** Avoid immediately re-offering the same NightShifts between two consecutive selections. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Config")
    bool bAvoidRepeatingLastSelection = true;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Players")
    TSoftObjectPtr<UEMRLobbyCharacterCatalog> PlayerCharacterCatalog;

private:
    const UEMRLobbyCharacterCatalog* GetPlayerCharacterCatalog() const;

    /** Cache of the last NightShift selection (not replicated). Used to avoid immediate re-rolls. */
    TArray<TWeakObjectPtr<UEMRNightShiftDefinition>> LastNightShiftSelection;

    UPROPERTY()
    TArray<TWeakObjectPtr<APlayerState>> PendingPlayerStates;

    UPROPERTY()
    mutable TWeakObjectPtr<UEMRRunRulesSubsystem> RunRulesSubsystem;

    UPROPERTY()
    mutable TWeakObjectPtr<const UEMRLobbyCharacterCatalog> CachedPlayerCharacterCatalog;
};

