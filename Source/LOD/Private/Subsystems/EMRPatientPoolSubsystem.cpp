#include "Subsystems/EMRPatientPoolSubsystem.h"

#include "AIController.h"
#include "Characters/Patient/EMRAIController.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Data/EMRPatientSpawnPreferences.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Framework/EMRAssetManager.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"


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
        const UEMRPatientData* PatientData = SelectPatientDataWeighted();
        if (Patient && PatientData)
        {
            Patient->InitializeFromPatientData(PatientData);
            PatientDataByPatient.Add(Patient, PatientData);
            bHasWarnedMissingPatientData = false;
        }

        if (Patient)
        {
            if (AAIController* AIController = Cast<AAIController>(Patient->GetController()))
            {
                if (AEMRAIController* EMRController = Cast<AEMRAIController>(AIController))
                {
                    EMRController->RestartBehaviorTree();
                }
            }

            Patient->SetActorHiddenInGame(false);
            Patient->SetActorEnableCollision(true);
            Patient->ForceNetUpdate();
            Patient->FlushNetDormancy();
            return Patient;
        }
    }

	
    if (AEMRPatient* Patient = SpawnPatient())
    {
        const UEMRPatientData* PatientData = SelectPatientDataWeighted();
        if (PatientData)
        {
            Patient->InitializeFromPatientData(PatientData);
            PatientDataByPatient.Add(Patient, PatientData);
        }

        if (AAIController* AIController = Cast<AAIController>(Patient->GetController()))
        {
            if (AEMRAIController* EMRController = Cast<AEMRAIController>(AIController))
            {
                EMRController->RestartBehaviorTree();
            }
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

    if (AEMRAIController* PatientController = Patient->GetController<AEMRAIController>())
    {
        PatientController->ResetBlackboardState();
    }

    Patient->ResetForPooling();
    DeactivatePatient(*Patient);
    PatientDataByPatient.Remove(Patient);
    InactivePatients.Add(Patient);
}


void UEMRPatientPoolSubsystem::PrewarmForNightShift(const UEMRNightShiftDefinition* Definition)
{
    CurrentNightShiftDefinition = Definition;

    LoadDifficultyTuning();
    BasePatienceDrainMultiplier = 1.0f;
    if (Definition && CachedDifficultyTuning)
    {
        BasePatienceDrainMultiplier = CachedDifficultyTuning->GetPatienceDrainMultiplier(Definition->DifficultyTier);
    }

    if (Definition)
    {
        InitializePool(Definition->SpawnProfile.MaxConcurrentPatients);
    }
    else
    {
        InitializePool(TargetPoolSize);
    }

    RefreshPatientDataCache();
    ApplyPatienceDrainMultiplier(1.0f);
}


FEMRPatientPoolDebugInfo UEMRPatientPoolSubsystem::GetDebugInfo() const
{
    FEMRPatientPoolDebugInfo Info;
    Info.TargetPoolSize = TargetPoolSize;
    Info.InactivePatients = InactivePatients.Num();
    Info.ActiveTrackedPatients = PatientDataByPatient.Num();
    Info.CachedPatientData = CachedPatientData.Num();
    Info.PatientClassName = PatientClass ? PatientClass->GetName() : TEXT("None");
    Info.CurrentNightShiftName = CurrentNightShiftDefinition ? CurrentNightShiftDefinition->GetName() : TEXT("None");
    Info.SpawnPreferencesTableName = CachedSpawnPreferencesTable ? CachedSpawnPreferencesTable->GetName() : TEXT("None");
    return Info;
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

void UEMRPatientPoolSubsystem::ApplyPatienceDrainMultiplier(float Multiplier)
{
    if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client)
    {
        return;
    }

    const float EffectiveMultiplier = BasePatienceDrainMultiplier * Multiplier;
    CurrentPatienceDrainMultiplier = EffectiveMultiplier;

    for (TPair<TWeakObjectPtr<AEMRPatient>, TObjectPtr<const UEMRPatientData>>& Entry : PatientDataByPatient)
    {
        if (AEMRPatient* Patient = Entry.Key.Get())
        {
            Patient->RefreshPatienceDrainEffect(EffectiveMultiplier);
        }
    }
}


void UEMRPatientPoolSubsystem::RefreshPatientDataCache()
{
    TArray<const UEMRPatientData*> LoadedPatients;
	UEMRAssetManager::Get().CollectLoadedPatients(LoadedPatients);

    CachedPatientData.Reset();
    for (const UEMRPatientData* PatientData : LoadedPatients)
    {
        CachedPatientData.Add(PatientData);
    }

    LoadSpawnPreferences();
}


void UEMRPatientPoolSubsystem::LoadSpawnPreferences()
{
    if (CachedSpawnPreferencesTable)
    {
        return; // Already loaded
    }

    TArray<const UEMRSubsystemConfig*> Configs;
    if (!UEMRAssetManager::Get().CollectLoadedSubsystemConfig(Configs) || Configs.Num() == 0)
    {
        return;
    }

    const UEMRSubsystemConfig* Config = Configs[0];
    if (Config)
    {
        CachedSpawnPreferencesTable = Config->GetPatientSpawnPreferencesTable();
    }
}

void UEMRPatientPoolSubsystem::LoadDifficultyTuning()
{
    if (CachedDifficultyTuning)
    {
        return;
    }

    TArray<const UEMRSubsystemConfig*> Configs;
    if (!UEMRAssetManager::Get().CollectLoadedSubsystemConfig(Configs) || Configs.Num() == 0)
    {
        return;
    }

    const UEMRSubsystemConfig* Config = Configs[0];
    if (Config)
    {
        CachedDifficultyTuning = Config->GetDifficultyTuning();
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


const UEMRPatientData* UEMRPatientPoolSubsystem::SelectPatientDataWeighted() const
{
    if (CachedPatientData.Num() == 0)
    {
        return nullptr;
    }

    // If no NightShift definition, fallback to uniform random selection
    if (!CurrentNightShiftDefinition)
    {
        return SelectPatientData();
    }

    // Build weighted array based on difficulty-based spawn weights and NightShift difficulty bonuses
    TArray<float> Weights;
    Weights.Reserve(CachedPatientData.Num());

    float TotalWeight = 0.0f;

    for (const UEMRPatientData* PatientData : CachedPatientData)
    {
        if (!PatientData)
        {
            Weights.Add(0.0f);
            continue;
        }

        // Apply difficulty tier matching bonus using DataTable lookup
        const FGameplayTag PatientDifficultyTag = PatientData->GetDifficultyTier();
        const EEMRNightShiftDifficultyTier NightShiftDifficulty = CurrentNightShiftDefinition->DifficultyTier;

        float Weight = CachedDifficultyTuning
            ? CachedDifficultyTuning->GetPatientSpawnWeight(NightShiftDifficulty, PatientDifficultyTag)
            : 1.0f;

        const float WeightBonus = GetWeightBonusForDifficulty(NightShiftDifficulty, PatientDifficultyTag);
        Weight *= WeightBonus;

        Weights.Add(Weight);
        TotalWeight += Weight;
    }

    // Weighted random selection
    if (TotalWeight <= 0.0f)
    {
        return SelectPatientData(); // Fallback to uniform
    }

    const float RandomValue = FMath::FRandRange(0.0f, TotalWeight);
    float Accumulator = 0.0f;

    for (int32 Index = 0; Index < CachedPatientData.Num(); ++Index)
    {
        Accumulator += Weights[Index];
        if (RandomValue <= Accumulator)
        {
            return CachedPatientData[Index];
        }
    }

    // Fallback (should never happen)
    return CachedPatientData.Last();
}

float UEMRPatientPoolSubsystem::GetWeightBonusForDifficulty(const EEMRNightShiftDifficultyTier NightShiftDifficulty, const FGameplayTag& PatientDifficultyTag) const
{
    if (!CachedSpawnPreferencesTable)
    {
        return 1.0f; // No bonus if no table
    }

    // Find the row matching the NightShift difficulty
    TArray<FEMRPatientSpawnPreferenceRow*> AllRows;
    CachedSpawnPreferencesTable->GetAllRows<FEMRPatientSpawnPreferenceRow>(TEXT("GetWeightBonusForDifficulty"), AllRows);

    for (const FEMRPatientSpawnPreferenceRow* Row : AllRows)
    {
        if (Row && Row->NightShiftDifficulty == NightShiftDifficulty)
        {
            // Check if patient difficulty tag matches any preferred tags
            if (Row->PreferredPatientDifficulties.HasTag(PatientDifficultyTag))
            {
                return Row->MatchingDifficultyWeightBonus;
            }
            break; // Found the right row, no match
        }
    }

    return 1.0f; // Default: no bonus
}

AEMRPatient* UEMRPatientPoolSubsystem::SpawnPatient() const
{
    if (!PatientClass || !GetWorld())
    {
        return nullptr;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = SpawnCollisionHandling;
    return GetWorld()->SpawnActor<AEMRPatient>(PatientClass, FTransform(StorageLocation), SpawnParams);
}

void UEMRPatientPoolSubsystem::DeactivatePatient(AEMRPatient& Patient) const
{
    Patient.SetActorLocation(StorageLocation);
    Patient.SetActorHiddenInGame(true);
    Patient.SetActorEnableCollision(false);
    Patient.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Patient.ForceNetUpdate();
}


void UEMRPatientPoolSubsystem::SetPatientClass(TSubclassOf<AEMRPatient> InClass)
{
	PatientClass = InClass;
}
