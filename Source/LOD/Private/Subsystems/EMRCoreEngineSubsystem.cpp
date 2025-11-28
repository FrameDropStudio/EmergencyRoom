#include "Subsystems/EMRCoreEngineSubsystem.h"

#include "Framework/EMRAssetManager.h"

void UEMRCoreEngineSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    LoadCorePrimaryAssets();
}

void UEMRCoreEngineSubsystem::LoadCorePrimaryAssets()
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
