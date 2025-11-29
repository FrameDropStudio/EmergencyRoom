#include "Data/EMRDifficultyTuningData.h"

FPrimaryAssetId UEMRDifficultyTuningData::GetPrimaryAssetId() const
{
    return FPrimaryAssetId(GetDifficultyTuningAssetType(), GetFName());
}

FPrimaryAssetType UEMRDifficultyTuningData::GetDifficultyTuningAssetType()
{
    return FPrimaryAssetType(TEXT("DifficultyTuning"));
}

