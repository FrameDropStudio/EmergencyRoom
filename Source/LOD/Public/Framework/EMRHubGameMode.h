#pragma once

#include "CoreMinimal.h"
#include "Framework/EMRGameMode.h"
#include "EMRHubGameMode.generated.h"

/**
 * GameMode used in the Hub level. It relies on the run progression subsystem to persist
 * the run state across level travels and uses AEMRHubGameState for hub-specific replication.
 */
UCLASS()
class LOD_API AEMRHubGameMode : public AEMRGameMode
{
    GENERATED_BODY()

public:
    AEMRHubGameMode();

    virtual void BeginPlay() override;

    virtual void Server_StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift) override;
};
