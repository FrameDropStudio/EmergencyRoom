
#include "Subsystems/EMRSubsystemConfig.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Data/EMRSpecialEventDefinition.h"
#include "Data/EMRToiletConfig.h"


FPrimaryAssetId UEMRSubsystemConfig::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(GetSubsystemConfigAssetType(), GetFName());
}


FPrimaryAssetType UEMRSubsystemConfig::GetSubsystemConfigAssetType()
{
	return FPrimaryAssetType("SubsystemConfig");
}


const UEMRDifficultyTuningData* UEMRSubsystemConfig::GetDifficultyTuning() const
{
    PreloadRuntimeAssets();
    return CachedDifficultyTuningAsset.Get();
}

const UEMRToiletConfig* UEMRSubsystemConfig::GetToiletConfig() const
{
    return ToiletConfig.LoadSynchronous();
}

void UEMRSubsystemConfig::PreloadRuntimeAssets() const
{
    if (bRuntimeAssetsPreloaded)
    {
        return;
    }

    CachedDifficultyTuningAsset = DifficultyTuning.LoadSynchronous();

    CachedSpecialEventDefinitions.Reset();
    CachedSpecialEventDefinitions.Reserve(SpecialEventDefinitions.Num());
    for (const TSoftObjectPtr<UEMRSpecialEventDefinition>& DefinitionPtr : SpecialEventDefinitions)
    {
        if (const UEMRSpecialEventDefinition* Definition = DefinitionPtr.LoadSynchronous())
        {
            CachedSpecialEventDefinitions.Add(Definition);
        }
    }

    bRuntimeAssetsPreloaded = true;
}

void UEMRSubsystemConfig::GetSpecialEventDefinitions(TArray<const UEMRSpecialEventDefinition*>& OutSpecialEventDefinitions) const
{
    PreloadRuntimeAssets();

    for (const TWeakObjectPtr<const UEMRSpecialEventDefinition>& DefinitionPtr : CachedSpecialEventDefinitions)
    {
        if (const UEMRSpecialEventDefinition* Definition = DefinitionPtr.Get())
        {
            OutSpecialEventDefinitions.AddUnique(Definition);
        }
    }
}
