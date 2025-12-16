#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EMRTestBotComponent.generated.h"

class AEMRPatient;
class AEMRPlayerController;
class AEMRNightShiftGameState;
class UEMRNightShiftDefinition;

/**
 * Lightweight automation driver that mimics basic player actions when the -TestBots flag is provided.
 * Runs only on local controllers to avoid double-driving inputs across server/client.
 */
UCLASS(ClassGroup=(Automation), meta=(BlueprintSpawnableComponent))
class LOD_API UEMRTestBotComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UEMRTestBotComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    void DriveHubSelection();
    void DriveNightShiftActions();
    AEMRPatient* FindNextPatient() const;

    UPROPERTY()
    AEMRPlayerController* CachedController;

    float TimeSinceLastAction;
    bool bHasSelectedNightShift;
};
