
#include "Subsystems/EMRSubsystemConfig.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Data/EMRSpecialEventDefinition.h"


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
	return DifficultyTuning.LoadSynchronous(); 
}

void UEMRSubsystemConfig::GetSpecialEventDefinitions(TArray<const UEMRSpecialEventDefinition*>& OutSpecialEventDefinitions) const
{
    for (const TSoftObjectPtr<UEMRSpecialEventDefinition>& DefinitionPtr : SpecialEventDefinitions)
    {
        if (const UEMRSpecialEventDefinition* Definition = DefinitionPtr.LoadSynchronous())
        {
            OutSpecialEventDefinitions.AddUnique(Definition);
        }
    }
}
