#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "EMRGameInstance.generated.h"

UCLASS()
class LOD_API UEMRGameInstance : public UGameInstance
{
    GENERATED_BODY()

public:
    virtual void Init() override;
    virtual void Shutdown() override;

private:
    void LoadCorePrimaryAssets();

    bool bHasLoadedCoreAssets = false;
};

