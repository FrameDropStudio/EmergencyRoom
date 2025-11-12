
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
    ExamQueues.Empty();
    Super::Deinitialize();
    UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Deinitialized"));
}


void UEMRExamQueueSubsystem::EnqueuePatientForExams(AEMRPatient* Patient, const TArray<FGameplayTag>& ExamTags)
{
	if (!Patient || ExamTags.Num() == 0)
	{
		return;
	}

	// Add Patient to Queues
	for (const FGameplayTag& ExamTag : ExamTags)
	{
		TArray<AEMRPatient*>& Queue = ExamQueues.FindOrAdd(ExamTag);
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


AEMRPatient* UEMRExamQueueSubsystem::DequeueNextPatient(FGameplayTag ExamTag)
{
    if (!ExamTag.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[ExamQueueSubsystem] Cannot dequeue with invalid tag"));
        return nullptr;
    }

    TArray<AEMRPatient*>* Queue = ExamQueues.Find(ExamTag);
    if (!Queue || Queue->Num() == 0)
    {
        return nullptr;
    }

    // Remove first Patient of the Queue
    AEMRPatient* Patient = (*Queue)[0];
    Queue->RemoveAt(0);

    if (Patient)
    {
        RemoveQueueTagFromPatient(Patient, ExamTag);
        UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Dequeued patient %s from %s (remaining: %d)"),
            *Patient->GetName(), *ExamTag.ToString(), Queue->Num());
    }

    return Patient;
}


bool UEMRExamQueueSubsystem::IsQueueEmpty(FGameplayTag ExamTag) const
{
    const TArray<AEMRPatient*>* Queue = ExamQueues.Find(ExamTag);
    return !Queue || Queue->Num() == 0;
}


int32 UEMRExamQueueSubsystem::GetQueueSize(FGameplayTag ExamTag) const
{
    const TArray<AEMRPatient*>* Queue = ExamQueues.Find(ExamTag);
    return Queue ? Queue->Num() : 0;
}


void UEMRExamQueueSubsystem::RemovePatientFromAllQueues(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Removing patient %s from all queues"), *Patient->GetName());

    for (auto& Pair : ExamQueues)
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


TArray<AEMRPatient*> UEMRExamQueueSubsystem::GetPatientsInQueue(FGameplayTag ExamTag) const
{
    const TArray<AEMRPatient*>* Queue = ExamQueues.Find(ExamTag);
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
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::XRay, EMRTags::Patient::Queue::WaitingForXRay);
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::CTScan, EMRTags::Patient::Queue::WaitingForCTScan);
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::Ultrasound, EMRTags::Patient::Queue::WaitingForUltrasound);
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::Electrocardiogram, EMRTags::Patient::Queue::WaitingForElectrocardiogram);
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::Oximeter, EMRTags::Patient::Queue::WaitingForOximeter);
    	
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::BloodTest, EMRTags::Patient::Queue::WaitingForLabAnalyzer);
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::UrineDipstick, EMRTags::Patient::Queue::WaitingForLabAnalyzer);
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::Troponin, EMRTags::Patient::Queue::WaitingForLabAnalyzer);
        ExamToQueueMap.Add(EMRTags::Abilities::Exam::Glucose, EMRTags::Patient::Queue::WaitingForLabAnalyzer);
    }

    const FGameplayTag* QueueTag = ExamToQueueMap.Find(ExamTag);
    return QueueTag ? *QueueTag : FGameplayTag::EmptyTag;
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
		ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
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
	// TODO: Implémenter quand les machines seront créées
	// Pour l'instant, on log juste pour debug
	UE_LOG(LogTemp, Log, TEXT("[ExamQueueSubsystem] Would notify machines of type %s"), *ExamTag.ToString());
    
	// Future implémentation :
	// - Récupérer toutes les machines du type ExamTag
	// - Appeler leur méthode CheckQueue() ou TriggerQueueCheck()
	// - Permet aux machines de commencer immédiatement si disponibles
}