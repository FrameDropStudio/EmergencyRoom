#include "Framework/EMRGameInstance.h"

#include "Framework/EMRAssetManager.h"

void UEMRGameInstance::Init()
{
    Super::Init();

    LoadCorePrimaryAssets();
}

void UEMRGameInstance::Shutdown()
{
    Super::Shutdown();
}

void UEMRGameInstance::LoadCorePrimaryAssets()
{
    if (bHasLoadedCoreAssets)
    {
        return;
    }

    UEMRAssetManager& AssetManager = UEMRAssetManager::Get();
    AssetManager.LoadPatients(FStreamableDelegate());
    AssetManager.LoadShopItems(FStreamableDelegate());
    AssetManager.LoadEconomySystemGenerics(FStreamableDelegate());
    AssetManager.LoadRunRulesData(FStreamableDelegate());
    AssetManager.LoadSubsystemConfig(FStreamableDelegate());

    bHasLoadedCoreAssets = true;
}

