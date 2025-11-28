#pragma once

#include "CoreMinimal.h"
#include "Framework/EMRNightShiftGameState.h"
#include "EMRHubGameState.generated.h"

/**
 * Hub-specific GameState that reuses the team ASC + cycle tracking from AEMRNightShiftGameState.
 * Keeps the same replicated data so the UI can remain consistent between Hub and NightShift.
 */
UCLASS()
class LOD_API AEMRHubGameState : public AEMRNightShiftGameState
{
    GENERATED_BODY()

public:
    AEMRHubGameState();
};
