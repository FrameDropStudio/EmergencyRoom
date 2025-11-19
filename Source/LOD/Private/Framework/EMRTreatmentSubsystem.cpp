#include "Framework/EMRTreatmentSubsystem.h"

#include "Machines/EMRTreatmentBed.h"
#include "AI/EMRPatient.h"
#include "AI/EMRAIController.h"
#include "EMRTags.h"
#include "AbilitySystemComponent.h"
#include "EMRAssetManager.h"
#include "EMRExamQueueSubsystem.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Data/Patient/EMRPatientData.h"
#include "Engine/StreamableManager.h"


void UEMRTreatmentSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

	LoadSubsystemConfig();
}


void UEMRTreatmentSubsystem::Deinitialize()
{
	for (auto& Pair : PatientPhaseEffects)
	{
		if (Pair.Key && Pair.Value.IsValid())
		{
			if (UAbilitySystemComponent* ASC = Pair.Key->GetAbilitySystemComponent())
			{
				ASC->RemoveActiveGameplayEffect(Pair.Value);
			}
		}
	}
	
    RegisteredBeds.Empty();
    WaitingQueue.Empty();
    BedAssignmentsMap.Empty();
    LockedPatients.Empty();
	PatientPhaseEffects.Empty();
	CachedTreatmentQueueMappings.Empty();
    
    Super::Deinitialize();
    UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Deinitialized"));
}


void UEMRTreatmentSubsystem::AddPatientToTreatmentQueue(AEMRPatient* Patient)
{
    if (!Patient)
    {
        UE_LOG(LogTemp, Error, TEXT("[TreatmentSubsystem] Patient is NULL"));
        return;
    }

    if (WaitingQueue.Contains(Patient))
    {
        UE_LOG(LogTemp, Warning, TEXT("[TreatmentSubsystem] Patient %s already in queue"),
            *Patient->GetName());
        return;
    }

    WaitingQueue.Add(Patient);

    UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Patient %s added to treatment queue (size: %d)"),
        *Patient->GetName(), WaitingQueue.Num());

    TryAssignPatientToBed();
}


void UEMRTreatmentSubsystem::RegisterTreatmentBed(AEMRTreatmentBed* Bed)
{
    if (!Bed || RegisteredBeds.Contains(Bed))
    {
        return;
    }

    RegisteredBeds.Add(Bed);
    BedAssignmentsMap.Add(Bed, nullptr); // Lit libre au départ

    UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Registered bed %s (total: %d)"),
        *Bed->GetName(), RegisteredBeds.Num());

    TryAssignPatientToBed();
}


void UEMRTreatmentSubsystem::UnregisterTreatmentBed(AEMRTreatmentBed* Bed)
{
    if (!Bed)
    {
        return;
    }

    AEMRPatient* AssignedPatient = BedAssignmentsMap.FindRef(Bed);
    if (AssignedPatient && GetWorld() && !GetWorld()->bIsTearingDown)
    {
        WaitingQueue.Add(AssignedPatient);
        ChangePatientPhaseTag(AssignedPatient, EMRTags::Patient::Phase::WaitingTreatment);
    }

    RegisteredBeds.Remove(Bed);
    BedAssignmentsMap.Remove(Bed);

    UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Unregistered bed %s"), *Bed->GetName());
}


void UEMRTreatmentSubsystem::OnBedFreed(AEMRTreatmentBed* Bed)
{
    if (!Bed)
    {
        return;
    }

    // Libère le lit dans la map
    BedAssignmentsMap.Add(Bed, nullptr);

    UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Bed %s freed"), *Bed->GetName());

    // Essaie d'assigner le prochain patient en attente
    TryAssignPatientToBed();
}


bool UEMRTreatmentSubsystem::HasAvailableBed() const
{
    for (const auto& Pair : BedAssignmentsMap)
    {
        if (Pair.Value == nullptr) // Lit libre
        {
            return true;
        }
    }
    return false;
}


int32 UEMRTreatmentSubsystem::GetWaitingQueueSize() const
{
    return WaitingQueue.Num();
}


void UEMRTreatmentSubsystem::TryAssignPatientToBed()
{
    if (WaitingQueue.Num() == 0)
    {
        return;
    }

    AEMRTreatmentBed* FreeBed = nullptr;
    for (const auto& Pair : BedAssignmentsMap)
    {
        if (Pair.Value == nullptr)
        {
            FreeBed = Pair.Key;
            break;
        }
    }

    if (!FreeBed)
    {
        UE_LOG(LogTemp, Warning, TEXT("[TreatmentSubsystem] No available bed for %d waiting patients"),
            WaitingQueue.Num());
        return;
    }

    AEMRPatient* Patient = WaitingQueue[0];
    WaitingQueue.RemoveAt(0);

    AssignPatientToBed(Patient, FreeBed);
}


void UEMRTreatmentSubsystem::AssignPatientToBed(AEMRPatient* Patient, AEMRTreatmentBed* Bed)
{
    if (!Patient || !Bed)
    {
        return;
    }

	FGameplayTagContainer TreatmentsTags = GetTreatmentsFromPatient(Patient);
	for (const FGameplayTag& Tag : TreatmentsTags)
	{
		ApplyQueueTagToPatient(Patient, Tag);
	}
	
    BedAssignmentsMap.Add(Bed, Patient);

    Bed->AssignPatient(Patient);
	
    AEMRAIController* AIController = Cast<AEMRAIController>(Patient->GetController());
    if (AIController)
    {
        UBlackboardComponent* BB = AIController->GetBlackboardComponent();
        if (BB)
        {
        	BB->SetValueAsObject("CurrentMachine", nullptr);
            BB->SetValueAsObject("CurrentTreatmentBed", Bed);
            BB->SetValueAsVector("TreatmentBedLocation", Bed->GetPatientWaitPointLocation());
			BB->SetValueAsRotator("TreatmentBedRotation", Bed->GetPatientWaitPointRotation());
        }
    }

    UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Patient %s assigned to bed %s"),
        *Patient->GetName(), *Bed->GetName());
}


void UEMRTreatmentSubsystem::ChangePatientPhaseTag(AEMRPatient* Patient, FGameplayTag NewPhaseTag)
{
	if (!Patient || !NewPhaseTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentSubsystem] Invalid patient or phase tag"));
		return;
	}

	UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}
	

	FActiveGameplayEffectHandle* PhaseHandle = PatientPhaseEffects.Find(Patient);
	if (PhaseHandle && PhaseHandle->IsValid())
	{
		ASC->RemoveActiveGameplayEffect(*PhaseHandle);
		PatientPhaseEffects.Remove(Patient);
	}

	ApplyPhaseEffect(Patient, NewPhaseTag);
}


void UEMRTreatmentSubsystem::ApplyQueueTagToPatient(AEMRPatient* Patient, FGameplayTag TreatmentTag)
{
	if (!Patient || !TreatmentTag.IsValid())
	{
		return;
	}

	ApplyQueueTagEffect(Patient, TreatmentTag);
}


void UEMRTreatmentSubsystem::ApplyQueueTagEffect(AEMRPatient* Patient, FGameplayTag TreatmentTag)
{
	if (!Patient || !TreatmentTag.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
	const UEMRPatientData* PatientData = Patient->GetPatientData();

	if (!ASC || !PatientData)
	{
		return;
	}

	FGameplayTag QueueTag = GetQueueTagForTreatment(TreatmentTag);
	if (!QueueTag.IsValid())
	{
		return;
	}

	TSubclassOf<UGameplayEffect> QueueEffect = PatientData->AddTagsToPatientEffect;
	if (!QueueEffect)
	{
		UE_LOG(LogTemp, Warning, TEXT("[QueueSubsystem] No queue effect for: %s"),
			   *QueueTag.ToString());
		return;
	}
	
	// Apply effect
	FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(QueueEffect,1.0f,EffectContext);
	
	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->DynamicGrantedTags.AddTag(QueueTag);
		FActiveGameplayEffectHandle ActiveHandle =
			ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());

		// Store handle for later removal
		StoreQueueEffectHandle(Patient, TreatmentTag, ActiveHandle);
	}
}


FGameplayTag UEMRTreatmentSubsystem::GetQueueTagForTreatment(FGameplayTag TreatmentTag)
{
	if (!TreatmentTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] Invalid ExamTag"));
		return FGameplayTag::EmptyTag;
	}

	if (CachedTreatmentQueueMappings.Num() == 0)
	{
		BuildTreatmentQueueMappingsCache();
	}

	for (const FEMRTreatmentQueueMapping& Mapping : CachedTreatmentQueueMappings)
	{
		if (!Mapping.TreatmentTag.IsValid() || !Mapping.QueueTag.IsValid())
		{
			continue;
		}

		if (TreatmentTag.MatchesTagExact(Mapping.TreatmentTag))
		{
			return Mapping.QueueTag;
		}
	}
    
	UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] No queue tag found for exam: %s"), *TreatmentTag.ToString());
	return FGameplayTag::EmptyTag;
}


void UEMRTreatmentSubsystem::StoreQueueEffectHandle(AEMRPatient* Patient, FGameplayTag TreatmentTag, FActiveGameplayEffectHandle Handle)
{
	if (!Patient || !TreatmentTag.IsValid() || !Handle.IsValid())
	{
		return;
	}

	FEMRTreatmentQueueEffectHandles& PatientEffects = PatientQueueEffects.FindOrAdd(Patient);
	PatientEffects.EffectHandles.Add(TreatmentTag, Handle);
}


FGameplayTagContainer UEMRTreatmentSubsystem::GetTreatmentsFromPatient(AEMRPatient* Patient)
{
	if (!Patient || !Patient->GetPatientData())
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentSubsystem] Invalid Patient"));
		return FGameplayTagContainer();
	}

	if (CachedTreatmentsByPathology.Num() == 0)
	{
		BuildTreatmentsFromPathologyMappingsCache();
	}

	FGameplayTagContainer PatientPathologies = Patient->GetPatientData()->GetPathologies();
	FGameplayTagContainer PatientTreatmentsNeeded;
	for (const FGameplayTag& Pathology : PatientPathologies)
	{
		if (const FGameplayTagContainer* Treatments = CachedTreatmentsByPathology.Find(Pathology))
		{
			PatientTreatmentsNeeded.AppendTags(*Treatments);
		}
	}
	
	return PatientTreatmentsNeeded;
}


void UEMRTreatmentSubsystem::ApplyPhaseEffect(AEMRPatient* Patient, FGameplayTag PhaseTag)
{
	if (!Patient || !PhaseTag.IsValid())
	{
		return;
	}

	if (!GetWorld() || GetWorld()->bIsTearingDown)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentSubsystem] World is tearing down, skipping phase effect"));
		return;
	}
	
	UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	const UEMRPatientData* PatientData = Patient->GetPatientData();
	if (!PatientData)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentSubsystem] Patient has no PatientData"));
		return;
	}

	TSubclassOf<UGameplayEffect> PhaseEffect = PatientData->GetPhaseEffect(PhaseTag);
	if (!PhaseEffect)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentSubsystem] No phase effect found for tag: %s"), 
			   *PhaseTag.ToString());
		return;
	}

	// Apply effect
	FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
	EffectContext.AddSourceObject(this);

	FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(PhaseEffect,1.0f,EffectContext);

	if (SpecHandle.IsValid())
	{
		FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		PatientPhaseEffects.Add(Patient, ActiveHandle);

		UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Applied phase effect for tag: %s"),
			*PhaseTag.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[TreatmentSubsystem] Failed to create spec for phase effect"));
	}
}


void UEMRTreatmentSubsystem::BuildTreatmentQueueMappingsCache() const
{
	CachedTreatmentQueueMappings.Reset();

	TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
	UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig);
	
	if (LoadedSubsystemConfig.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentQueueSubsystem] SubsystemConfig not loaded"));
		return;
	}

	UDataTable* MappingTable = LoadedSubsystemConfig[0]->GetTreatmentQueueMappingTable();
	if (!MappingTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentQueueSubsystem] TreatmentQueueMappingTable is not set"));
		return;
	}

	static const FString Context(TEXT("TreatmentQueueMappings"));
	TArray<FEMRTreatmentQueueMapping*> Rows;
	MappingTable->GetAllRows(Context, Rows);

	for (const FEMRTreatmentQueueMapping* Row : Rows)
	{
		if (!Row)
		{
			continue;
		}

		CachedTreatmentQueueMappings.Add(*Row);
	}
}


void UEMRTreatmentSubsystem::BuildTreatmentsFromPathologyMappingsCache() const
{
	CachedTreatmentsByPathology.Reset();

	TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
	UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig);
	
	if (LoadedSubsystemConfig.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentQueueSubsystem] SubsystemConfig not loaded"));
		return;
	}

	UDataTable* MappingTable = LoadedSubsystemConfig[0]->GetTreatmentsFromPathologyMappingTable();
	if (!MappingTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TreatmentQueueSubsystem] TreatmentQueueMappingTable is not set"));
		return;
	}

	static const FString Context(TEXT("TreatmentQueueMappings"));
	TArray<FEMRTreatmentForPathologyMapping*> Rows;
	MappingTable->GetAllRows(Context, Rows);

	for (const FEMRTreatmentForPathologyMapping* Row : Rows)
	{
		if (!Row || !Row->Pathology.IsValid())
		{
			continue;
		}

		FGameplayTagContainer& Treatments = CachedTreatmentsByPathology.FindOrAdd(Row->Pathology);
		Treatments.AppendTags(Row->Treatments);
	}
}


void UEMRTreatmentSubsystem::LoadSubsystemConfig()
{
	UEMRAssetManager::Get().LoadSubsystemConfig(FStreamableDelegate::CreateUObject(this, &ThisClass::OnLoadedSubsystemConfig));
}


void UEMRTreatmentSubsystem::OnLoadedSubsystemConfig()
{
	BuildTreatmentQueueMappingsCache();
	BuildTreatmentsFromPathologyMappingsCache();
}
