// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/Patient/EMRPatientData.h"

#include "Engine/DataTable.h"

FPrimaryAssetId UEMRPatientData::GetPrimaryAssetId() const
{
        return FPrimaryAssetId(GetPatientAssetType(), GetFName());
}


FPrimaryAssetType UEMRPatientData::GetPatientAssetType()
{
        return FPrimaryAssetType("Patient");
}



TArray<FEMRAttributeValue> UEMRPatientData::GetDefaultVitalStats() const
{
        if (PatientAttributesRow.IsNull() || !PatientAttributesRow.IsValid() || PatientAttributesRow.RowName.IsNone())
        {
                return InitialVitalStats;
        }

        static const FString Context(TEXT("PatientAttributesRow"));
        if (const FPatientAttributeRow* Row = PatientAttributesRow.GetRow<FPatientAttributeRow>(Context))
        {
                return Row->Attributes;
        }

        UE_LOG(LogTemp, Warning, TEXT("[EMRPatientData] Failed to resolve PatientAttributesRow '%s' on '%s'"),
                *PatientAttributesRow.RowName.ToString(), *GetName());
        return InitialVitalStats;
}


