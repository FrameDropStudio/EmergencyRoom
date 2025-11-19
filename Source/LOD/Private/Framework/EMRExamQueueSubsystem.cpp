#include "Framework/EMRExamQueueSubsystem.h"

#include "AI/EMRPatient.h"
#include "EMRTags.h"
#include "AbilitySystemComponent.h"
#include "Data/EMRExamQueueMapping.h"
#include "Data/EMRExamRequirementsForPathologyMapping.h"
#include "Data/EMRExamMachineCompletionMapping.h"
#include "Data/Patient/EMRPatientData.h"
#include "EMRTreatmentSubsystem.h"
#include "AI/EMRAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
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
    CachedExamRequirements.Reset();
    PatientCompletedExamEffects.Empty();
    PatientReturnToReceptionEffects.Empty();
    CachedExamCompletionMappings.Reset();
    Super::Deinitialize();
}


void UEMRExamQueueSubsystem::AddPatientToExamQueue(AEMRPatient* Patient, const TArray<FGameplayTag>& ExamTags)
{
        if (!Patient)
        {
                UE_LOG(LogTemp, Error, TEXT("[ExamQueueSubsystem] Patient is NULL"));
                return;
        }

        RemoveReturnToReceptionTag(Patient);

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
		UE_LOG(LogTemp, Error, TEXT("[ExamQueue] ❌ ExamQueue not found for exam type: %s"), *ExamType.ToString());
		return;
	}

	
    if (Queue->Contains(Patient))
    {
        Queue->Remove(Patient);
        RemoveQueueTagFromPatient(Patient, ExamType);

        FGameplayTag NewPhaseTag = bSuccess ? EMRTags::Patient::Phase::ExamCompleted : EMRTags::Patient::Phase::WaitingExam;
        ChangePatientPhaseTag(Patient, NewPhaseTag);

        if (bSuccess)
        {
            ApplyCompletedExamTag(Patient, ExamType);
        }
    }

    if (!HasAnyQueueTags(Patient))
    {
        if (DoesPatientSatisfyRequiredExams(Patient))
        {
            TransitionPatientToTreatment(Patient);
        }
        else
        {
            SendPatientBackToReception(Patient);
        }
    }
    else
    {
        ChangePatientPhaseTag(Patient, EMRTags::Patient::Phase::WaitingExam);
    }

    NotifyMachinesOfType(ExamType);
}


FGameplayTagContainer UEMRExamQueueSubsystem::GetMissingRequiredExamsForPatient(AEMRPatient* Patient) const
{
    if (!Patient)
    {
        return FGameplayTagContainer::EmptyContainer;
    }

    FGameplayTagContainer RequiredMachineTags = GetRequiredExamMachineTagsForPatient(Patient);
    if (RequiredMachineTags.IsEmpty())
    {
        return RequiredMachineTags;
    }

    const FGameplayTagContainer CompletedTags = GetCompletedExamTagsOnPatient(Patient);
    for (const FGameplayTag& CompletedTag : CompletedTags)
    {
        const FGameplayTag MachineTag = ConvertCompletionTagToExamMachineTag(CompletedTag);
        if (MachineTag.IsValid())
        {
            RequiredMachineTags.RemoveTag(MachineTag);
        }
    }

    return RequiredMachineTags;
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

	FEMRExamQueueEffectHandles* PatientEffects = PatientQueueEffects.Find(Patient);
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

    for (const FEMRExamQueueMapping& Mapping : CachedExamQueueMappings)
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

    FEMRExamQueueEffectHandles& PatientEffects = PatientQueueEffects.FindOrAdd(Patient);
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

    return ASC->HasMatchingGameplayTag(EMRTags::Patient::ExamQueue::Root);
}


bool UEMRExamQueueSubsystem::DoesPatientSatisfyRequiredExams(AEMRPatient* Patient) const
{
    if (!Patient)
    {
        return false;
    }

    FGameplayTagContainer RequiredTags = GetRequiredExamCompletionTagsForPatient(Patient);
    if (RequiredTags.IsEmpty())
    {
        return true;
    }

    if (const UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent())
    {
        return ASC->HasAllMatchingGameplayTags(RequiredTags);
    }

    return false;
}


void UEMRExamQueueSubsystem::SendPatientBackToReception(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    ChangePatientPhaseTag(Patient, EMRTags::Patient::Phase::WaitingInReception);

        ApplyReturnToReceptionTag(Patient);

        AEMRAIController* AIController = Cast<AEMRAIController>(Patient->GetController());
        if (AIController)
        {
		UBlackboardComponent* BB = AIController->GetBlackboardComponent();
		if (BB)
		{
			BB->SetValueAsObject("CurrentMachine", nullptr);
		}
	}
	
    OnPatientSentBackToReception.Broadcast(Patient);
}


void UEMRExamQueueSubsystem::ApplyReturnToReceptionTag(AEMRPatient* Patient)
{
        if (!Patient)
        {
                return;
        }

        UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
        const UEMRPatientData* PatientData = Patient->GetPatientData();

        if (!ASC || !PatientData)
        {
                return;
        }

        if (const FActiveGameplayEffectHandle* Handle = PatientReturnToReceptionEffects.Find(Patient))
        {
                if (Handle->IsValid())
                {
                        return;
                }
        }

        TSubclassOf<UGameplayEffect> TagEffect = PatientData->AddTagsToPatientEffect;
        if (!TagEffect)
        {
                UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] AddTagsToPatientEffect missing on PatientData"));
                return;
        }

        FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
        EffectContext.AddSourceObject(this);

        FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(TagEffect, 1.0f, EffectContext);

        if (SpecHandle.IsValid())
        {
                SpecHandle.Data->DynamicGrantedTags.AddTag(EMRTags::Patient::State::ReturnToReception);
                FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
                PatientReturnToReceptionEffects.Add(Patient, ActiveHandle);
        }
}


void UEMRExamQueueSubsystem::RemoveReturnToReceptionTag(AEMRPatient* Patient)
{
        if (!Patient)
        {
                return;
        }

        FActiveGameplayEffectHandle* Handle = PatientReturnToReceptionEffects.Find(Patient);
        if (!Handle)
        {
                return;
        }

        if (Handle->IsValid())
        {
                if (UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent())
                {
                        ASC->RemoveActiveGameplayEffect(*Handle);
                }
        }

        PatientReturnToReceptionEffects.Remove(Patient);
}


void UEMRExamQueueSubsystem::TransitionPatientToTreatment(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
        }

        RemoveReturnToReceptionTag(Patient);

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


void UEMRExamQueueSubsystem::ApplyCompletedExamTag(AEMRPatient* Patient, const FGameplayTag& ExamTag)
{
    if (!Patient || !ExamTag.IsValid())
    {
        return;
    }

    const FGameplayTag CompletedTag = ConvertExamMachineTagToCompletionTag(ExamTag);
    if (!CompletedTag.IsValid())
    {
        return;
    }

    UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
    const UEMRPatientData* PatientData = Patient->GetPatientData();
    if (!ASC || !PatientData)
    {
        return;
    }

    if (ASC->HasMatchingGameplayTag(CompletedTag))
    {
        return;
    }

    TSubclassOf<UGameplayEffect> TagEffect = PatientData->AddTagsToPatientEffect;
    if (!TagEffect)
    {
        UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] AddTagsToPatientEffect missing on PatientData"));
        return;
    }

    FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
    EffectContext.AddSourceObject(this);

    FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(TagEffect, 1.0f, EffectContext);
    if (SpecHandle.IsValid())
    {
        SpecHandle.Data->DynamicGrantedTags.AddTag(CompletedTag);
        FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
        StoreCompletedExamEffectHandle(Patient, CompletedTag, ActiveHandle);
    }
}


void UEMRExamQueueSubsystem::StoreCompletedExamEffectHandle(AEMRPatient* Patient, FGameplayTag CompletedTag, FActiveGameplayEffectHandle Handle)
{
    if (!Patient || !CompletedTag.IsValid() || !Handle.IsValid())
    {
        return;
    }

    FEMRExamCompletionEffectHandles& PatientEffects = PatientCompletedExamEffects.FindOrAdd(Patient);
    PatientEffects.EffectHandles.Add(CompletedTag, Handle);
}


FGameplayTagContainer UEMRExamQueueSubsystem::GetCompletedExamTagsOnPatient(AEMRPatient* Patient) const
{
    FGameplayTagContainer Result;
    if (!Patient)
    {
        return Result;
    }

    if (const UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent())
    {
        FGameplayTagContainer OwnedTags;
        ASC->GetOwnedGameplayTags(OwnedTags);
        for (const FGameplayTag& Tag : OwnedTags)
        {
            if (Tag.MatchesTag(EMRTags::Patient::Exam::Completed::Root))
            {
                Result.AddTag(Tag);
            }
        }
    }

    return Result;
}


FGameplayTagContainer UEMRExamQueueSubsystem::GetRequiredExamCompletionTagsForPatient(AEMRPatient* Patient) const
{
    if (!Patient)
    {
            return FGameplayTagContainer::EmptyContainer;
    }

    if (CachedExamRequirements.Num() == 0)
    {
            BuildExamRequirementMappingsCache();
    }

    const UEMRPatientData* PatientData = Patient->GetPatientData();
    if (!PatientData)
    {
            return FGameplayTagContainer::EmptyContainer;
    }

    const FGameplayTagContainer Pathologies = PatientData->GetPathologies();
    FGameplayTagContainer RequiredTags;

    for (const FEMRExamRequirementCacheEntry& Entry : CachedExamRequirements)
    {
        if (!Entry.Pathology.IsValid())
        {
            continue;
        }

        for (const FGameplayTag& Pathology : Pathologies)
        {
            if (Pathology.MatchesTagExact(Entry.Pathology))
            {
                RequiredTags.AppendTags(Entry.RequiredCompletionTags);
                break;
            }
        }
    }

    return RequiredTags;
}


FGameplayTagContainer UEMRExamQueueSubsystem::GetRequiredExamMachineTagsForPatient(AEMRPatient* Patient) const
{
	if (!Patient)
	{
	    return FGameplayTagContainer::EmptyContainer;
	}

	if (CachedExamRequirements.Num() == 0)
	{
	        BuildExamRequirementMappingsCache();
	}

	const UEMRPatientData* PatientData = Patient->GetPatientData();
	if (!PatientData)
	{
	        return FGameplayTagContainer::EmptyContainer;
	}

	const FGameplayTagContainer Pathologies = PatientData->GetPathologies();
	FGameplayTagContainer RequiredTags;

	for (const FEMRExamRequirementCacheEntry& Entry : CachedExamRequirements)
	{
        if (!Entry.Pathology.IsValid())
        {
            continue;
        }

	        for (const FGameplayTag& Pathology : Pathologies)
	        {
                if (Pathology.MatchesTagExact(Entry.Pathology))
                {
                	RequiredTags.AppendTags(Entry.RequiredMachineTags);
                	break;
                }
	        }
	}

	return RequiredTags;
}


FGameplayTag UEMRExamQueueSubsystem::ConvertExamMachineTagToCompletionTag(const FGameplayTag& ExamTag) const
{
    if (!ExamTag.IsValid())
    {
        return FGameplayTag::EmptyTag;
    }

    if (CachedExamCompletionMappings.Num() == 0)
    {
        BuildExamCompletionMappingsCache();
    }

    for (const FEMRExamMachineCompletionMapping& Mapping : CachedExamCompletionMappings)
    {
        if (!Mapping.ExamMachineTag.IsValid() || !Mapping.CompletionTag.IsValid())
        {
            continue;
        }
    	
        if (ExamTag.MatchesTagExact(Mapping.ExamMachineTag))
        {
            return Mapping.CompletionTag;
        }
    }

    return FGameplayTag::EmptyTag;
}


FGameplayTag UEMRExamQueueSubsystem::ConvertCompletionTagToExamMachineTag(const FGameplayTag& CompletedTag) const
{
    if (!CompletedTag.IsValid())
    {
        return FGameplayTag::EmptyTag;
    }

    if (CachedExamCompletionMappings.Num() == 0)
    {
        BuildExamCompletionMappingsCache();
    }

    for (const FEMRExamMachineCompletionMapping& Mapping : CachedExamCompletionMappings)
    {
        if (!Mapping.ExamMachineTag.IsValid() || !Mapping.CompletionTag.IsValid())
        {
        	continue;
        }
    	
        if (CompletedTag.MatchesTagExact(Mapping.CompletionTag))
        {
            return Mapping.ExamMachineTag;
        }
    }

    return FGameplayTag::EmptyTag;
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
    TArray<FEMRExamQueueMapping*> Rows;
    MappingTable->GetAllRows(Context, Rows);

    for (const FEMRExamQueueMapping* Row : Rows)
    {
        if (!Row)
        {
            continue;
        }

        CachedExamQueueMappings.Add(*Row);
    }
}


void UEMRExamQueueSubsystem::BuildExamRequirementMappingsCache() const
{
    CachedExamRequirements.Reset();

    TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
    UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig);

    if (LoadedSubsystemConfig.Num() <= 0)
    {
            UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] SubsystemConfig not loaded"));
            return;
    }

    UDataTable* MappingTable = LoadedSubsystemConfig[0]->GetExamRequirementsFromPathologyTable();
    if (!MappingTable)
    {
            UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] Exam requirements table is not set"));
            return;
    }

    static const FString Context(TEXT("ExamRequirementMappings"));
    TArray<FEMRExamRequirementsForPathologyMapping*> Rows;
    MappingTable->GetAllRows(Context, Rows);

    for (const FEMRExamRequirementsForPathologyMapping* Row : Rows)
    {
	    if (!Row || !Row->Pathology.IsValid())
	    {
	        continue;
	    }

        FEMRExamRequirementCacheEntry& Entry = CachedExamRequirements.Emplace_GetRef();
        Entry.Pathology = Row->Pathology;
        Entry.RequiredMachineTags = Row->RequiredExams;
        Entry.bMatchByHierarchy = Row->bMatchByHierarchy;

        for (const FGameplayTag& ExamTag : Row->RequiredExams)
        {
            const FGameplayTag CompletedTag = ConvertExamMachineTagToCompletionTag(ExamTag);
            if (CompletedTag.IsValid())
            {
                Entry.RequiredCompletionTags.AddTag(CompletedTag);
            }
        }
    }
}


void UEMRExamQueueSubsystem::BuildExamCompletionMappingsCache() const
{
	CachedExamCompletionMappings.Reset();

	TArray<const UEMRSubsystemConfig*> LoadedSubsystemConfig;
	UEMRAssetManager::Get().CollectLoadedSubsystemConfig(LoadedSubsystemConfig);

	if (LoadedSubsystemConfig.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] SubsystemConfig not loaded"));
		return;
	}

	UDataTable* MappingTable = LoadedSubsystemConfig[0]->GetExamCompletionMappingTable();
	if (!MappingTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] Exam completion mapping table is not set"));
		return;
	}

	static const FString Context(TEXT("ExamCompletionMappings"));
	TArray<FEMRExamMachineCompletionMapping*> Rows;
	MappingTable->GetAllRows(Context, Rows);

	for (const FEMRExamMachineCompletionMapping* Row : Rows)
	{
		if (!Row || !Row->ExamMachineTag.IsValid() || !Row->CompletionTag.IsValid())
		{
			continue;
		}

		CachedExamCompletionMappings.Add(*Row);
	}
}


void UEMRExamQueueSubsystem::LoadSubsystemConfig()
{
    UEMRAssetManager::Get().LoadSubsystemConfig(FStreamableDelegate::CreateUObject(this, &ThisClass::OnLoadedSubsystemConfig));
}


void UEMRExamQueueSubsystem::OnLoadedSubsystemConfig()
{
    RebuildExamQueueMappingsCache();
    BuildExamRequirementMappingsCache();
    BuildExamCompletionMappingsCache();
}
