#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EMRTestDriverSubsystem.generated.h"

class AEMRHubGameMode;
class AEMRNightShiftGameMode;
class AEMRNightShiftGameState;
class UEMRNightShiftDefinition;

/**
 * Helper subsystem exposing exec commands that allow automation (Gauntlet/Functional tests)
 * to drive the run loop without UI input. Commands are intentionally no-op in shipping builds.
 */
UCLASS()
class LOD_API UEMRTestDriverSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    /** Force the hub to start a NightShift using the selection index currently published by the GameState. */
    UFUNCTION(Exec)
    void EMR_Test_SelectNightShiftByIndex(int32 OfferIndex);

    /** Finish the current NightShift immediately, computing and publishing a summary before travelling back to the hub. */
    UFUNCTION(Exec)
    void EMR_Test_FinishNightShift();

    /** Apply a reputation penalty to simulate patient abandon and test failure flow. */
    UFUNCTION(Exec)
    void EMR_Test_ForceReputationDrop(float ReputationDelta = 10.f);

    /** Log run progression state for diagnostics. */
    UFUNCTION(Exec)
    void EMR_Test_LogRunState();

private:
    bool IsAutomationAllowed(const UWorld* World) const;
    AEMRHubGameMode* GetHubGameMode() const;
    AEMRNightShiftGameMode* GetNightShiftGameMode() const;
    AEMRNightShiftGameState* GetRunGameState(const UWorld* World) const;
    UEMRNightShiftDefinition* GetNightShiftDefinitionFromOffer(AEMRNightShiftGameState* GameState, int32 OfferIndex) const;
};
