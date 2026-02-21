#include "Data/EMRDifficultyTuningData.h"

FPrimaryAssetId UEMRDifficultyTuningData::GetPrimaryAssetId() const
{
    return FPrimaryAssetId(GetDifficultyTuningAssetType(), GetFName());
}

FPrimaryAssetType UEMRDifficultyTuningData::GetDifficultyTuningAssetType()
{
    return FPrimaryAssetType(TEXT("DifficultyTuning"));
}

int32 UEMRDifficultyTuningData::GetMaxTreatmentBedUpgradeCountForNightShift(const UEMRNightShiftDefinition* NightShiftDefinition) const
{
    if (!NightShiftDefinition)
    {
        return 0;
    }

    const FSoftObjectPath SelectedHospitalLevelPath = NightShiftDefinition->HospitalLevel.ToSoftObjectPath();
    if (!SelectedHospitalLevelPath.IsValid())
    {
        return 0;
    }

    for (const FEMRTreatmentBedUpgradeMapCapacity& Entry : TreatmentBedUpgradeMapCapacities)
    {
        if (Entry.HospitalLevel.ToSoftObjectPath() == SelectedHospitalLevelPath)
        {
            return FMath::Max(Entry.MaxTreatmentBedUpgradeCount, 0);
        }
    }

    return 0;
}

