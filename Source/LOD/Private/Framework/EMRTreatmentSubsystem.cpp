
#include "Framework/EMRTreatmentSubsystem.h"

#include "Machines/EMRTreatmentBed.h"
#include "AI/EMRPatient.h"
#include "AI/EMRAIController.h"
#include "EMRTags.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Data/Patient/EMRPatientData.h"


void UEMRTreatmentSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Initialized"));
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
			BB->SetValueAsRotator("TreatmentBedRotation", Bed->GetPatientWaitPointRotation());        }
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

		// ✅ DEBUG : Confirme que l'effet a été appliqué
		UE_LOG(LogTemp, Log, TEXT("[TreatmentSubsystem] Applied phase effect for tag: %s"),
			*PhaseTag.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[TreatmentSubsystem] Failed to create spec for phase effect"));
	}
}
