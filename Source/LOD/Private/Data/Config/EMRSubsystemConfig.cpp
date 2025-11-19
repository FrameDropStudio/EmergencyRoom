#include "Data/Config/EMRSubsystemConfig.h"


FPrimaryAssetId UEMRSubsystemConfig::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(GetSubsystemConfigAssetType(), GetFName());
}


FPrimaryAssetType UEMRSubsystemConfig::GetSubsystemConfigAssetType()
{
	return FPrimaryAssetType("SubsystemConfig");
}
