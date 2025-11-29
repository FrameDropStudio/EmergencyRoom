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
        if (!PatientAttributesTable)
        {
                return InitialVitalStats;
        }

        static const FString Context(TEXT("PatientAttributesTable"));
        TArray<FEMRAttributeValue> Result;

        TArray<FPatientAttributeRow*> Rows;
        PatientAttributesTable->GetAllRows(Context, Rows);
        Result.Reserve(Rows.Num());

        for (const FPatientAttributeRow* Row : Rows)
        {
                if (!Row)
                {
                        continue;
                }

                if (!Row->Attribute.IsValid())
                {
                        UE_LOG(LogTemp, Warning, TEXT("[EMRPatientData] Invalid attribute on row Id '%s' in table '%s' for patient data asset '%s'"),
                                *Row->Id.ToString(), *PatientAttributesTable->GetName(), *GetName());
                        continue;
                }

                FEMRAttributeValue Value;
                Value.Attribute = Row->Attribute;
                Value.Value = Row->Value;

                Result.Add(Value);
        }

        if (Result.Num() == 0)
        {
                return InitialVitalStats;
        }

        return Result;
}


