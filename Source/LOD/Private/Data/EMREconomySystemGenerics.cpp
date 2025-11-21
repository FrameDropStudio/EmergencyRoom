// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/EMREconomySystemGenerics.h"

FPrimaryAssetId UEMREconomySystemGenerics::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(GetEconomySystemGenericsAssetType(), GetFName());
}


FPrimaryAssetType UEMREconomySystemGenerics::GetEconomySystemGenericsAssetType()
{
	return FPrimaryAssetType("EconomySystemGenerics");
}
