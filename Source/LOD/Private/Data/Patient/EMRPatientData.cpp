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



