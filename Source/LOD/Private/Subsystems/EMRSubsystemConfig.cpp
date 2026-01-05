
#include "Subsystems/EMRSubsystemConfig.h"
#include "Data/EMRDifficultyTuningData.h"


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
