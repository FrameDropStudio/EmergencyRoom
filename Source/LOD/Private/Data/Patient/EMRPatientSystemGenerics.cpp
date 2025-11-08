// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRPatientSystemGenerics.h"

FPrimaryAssetId UEMRPatientSystemGenerics::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(GetPatientSystemGenericsAssetType(), GetFName());
}


FPrimaryAssetType UEMRPatientSystemGenerics::GetPatientSystemGenericsAssetType()
{
	return FPrimaryAssetType("PatientSystemGenerics");
}
