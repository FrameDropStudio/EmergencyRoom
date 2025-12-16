#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "GauntletTestController.h"
#include "EMRGauntletController.generated.h"

/**
 * Minimal Gauntlet test controller that coordinates high-level run flow.
 * It issues exec commands to server/clients to move through hub and NightShift maps.
 */
UCLASS()
class LOD_API UEMRGauntletController : public UGauntletTestController
{
    GENERATED_BODY()

public:
    UEMRGauntletController();

    virtual bool IsCompatible() const override { return true; }
    virtual void OnClientStarted(uint32 ClientId) override;
    virtual void TickTest(float DeltaTime) override;

private:
    bool bIssuedSelection;
    bool bRequestedFinish;
};
#endif
