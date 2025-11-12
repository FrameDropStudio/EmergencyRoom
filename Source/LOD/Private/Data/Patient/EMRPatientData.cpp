// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRPatientData.h"


FPrimaryAssetId UEMRPatientData::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(GetPatientAssetType(), GetFName());
}


FPrimaryAssetType UEMRPatientData::GetPatientAssetType()
{
	return FPrimaryAssetType("Patient");
}


TSubclassOf<UGameplayEffect> UEMRPatientData::GetPhaseEffect(FGameplayTag PhaseTag) const
{
	const TSubclassOf<UGameplayEffect>* Effect = PhaseEffectsMap.Find(PhaseTag);
	return Effect ? *Effect : nullptr;
}


TSubclassOf<UGameplayEffect> UEMRPatientData::GetQueueEffect(FGameplayTag QueueTag) const
{
	const TSubclassOf<UGameplayEffect>* Effect = QueueEffectsMap.Find(QueueTag);
	return Effect ? *Effect : nullptr;
}
