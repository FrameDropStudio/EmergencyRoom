#include "Subsystems/EMRPatientPoolSubsystem.h"

#include "Characters/Patient/EMRPatient.h"
#include "Framework/EMRAssetManager.h"
#include "Data/EMRNightShiftDefinition.h"
#include "GameFramework/Actor.h"

namespace
{
    static constexpr ESpawnActorCollisionHandlingMethod SpawnCollisionHandling = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
}

bool UEMRPatientPoolSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::GamePreview;
}

void UEMRPatientPoolSubsystem::InitializePool(int32 Size)
{
    TargetPoolSize = FMath::Max(Size, 0);

    InactivePatients.RemoveAllSwap([](const TWeakObjectPtr<AEMRPatient>& Patient)
    {
        return !Patient.IsValid();
    });

    for (auto It = PatientDataByPatient.CreateIterator(); It; ++It)
    {
        if (!It.Key().IsValid())
        {
            It.RemoveCurrent();
        }
    }

    if (TargetPoolSize == 0)
    {
        DestroyPooledPatients();
        return;
    }

    if (!PatientClass)
    {
        PatientClass = AEMRPatient::StaticClass();
    }

    const int32 CurrentPooledCount = InactivePatients.Num();
    const int32 Missing = TargetPoolSize - CurrentPooledCount;
    for (int32 Index = 0; Index < Missing; ++Index)
    {
        if (AEMRPatient* Patient = SpawnPatient())
        {
            DeactivatePatient(*Patient);
            InactivePatients.Add(Patient);
        }
    }
}

AEMRPatient* UEMRPatientPoolSubsystem::AcquirePatient()
{
    RefreshPatientDataCache();

    if (CachedPatientData.Num() == 0 && !bHasWarnedMissingPatientData)
    {
        bHasWarnedMissingPatientData = true;
        UE_LOG(LogTemp, Warning, TEXT("[PatientPool] No patient data assets are loaded; patients will spawn without data until assets are available."));
    }

    while (InactivePatients.Num() > 0)
    {
        TWeakObjectPtr<AEMRPatient> Candidate = InactivePatients.Pop();
        if (!Candidate.IsValid())
        {
            continue;
        }

        AEMRPatient* Patient = Candidate.Get();
        const UEMRPatientData* PatientData = SelectPatientData();
        if (Patient && PatientData)
        {
            Patient->InitializeFromPatientData(PatientData);
            PatientDataByPatient.Add(Patient, PatientData);
            bHasWarnedMissingPatientData = false;
        }

        if (Patient)
        {
            Patient->SetActorHiddenInGame(false);
            Patient->SetActorEnableCollision(true);
            Patient->ForceNetUpdate();
            Patient->FlushNetDormancy();
            return Patient;
        }
    }

    if (AEMRPatient* Patient = SpawnPatient())
    {
        const UEMRPatientData* PatientData = SelectPatientData();
        if (PatientData)
        {
            Patient->InitializeFromPatientData(PatientData);
            PatientDataByPatient.Add(Patient, PatientData);
        }

        Patient->SetActorHiddenInGame(false);
        Patient->SetActorEnableCollision(true);
        Patient->ForceNetUpdate();
        Patient->FlushNetDormancy();
        return Patient;
    }

    return nullptr;
}

void UEMRPatientPoolSubsystem::ReleasePatient(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    DeactivatePatient(*Patient);
    PatientDataByPatient.Remove(Patient);
    InactivePatients.Add(Patient);
}

void UEMRPatientPoolSubsystem::PrewarmForNightShift(const UEMRNightShiftDefinition* Definition)
{
    if (Definition)
    {
        InitializePool(Definition->SpawnProfile.MaxConcurrentPatients);

        if (Definition->PatientDifficultyConfig.IsValid())
        {
            Definition->PatientDifficultyConfig.LoadSynchronous();
        }
    }
    else
    {
        InitializePool(TargetPoolSize);
    }

    RefreshPatientDataCache();
}

void UEMRPatientPoolSubsystem::DestroyPooledPatients()
{
    for (const TWeakObjectPtr<AEMRPatient>& Patient : InactivePatients)
    {
        if (Patient.IsValid())
        {
            Patient->Destroy();
        }
    }

    InactivePatients.Reset();
    PatientDataByPatient.Reset();
    CachedPatientData.Reset();
}

void UEMRPatientPoolSubsystem::RefreshPatientDataCache()
{
    if (UEMRAssetManager* AssetManager = UEMRAssetManager::GetIfValid())
    {
        TArray<const UEMRPatientData*> LoadedPatients;
        if (AssetManager->CollectLoadedPatients(LoadedPatients))
        {
            CachedPatientData.Reset();
            for (const UEMRPatientData* PatientData : LoadedPatients)
            {
                CachedPatientData.Add(PatientData);
            }
        }
    }
}

const UEMRPatientData* UEMRPatientPoolSubsystem::SelectPatientData() const
{
    if (CachedPatientData.Num() == 0)
    {
        return nullptr;
    }

    const int32 Index = FMath::RandRange(0, CachedPatientData.Num() - 1);
    return CachedPatientData[Index];
}

AEMRPatient* UEMRPatientPoolSubsystem::SpawnPatient() const
{
    if (!PatientClass || !GetWorld())
    {
        return nullptr;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = SpawnCollisionHandling;
    return GetWorld()->SpawnActor<AEMRPatient>(PatientClass, FTransform::Identity, SpawnParams);
}

void UEMRPatientPoolSubsystem::DeactivatePatient(AEMRPatient& Patient) const
{
    Patient.SetActorHiddenInGame(true);
    Patient.SetActorEnableCollision(false);
    Patient.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Patient.ForceNetUpdate();
}
