#include "Environment/EMRWaitingRoomManagerComponent.h"

#include "Environment/EMRWaitingSeatComponent.h"
#include "Environment/EMRWaitingRoomArea.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GAS/EMRTags.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectIterator.h"
#include "AbilitySystemComponent.h"
#include "Characters/Patient/EMRPatient.h"
#include "GAS/Attributes/EMRPatientAttributeSet.h"
#include "Subsystems/EMRTreatmentSubsystem.h"
#include "Subsystems/EMRExamQueueSubsystem.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Data/EMREconomySystemGenerics.h"
#include "Framework/EMRAssetManager.h"
#include "Framework/EMRRunGameState.h"

UEMRWaitingRoomManagerComponent::UEMRWaitingRoomManagerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(false);
}

void UEMRWaitingRoomManagerComponent::BeginPlay()
{
    Super::BeginPlay();

    if (bAutoRegisterSeats)
    {
        AutoRegisterSeats();
    }
}

void UEMRWaitingRoomManagerComponent::RegisterSeat(UEMRWaitingSeatComponent* Seat)
{
    if (!Seat || RegisteredSeats.Contains(Seat))
    {
        return;
    }

    RegisteredSeats.Add(Seat);

    if (Seat->IsFree())
    {
        if (FEMRWaitingPatientEntry* QueuedEntry = FindOldestQueuedEntry())
        {
            AssignSeatToQueuedEntry(*QueuedEntry, Seat);
        }
    }
}

void UEMRWaitingRoomManagerComponent::UnregisterSeat(UEMRWaitingSeatComponent* Seat)
{
    if (!Seat)
    {
        return;
    }

    ReleaseSeat(Seat);
    RegisteredSeats.Remove(Seat);
}

bool UEMRWaitingRoomManagerComponent::AssignSeatToPatient(AActor* Patient)
{
    UEMRWaitingSeatComponent* AssignedSeat = nullptr;
    return RequestSeatForPatient(Patient, AssignedSeat);
}

bool UEMRWaitingRoomManagerComponent::RequestSeatForPatient(AActor* Patient, UEMRWaitingSeatComponent*& OutSeat)
{
    OutSeat = nullptr;

    if (!Patient)
    {
        return false;
    }

    if (FEMRWaitingPatientEntry* ExistingEntry = FindEntryByPatient(Patient))
    {
        OutSeat = ExistingEntry->Seat.Get();
        if (OutSeat)
        {
            RegisterPatientPatienceListener(Patient);
        }
        return OutSeat != nullptr;
    }

    for (UEMRWaitingSeatComponent* Seat : RegisteredSeats)
    {
        if (Seat && Seat->IsFree())
        {
            OutSeat = Seat;
            return AssignSpecificSeatToPatient(Seat, Patient);
        }
    }

    FEMRWaitingPatientEntry& Entry = WaitingPatients.AddDefaulted_GetRef();
    Entry.Patient = Patient;
    Entry.Seat = nullptr;
    Entry.ArrivalTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    return false;
}

bool UEMRWaitingRoomManagerComponent::AssignSpecificSeatToPatient(UEMRWaitingSeatComponent* Seat, AActor* Patient)
{
    if (!Seat || !Patient || !Seat->IsFree())
    {
        return false;
    }

    if (RegisteredSeats.Contains(Seat) == false)
    {
        RegisterSeat(Seat);
    }

    if (FindEntryByPatient(Patient))
    {
        return false;
    }

    if (!Seat->ReserveSeat(Patient))
    {
        return false;
    }

    FEMRWaitingPatientEntry& Entry = WaitingPatients.AddDefaulted_GetRef();
    Entry.Patient = Patient;
    Entry.Seat = Seat;
    Entry.ArrivalTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

    RegisterPatientPatienceListener(Patient);
    OnSeatAssigned.Broadcast(Seat, Patient);
    return true;
}

void UEMRWaitingRoomManagerComponent::ReleaseSeat(UEMRWaitingSeatComponent* Seat, AActor* ReleasingActor)
{
    FEMRWaitingPatientEntry* Entry = FindEntryBySeat(Seat);
    if (!Seat && !Entry)
    {
        return;
    }

    if (Seat && (Seat->IsReserved() || Seat->IsOccupied()))
    {
        Seat->ReleaseSeat(ReleasingActor);
    }

    if (Entry)
    {
        if (Entry->Patient.IsValid())
        {
            UnregisterPatientPatienceListener(Entry->Patient.Get());
        }

        const int32 EntryIndex = static_cast<int32>(Entry - WaitingPatients.GetData());
        WaitingPatients.RemoveAtSwap(EntryIndex);
    }

    OnSeatReleased.Broadcast(Seat);

    if (Seat->IsFree())
    {
        if (FEMRWaitingPatientEntry* QueuedEntry = FindOldestQueuedEntry())
        {
            AssignSeatToQueuedEntry(*QueuedEntry, Seat);
        }
    }
}

void UEMRWaitingRoomManagerComponent::CallPatient(AActor* Patient)
{
    FEMRWaitingPatientEntry* Entry = FindEntryByPatient(Patient);
    if (!Entry)
    {
        return;
    }

    const int32 EntryIndex = static_cast<int32>(Entry - WaitingPatients.GetData());

    if (UEMRWaitingSeatComponent* Seat = Entry->Seat.Get())
    {
        ReleaseSeat(Seat, Patient);
    }
    else
    {
        if (Entry->Patient.IsValid())
        {
            UnregisterPatientPatienceListener(Entry->Patient.Get());
        }
        WaitingPatients.RemoveAtSwap(EntryIndex);
    }
    OnPatientCalled.Broadcast(Patient);
}

UEMRWaitingSeatComponent* UEMRWaitingRoomManagerComponent::GetSeatForPatient(const AActor* Patient) const
{
    if (const FEMRWaitingPatientEntry* Entry = WaitingPatients.FindByPredicate([Patient](const FEMRWaitingPatientEntry& InEntry)
        { return InEntry.Patient.Get() == Patient; }))
    {
        return Entry->Seat.Get();
    }

    return nullptr;
}

TArray<FEMRWaitingPatientEntry> UEMRWaitingRoomManagerComponent::GetNextCallablePatients(int32 MaxResults) const
{
    TArray<FEMRWaitingPatientEntry> SortedEntries = WaitingPatients;
    SortedEntries.Sort([](const FEMRWaitingPatientEntry& Lhs, const FEMRWaitingPatientEntry& Rhs)
    {
        return Lhs.ArrivalTime < Rhs.ArrivalTime;
    });

    if (MaxResults > 0 && SortedEntries.Num() > MaxResults)
    {
        SortedEntries.SetNum(MaxResults);
    }

    return SortedEntries;
}

void UEMRWaitingRoomManagerComponent::AutoRegisterSeats()
{
    TArray<UEMRWaitingSeatComponent*> SeatComponents;
    GatherSeatComponentsFromOwner(SeatComponents);
    GatherSeatComponentsFromAttachedActors(SeatComponents);

    if (bSearchAreaVolumeForSeats)
    {
        GatherSeatComponentsFromAreaVolume(SeatComponents);
    }

    for (UEMRWaitingSeatComponent* SeatComponent : SeatComponents)
    {
        RegisterSeat(SeatComponent);
    }
}

FEMRWaitingPatientEntry* UEMRWaitingRoomManagerComponent::FindEntryBySeat(const UEMRWaitingSeatComponent* Seat)
{
    return WaitingPatients.FindByPredicate([Seat](const FEMRWaitingPatientEntry& Entry)
    {
        return Entry.Seat.Get() == Seat;
    });
}

FEMRWaitingPatientEntry* UEMRWaitingRoomManagerComponent::FindEntryByPatient(const AActor* Patient)
{
    return WaitingPatients.FindByPredicate([Patient](const FEMRWaitingPatientEntry& Entry)
    {
        return Entry.Patient.Get() == Patient;
    });
}

FEMRWaitingPatientEntry* UEMRWaitingRoomManagerComponent::FindOldestQueuedEntry()
{
    FEMRWaitingPatientEntry* OldestEntry = nullptr;
    float OldestArrival = TNumericLimits<float>::Max();

    for (FEMRWaitingPatientEntry& Entry : WaitingPatients)
    {
        if (Entry.Seat.IsValid())
        {
            continue;
        }

        if (Entry.ArrivalTime < OldestArrival)
        {
            OldestArrival = Entry.ArrivalTime;
            OldestEntry = &Entry;
        }
    }

    return OldestEntry;
}

bool UEMRWaitingRoomManagerComponent::AssignSeatToQueuedEntry(FEMRWaitingPatientEntry& Entry, UEMRWaitingSeatComponent* Seat)
{
    if (!Seat || !Seat->IsFree() || !Entry.Patient.IsValid())
    {
        return false;
    }

    if (!Seat->ReserveSeat(Entry.Patient.Get()))
    {
        return false;
    }

    Entry.Seat = Seat;
    RegisterPatientPatienceListener(Entry.Patient.Get());
    OnSeatAssigned.Broadcast(Seat, Entry.Patient.Get());
    NotifyQueuedPatient(Entry.Patient.Get(), Seat);
    return true;
}

void UEMRWaitingRoomManagerComponent::NotifyQueuedPatient(AActor* PatientActor, UEMRWaitingSeatComponent* Seat) const
{
    if (!PatientActor || !Seat)
    {
        return;
    }

    const IAbilitySystemInterface* AbilitySystemInterface = Cast<IAbilitySystemInterface>(PatientActor);
    if (!AbilitySystemInterface)
    {
        return;
    }

    if (UAbilitySystemComponent* ASC = AbilitySystemInterface->GetAbilitySystemComponent())
    {
        FGameplayEventData EventData;
        EventData.EventTag = EMRTags::Abilities::MoveToSeat;
        EventData.Target = PatientActor;
        EventData.OptionalObject = Seat;
        ASC->HandleGameplayEvent(EventData.EventTag, &EventData);
    }
}

void UEMRWaitingRoomManagerComponent::RegisterPatientPatienceListener(AActor* Patient)
{
    const TWeakObjectPtr<AActor> PatientKey = Patient;

    if (!Patient || PatientPatienceDelegateHandles.Contains(PatientKey))
    {
        return;
    }

    AEMRPatient* EMRPatient = Cast<AEMRPatient>(Patient);
    if (!EMRPatient || !EMRPatient->HasAuthority())
    {
        return;
    }

    UAbilitySystemComponent* ASC = EMRPatient->GetAbilitySystemComponent();
    if (!ASC)
    {
        return;
    }

    const FDelegateHandle DelegateHandle = ASC->GetGameplayAttributeValueChangeDelegate(UEMRPatientAttributeSet::GetPatienceAttribute())
        .AddLambda([this, EMRPatient](const FOnAttributeChangeData& ChangeData)
        {
            OnPatientPatienceChanged(EMRPatient, ChangeData);
        });

    PatientPatienceDelegateHandles.Add(PatientKey, DelegateHandle);
}

void UEMRWaitingRoomManagerComponent::UnregisterPatientPatienceListener(AActor* Patient)
{
    const TWeakObjectPtr<AActor> PatientKey = Patient;

    if (FDelegateHandle* Handle = PatientPatienceDelegateHandles.Find(PatientKey))
    {
        if (const AEMRPatient* EMRPatient = Cast<AEMRPatient>(Patient))
        {
            if (UAbilitySystemComponent* ASC = EMRPatient->GetAbilitySystemComponent())
            {
                ASC->GetGameplayAttributeValueChangeDelegate(UEMRPatientAttributeSet::GetPatienceAttribute()).Remove(*Handle);
            }
        }

        PatientPatienceDelegateHandles.Remove(PatientKey);
    }
}

void UEMRWaitingRoomManagerComponent::OnPatientPatienceChanged(AEMRPatient* Patient, const FOnAttributeChangeData& ChangeData)
{
    if (!Patient || !Patient->HasAuthority())
    {
        return;
    }

    if (ChangeData.NewValue > 0.f)
    {
        return;
    }

    UnregisterPatientPatienceListener(Patient);

    if (FEMRWaitingPatientEntry* Entry = FindEntryByPatient(Patient))
    {
        if (UEMRWaitingSeatComponent* Seat = Entry->Seat.Get())
        {
            ReleaseSeat(Seat, Patient);
        }
        else
        {
            const int32 EntryIndex = static_cast<int32>(Entry - WaitingPatients.GetData());
            WaitingPatients.RemoveAtSwap(EntryIndex);
        }
    }

    HandlePatientOutOfPatience(Patient);
}

void UEMRWaitingRoomManagerComponent::HandlePatientOutOfPatience(AEMRPatient* Patient)
{
    if (!Patient || !Patient->HasAuthority())
    {
        return;
    }

    UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
    if (ASC && ASC->HasMatchingGameplayTag(EMRTags::Patient::Phase::Leaving))
    {
        return;
    }

    UWorld* World = GetWorld();
    UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
    if (!GameInstance)
    {
        return;
    }

    ApplyReputationPenaltyForPatientLeaving(Patient);

    if (UEMRExamQueueSubsystem* ExamQueueSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>())
    {
        ExamQueueSubsystem->RemovePatientFromAllQueues(Patient);
    }

    if (UEMRTreatmentSubsystem* TreatmentSubsystem = GameInstance->GetSubsystem<UEMRTreatmentSubsystem>())
    {
        TreatmentSubsystem->HandlePatientAbandonment(Patient);
    }
}

void UEMRWaitingRoomManagerComponent::ApplyReputationPenaltyForPatientLeaving(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const UEMRPatientData* PatientData = Patient->GetPatientData();
    const float ReputationPenaltyAmount = PatientData ? PatientData->GetFullReputationReward() : 0.f;
    if (ReputationPenaltyAmount <= 0.f)
    {
        return;
    }

    AEMRRunGameState* RunGameState = World->GetGameState<AEMRRunGameState>();
    UAbilitySystemComponent* TeamASC = RunGameState ? RunGameState->GetAbilitySystemComponent() : nullptr;
    if (!TeamASC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[WaitingRoomManager] Team ASC not available for reputation penalty"));
        return;
    }

    TArray<const UEMREconomySystemGenerics*> LoadedEconomy;
    if (!UEMRAssetManager::Get().CollectLoadedEconomySystemGenerics(LoadedEconomy) || LoadedEconomy.Num() <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[WaitingRoomManager] EconomySystemGenerics not loaded for penalty"));
        return;
    }

    const UEMREconomySystemGenerics* EconomyConfig = LoadedEconomy[0];
    if (!EconomyConfig)
    {
        return;
    }

    const TSubclassOf<UGameplayEffect> RemoveReputationEffect = EconomyConfig->GetRemoveReputationEffect();
    if (!RemoveReputationEffect)
    {
        UE_LOG(LogTemp, Warning, TEXT("[WaitingRoomManager] Missing RemoveReputation config"));
        return;
    }

    FGameplayEffectContextHandle ReputationPenaltyContext = TeamASC->MakeEffectContext();
    ReputationPenaltyContext.AddSourceObject(Patient);

    FGameplayEffectSpecHandle PenaltySpecHandle = TeamASC->MakeOutgoingSpec(RemoveReputationEffect, 1.0f, ReputationPenaltyContext);
    if (PenaltySpecHandle.IsValid())
    {
        PenaltySpecHandle.Data->SetSetByCallerMagnitude(EMRTags::SetByCaller::RemoveReputation, ReputationPenaltyAmount);
        TeamASC->ApplyGameplayEffectSpecToSelf(*PenaltySpecHandle.Data.Get());
    }
}

void UEMRWaitingRoomManagerComponent::GatherSeatComponentsFromOwner(TArray<UEMRWaitingSeatComponent*>& OutSeats) const
{
    if (const AActor* OwnerActor = GetOwner())
    {
        TInlineComponentArray<UEMRWaitingSeatComponent*> OwnerSeatComponents;
        OwnerActor->GetComponents(OwnerSeatComponents);
        OutSeats.Append(OwnerSeatComponents);
    }
}

void UEMRWaitingRoomManagerComponent::GatherSeatComponentsFromAttachedActors(TArray<UEMRWaitingSeatComponent*>& OutSeats) const
{
    if (const AActor* OwnerActor = GetOwner())
    {
        TArray<AActor*> AttachedActors;
        OwnerActor->GetAttachedActors(AttachedActors);

        for (AActor* Attached : AttachedActors)
        {
            if (!Attached)
            {
                continue;
            }

            TInlineComponentArray<UEMRWaitingSeatComponent*> AttachedSeatComponents;
            Attached->GetComponents(AttachedSeatComponents);
            OutSeats.Append(AttachedSeatComponents);
        }
    }
}

void UEMRWaitingRoomManagerComponent::GatherSeatComponentsFromAreaVolume(TArray<UEMRWaitingSeatComponent*>& OutSeats) const
{
    const AEMRWaitingRoomArea* WaitingRoomArea = Cast<AEMRWaitingRoomArea>(GetOwner());
    if (!WaitingRoomArea)
    {
        return;
    }

    const UBoxComponent* AreaVolume = WaitingRoomArea->GetAreaVolume();
    if (!AreaVolume)
    {
        return;
    }

    const FBoxSphereBounds Bounds = AreaVolume->Bounds;
    const FBox AreaBox = Bounds.GetBox();

    for (TObjectIterator<UEMRWaitingSeatComponent> It; It; ++It)
    {
        UEMRWaitingSeatComponent* SeatComponent = *It;
        if (!SeatComponent || SeatComponent->GetWorld() != GetWorld())
        {
            continue;
        }

        if (AreaBox.IsInsideOrOn(SeatComponent->GetComponentLocation()))
        {
            OutSeats.Add(SeatComponent);
        }
    }
}

