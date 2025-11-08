// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRPlayerSystemGenerics.h"


FPrimaryAssetId UEMRPlayerSystemGenerics::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(GetPlayerSystemGenericsAssetType(), GetFName());
}


FPrimaryAssetType UEMRPlayerSystemGenerics::GetPlayerSystemGenericsAssetType()
{
	return FPrimaryAssetType("PlayerSystemGenerics");
}
