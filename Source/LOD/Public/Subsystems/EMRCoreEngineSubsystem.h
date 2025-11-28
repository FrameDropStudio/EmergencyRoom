#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "EMRCoreEngineSubsystem.generated.h"

/**
 * Engine-level subsystem that preloads essential primary assets before any GameInstance subsystems.
 */
UCLASS()
class LOD_API UEMRCoreEngineSubsystem : public UEngineSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
    void LoadCorePrimaryAssets();

    bool bHasLoadedCoreAssets = false;
};
