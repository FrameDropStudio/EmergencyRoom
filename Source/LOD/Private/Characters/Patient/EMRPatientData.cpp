// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/Patient/EMRPatientData.h"

#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"

FPrimaryAssetId UEMRPatientData::GetPrimaryAssetId() const
{
        return FPrimaryAssetId(GetPatientAssetType(), GetFName());
}


FPrimaryAssetType UEMRPatientData::GetPatientAssetType()
{
        return FPrimaryAssetType("Patient");
}


FText UEMRPatientData::GetRandomName() const
{
    if (AvailableNames.IsEmpty())
    {
        return FText();
    }

    const int32 RandomIndex = FMath::RandRange(0, AvailableNames.Num() - 1);
    return AvailableNames[RandomIndex];
}


int32 UEMRPatientData::GetRandomAge() const
{
    const int32 AgeMin = FMath::Min(MinAge, MaxAge);
    const int32 AgeMax = FMath::Max(MinAge, MaxAge);

    if (AgeMax <= 0)
    {
        return 0;
    }

    return FMath::RandRange(AgeMin, AgeMax);
}


FGameplayTag UEMRPatientData::GetRandomBloodType() const
{
    TArray<FGameplayTag> BloodTypeArray;
    AvailableBloodTypes.GetGameplayTagArray(BloodTypeArray);

    if (BloodTypeArray.IsEmpty())
    {
        return FGameplayTag::EmptyTag;
    }

    const int32 RandomIndex = FMath::RandRange(0, BloodTypeArray.Num() - 1);
    return BloodTypeArray[RandomIndex];
}



TArray<FEMRAttributeValue> UEMRPatientData::GetDefaultVitalStats() const
{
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
	

    return Result;
}


