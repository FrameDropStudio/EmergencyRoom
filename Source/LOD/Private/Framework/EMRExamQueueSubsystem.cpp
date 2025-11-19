#include "Framework/EMRExamQueueSubsystem.h"

#include "AI/EMRPatient.h"
#include "EMRTags.h"
#include "AbilitySystemComponent.h"
#include "EMRTreatmentSubsystem.h"
#include "Data/EMRExamQueueMappingRow.h"
#include "Data/Patient/EMRPatientData.h"
#include "Framework/EMRAssetManager.h"


void UEMRExamQueueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

	LoadSubsystemConfig();
}


void UEMRExamQueueSubsystem::Deinitialize()
{
    ExamQueueMap.Empty();
    CachedExamQueueMappings.Reset();
    Super::Deinitialize();
}


void UEMRExamQueueSubsystem::AddPatientToExamQueue(AEMRPatient* Patient, const TArray<FGameplayTag>& ExamTags)
{
	if (!Patient)
	{
		UE_LOG(LogTemp, Error, TEXT("[ExamQueueSubsystem] Patient is NULL"));
		return;
	}

	if (ExamTags.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("[ExamQueueSubsystem] No exam tags provided"));
		return;
	}
	
	
	// Add Patient to Queues
	for (const FGameplayTag& ExamTag : ExamTags)
	{
		TArray<AEMRPatient*>& Queue = ExamQueueMap.FindOrAdd(ExamTag);
		Queue.Add(Patient);
		
		ApplyQueueTagToPatient(Patient, ExamTag);
	}

	// Change Patient Phase
	FGameplayTag PhaseTag = EMRTags::Patient::Phase::WaitingExam;
	ApplyPhaseEffect(Patient, PhaseTag);
	
	
	for (const FGameplayTag& ExamTag : ExamTags)
	{
		NotifyMachinesOfType(ExamTag);
	}
}


void UEMRExamQueueSubsystem::ChangePatientPhaseTag(AEMRPatient* Patient, FGameplayTag NewPhaseTag)
{
	if (!Patient || !NewPhaseTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] Invalid patient or phase tag"));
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


AEMRPatient* UEMRExamQueueSubsystem::GetNextPatientFromExamQueue(FGameplayTag ExamTag)
{
    if (!ExamTag.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] Cannot dequeue with invalid tag"));
        return nullptr;
    }

    TArray<AEMRPatient*>* Queue = ExamQueueMap.Find(ExamTag);
    if (!Queue || Queue->Num() == 0)
    {
        return nullptr;
    }

	
    AEMRPatient* Patient = (*Queue)[0];
    if (Patient)
    {
    	ChangePatientPhaseTag(Patient, EMRTags::Patient::Phase::UnderExam);
    }

    return Patient;
}


bool UEMRExamQueueSubsystem::IsQueueEmpty(FGameplayTag ExamTag) const
{
    const TArray<AEMRPatient*>* Queue = ExamQueueMap.Find(ExamTag);
    return !Queue || Queue->Num() == 0;
}


int32 UEMRExamQueueSubsystem::GetQueueSize(FGameplayTag ExamTag) const
{
    const TArray<AEMRPatient*>* Queue = ExamQueueMap.Find(ExamTag);
    return Queue ? Queue->Num() : 0;
}


void UEMRExamQueueSubsystem::CompleteExamForPatient(AEMRPatient* Patient, FGameplayTag ExamType, bool bSuccess)
{
	if (!Patient || !ExamType.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] CompleteExamForPatient: Invalid patient or exam type"));
		return;
	}

	FGameplayTag QueueTag = GetQueueTagForExam(ExamType);
	if (!QueueTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] No queue tag found for exam: %s"), *ExamType.ToString());
		return;
	}

	TArray<AEMRPatient*>* Queue = ExamQueueMap.Find(ExamType);
	if (!Queue)
	{
		UE_LOG(LogTemp, Error, TEXT("[ExamQueue] ❌ Queue not found for exam type: %s"), *ExamType.ToString());
		return;
	}

	
	if (Queue->Contains(Patient))
	{
		Queue->Remove(Patient);
		RemoveQueueTagFromPatient(Patient, ExamType);
		
		FGameplayTag NewPhaseTag = bSuccess ? EMRTags::Patient::Phase::ExamCompleted : EMRTags::Patient::Phase::WaitingExam;
		ChangePatientPhaseTag(Patient, NewPhaseTag);
	}

	if (!HasAnyQueueTags(Patient))
	{
		TransitionPatientToTreatment(Patient);
	}
	else
	{
		ChangePatientPhaseTag(Patient, EMRTags::Patient::Phase::WaitingExam);
	}

	NotifyMachinesOfType(ExamType);
}


void UEMRExamQueueSubsystem::RemovePatientFromAllQueues(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }
	
    for (auto& Pair : ExamQueueMap)
    {
        FGameplayTag ExamTag = Pair.Key;
        TArray<AEMRPatient*>& Queue = Pair.Value;

        if (Queue.Remove(Patient) > 0)
        {
            RemoveQueueTagFromPatient(Patient, ExamTag);
        }
    }
}


TArray<AEMRPatient*> UEMRExamQueueSubsystem::GetAllPatientsInExamQueue(FGameplayTag ExamTag) const
{
    const TArray<AEMRPatient*>* Queue = ExamQueueMap.Find(ExamTag);
    return Queue ? *Queue : TArray<AEMRPatient*>();
}


void UEMRExamQueueSubsystem::ApplyQueueTagToPatient(AEMRPatient* Patient, FGameplayTag ExamTag)
{
	if (!Patient || !ExamTag.IsValid())
	{
		return;
	}

	ApplyQueueTagEffect(Patient, ExamTag);
}


void UEMRExamQueueSubsystem::RemoveQueueTagFromPatient(AEMRPatient* Patient, FGameplayTag ExamTag)
{
	if (!Patient || !ExamTag.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	FEMRQueueEffectHandles* PatientEffects = PatientQueueEffects.Find(Patient);
	if (PatientEffects)
	{
		FActiveGameplayEffectHandle* Handle = PatientEffects->EffectHandles.Find(ExamTag);
		if (Handle && Handle->IsValid())
		{
			ASC->RemoveActiveGameplayEffect(*Handle);
			PatientEffects->EffectHandles.Remove(ExamTag);

			if (PatientEffects->EffectHandles.Num() == 0)
			{
				PatientQueueEffects.Remove(Patient);
			}
		}
	}
}


FGameplayTag UEMRExamQueueSubsystem::GetQueueTagForExam(FGameplayTag ExamTag) const
{
    if (!ExamTag.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] Invalid ExamTag"));
        return FGameplayTag::EmptyTag;
    }

    if (CachedExamQueueMappings.Num() == 0)
    {
       RebuildExamQueueMappingsCache();
    }

    for (const FEMRExamQueueMappingRow& Mapping : CachedExamQueueMappings)
    {
        if (!Mapping.ExamTag.IsValid() || !Mapping.QueueTag.IsValid())
        {
            continue;
        }

        if (ExamTag.MatchesTagExact(Mapping.ExamTag))
        {
            return Mapping.QueueTag;
        }
    }
    
    UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] No queue tag found for exam: %s"), *ExamTag.ToString());
    return FGameplayTag::EmptyTag;
}


void UEMRExamQueueSubsystem::ApplyPhaseEffect(AEMRPatient* Patient, FGameplayTag PhaseTag)
{
	if (!Patient || !PhaseTag.IsValid())
	{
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
		UE_LOG(LogTemp, Warning, TEXT("[QueueSubsystem] Patient has no PatientData"));
		return;
	}

	TSubclassOf<UGameplayEffect> PhaseEffect = PatientData->GetPhaseEffect(PhaseTag);
	if (!PhaseEffect)
	{
		UE_LOG(LogTemp, Warning, TEXT("[QueueSubsystem] No phase effect found for tag: %s"), 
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
	}
}


void UEMRExamQueueSubsystem::ApplyQueueTagEffect(AEMRPatient* Patient, FGameplayTag ExamTag)
{
	if (!Patient || !ExamTag.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
	const UEMRPatientData* PatientData = Patient->GetPatientData();

	if (!ASC || !PatientData)
	{
		return;
	}

	FGameplayTag QueueTag = GetQueueTagForExam(ExamTag);
	if (!QueueTag.IsValid())
	{
		return;
	}

	TSubclassOf<UGameplayEffect> QueueEffect = PatientData->GetQueueEffect(QueueTag);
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
		FActiveGameplayEffectHandle ActiveHandle =
			ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());

		// Store handle for later removal
		StoreQueueEffectHandle(Patient, ExamTag, ActiveHandle);
	}
}


void UEMRExamQueueSubsystem::StoreQueueEffectHandle(AEMRPatient* Patient, FGameplayTag ExamTag, FActiveGameplayEffectHandle Handle)
{
    if (!Patient || !ExamTag.IsValid() || !Handle.IsValid())
    {
        return;
    }

    FEMRQueueEffectHandles& PatientEffects = PatientQueueEffects.FindOrAdd(Patient);
    PatientEffects.EffectHandles.Add(ExamTag, Handle);
}


void UEMRExamQueueSubsystem::NotifyMachinesOfType(FGameplayTag ExamTag)
{
	if (!ExamTag.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[ExamQueueSubsystem::NotifyMachines] Invalid ExamTag"));
		return;
	}
	
	OnPatientAddedToExamQueue.Broadcast(ExamTag);
}


bool UEMRExamQueueSubsystem::HasAnyQueueTags(AEMRPatient* Patient) const
{
	if (!Patient)
	{
		return false;
	}

	UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
	if (!ASC)
	{
		return false;
	}

	return ASC->HasMatchingGameplayTag(EMRTags::Patient::Queue::Root);
}


void UEMRExamQueueSubsystem::TransitionPatientToTreatment(AEMRPatient* Patient)
{
	if (!Patient)
	{
		return;
	}
	
	UEMRTreatmentSubsystem* TreatmentSubsystem = GetGameInstance()->GetSubsystem<UEMRTreatmentSubsystem>();
	if (TreatmentSubsystem)
	{
		ChangePatientPhaseTag(Patient, EMRTags::Patient::Phase::WaitingTreatment);
		TreatmentSubsystem->AddPatientToTreatmentQueue(Patient);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[ExamQueueSubsystem] TreatmentSubsystem not found!"));
	}
}


void UEMRExamQueueSubsystem::RebuildExamQueueMappingsCache() const
{
    CachedExamQueueMappings.Reset();

	TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
    UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig);
	
    if (LoadedSubsystemConfig.Num() <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] SubsystemConfig not loaded"));
        return;
    }

    UDataTable* MappingTable = LoadedSubsystemConfig[0]->GetExamQueueMappingTable();
    if (!MappingTable)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] ExamQueueMappingTable is not set"));
        return;
    }

    static const FString Context(TEXT("ExamQueueMappings"));
    TArray<FEMRExamQueueMappingRow*> Rows;
    MappingTable->GetAllRows(Context, Rows);

    for (const FEMRExamQueueMappingRow* Row : Rows)
    {
        if (!Row)
        {
            continue;
        }

        CachedExamQueueMappings.Add(*Row);
    }
}


void UEMRExamQueueSubsystem::LoadSubsystemConfig()
{
	UEMRAssetManager::Get().LoadSubsystemConfig(FStreamableDelegate::CreateUObject(this, &ThisClass::OnLoadedSubsystemConfig));
}


void UEMRExamQueueSubsystem::OnLoadedSubsystemConfig()
{
	RebuildExamQueueMappingsCache();
}
