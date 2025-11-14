
#include "Framework/EMRExamQueueSubsystem.h"

#include "AI/EMRPatient.h"
#include "EMRTags.h"
#include "AbilitySystemComponent.h"
#include "Data/Patient/EMRPatientData.h"


void UEMRExamQueueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
	
    UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Initialized"));
}


void UEMRExamQueueSubsystem::Deinitialize()
{
    ExamQueueMap.Empty();
    Super::Deinitialize();
    UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Deinitialized"));
}


void UEMRExamQueueSubsystem::AddPatientToExamQueue(AEMRPatient* Patient, const TArray<FGameplayTag>& ExamTags)
{
	UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem::AddPatientToExamQueue] Called on %s"), 
	GetWorld()->GetNetMode() == NM_Client ? TEXT("CLIENT") : TEXT("SERVER"));
	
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

	UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] Received %d exam tags for patient %s:"),
		ExamTags.Num(), *Patient->GetName());

	for (int32 i = 0; i < ExamTags.Num(); i++)
	{
		UE_LOG(LogTemp, Warning, TEXT("  [%d] Tag: %s"), i, *ExamTags[i].ToString());
	}
	
	// Add Patient to Queues
	for (const FGameplayTag& ExamTag : ExamTags)
	{
		TArray<AEMRPatient*>& Queue = ExamQueueMap.FindOrAdd(ExamTag);
		Queue.Add(Patient);

		UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Added to queue %s (size: %d)"), 
			*ExamTag.ToString(), Queue.Num());
		
		ApplyQueueTagToPatient(Patient, ExamTag);
	}

	// Change Patient Phase
	FGameplayTag PhaseTag = EMRTags::Patient::Phase::WaitingExam;
	ApplyPhaseEffect(Patient, PhaseTag);

	UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] Notifying machines for %d exam types"), 
	ExamTags.Num());
	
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

    // Remove first Patient of the Queue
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
	UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] Looking for patient %s in queue %s"), 
	   *Patient->GetName(), *ExamType.ToString());

	if (!Queue)
	{
		UE_LOG(LogTemp, Error, TEXT("[ExamQueue] ❌ Queue not found for exam type: %s"), *ExamType.ToString());
        
		// ✅ Log : Afficher toutes les files existantes
		UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] Available queues:"));
		for (const auto& Pair : ExamQueueMap)
		{
			UE_LOG(LogTemp, Warning, TEXT("  - %s (size: %d)"), *Pair.Key.ToString(), Pair.Value.Num());
		}
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] ✅ Queue found with %d patients"), Queue->Num());

	for (int32 i = 0; i < Queue->Num(); i++)
	{
		AEMRPatient* QueuedPatient = (*Queue)[i];
		UE_LOG(LogTemp, Warning, TEXT("  [%d] Patient: %s (ptr: %p)"), 
			i, 
			QueuedPatient ? *QueuedPatient->GetName() : TEXT("NULL"),
			QueuedPatient);
	}

	UE_LOG(LogTemp, Warning, TEXT("[ExamQueue] Searching for patient ptr: %p"), Patient);
	
	if (Queue->Contains(Patient))
	{
		UE_LOG(LogTemp, Log, TEXT("[ExamQueue] ✅ Patient %s FOUND in queue"), *Patient->GetName());
        
		Queue->Remove(Patient);
		RemoveQueueTagFromPatient(Patient, ExamType);

		UE_LOG(LogTemp, Log, TEXT("[ExamQueue] Patient %s completed exam %s (Success: %s)"),
			*Patient->GetName(), *ExamType.ToString(), bSuccess ? TEXT("Yes") : TEXT("No"));

		FGameplayTag NewPhaseTag = bSuccess ? EMRTags::Patient::Phase::ExamCompleted : EMRTags::Patient::Phase::WaitingExam;
		ChangePatientPhaseTag(Patient, NewPhaseTag);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[ExamQueue] ❌ Patient %s NOT found in queue for exam %s"), 
			*Patient->GetName(), *ExamType.ToString());
	}
}


void UEMRExamQueueSubsystem::RemovePatientFromAllQueues(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Removing patient %s from all queues"), *Patient->GetName());

    for (auto& Pair : ExamQueueMap)
    {
        FGameplayTag ExamTag = Pair.Key;
        TArray<AEMRPatient*>& Queue = Pair.Value;

        if (Queue.Remove(Patient) > 0)
        {
            RemoveQueueTagFromPatient(Patient, ExamTag);
            UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Removed patient from queue %s"), *ExamTag.ToString());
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

	UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Applied queue effect for %s to patient %s"),
		   *ExamTag.ToString(), *Patient->GetName());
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

	UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Removed queue effect from patient %s"),
		   *Patient->GetName());
}


FGameplayTag UEMRExamQueueSubsystem::GetQueueTagForExam(FGameplayTag ExamTag) const
{
    static TMap<FGameplayTag, FGameplayTag> ExamToQueueMap;

    if (ExamToQueueMap.Num() == 0)
    {
        ExamToQueueMap.Add(EMRTags::Machine::XRay::Root, EMRTags::Patient::Queue::WaitingForXRay);
        ExamToQueueMap.Add(EMRTags::Machine::CTScan::Root, EMRTags::Patient::Queue::WaitingForCTScan);
        ExamToQueueMap.Add(EMRTags::Machine::Ultrasound::Root, EMRTags::Patient::Queue::WaitingForUltrasound);
        ExamToQueueMap.Add(EMRTags::Machine::Electrocardiogram::Root, EMRTags::Patient::Queue::WaitingForElectrocardiogram);
        ExamToQueueMap.Add(EMRTags::Machine::Oximeter::Root, EMRTags::Patient::Queue::WaitingForOximeter);
    	
        ExamToQueueMap.Add(EMRTags::Machine::LabAnalyzer::Root, EMRTags::Patient::Queue::WaitingForLabAnalyzer);
        ExamToQueueMap.Add(EMRTags::Machine::LabAnalyzer::Root, EMRTags::Patient::Queue::WaitingForLabAnalyzer);
        ExamToQueueMap.Add(EMRTags::Machine::LabAnalyzer::Root, EMRTags::Patient::Queue::WaitingForLabAnalyzer);
        ExamToQueueMap.Add(EMRTags::Machine::LabAnalyzer::Root, EMRTags::Patient::Queue::WaitingForLabAnalyzer);
    }

    for (const auto& Pair : ExamToQueueMap)
    {
        if (ExamTag.MatchesTag(Pair.Key) || Pair.Key.MatchesTag(ExamTag))
        {
            return Pair.Value;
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

	UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Stored effect handle for %s on patient %s"), *ExamTag.ToString(), *Patient->GetName());
}


void UEMRExamQueueSubsystem::NotifyMachinesOfType(FGameplayTag ExamTag)
{
	if (!ExamTag.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[ExamQueueSubsystem::NotifyMachines] Invalid ExamTag"));
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem::NotifyMachines] Broadcasting for %s on %s"), 
	*ExamTag.ToString(), 
	GetWorld()->GetNetMode() == NM_Client ? TEXT("CLIENT") : TEXT("SERVER"));

	int32 ListenerCount = OnPatientAddedToExamQueue.IsBound() ? 1 : 0;
	UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] Delegate has %d listeners"), ListenerCount);
	
	OnPatientAddedToExamQueue.Broadcast(ExamTag);

	UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Broadcast complete for: %s"), *ExamTag.ToString());
}
