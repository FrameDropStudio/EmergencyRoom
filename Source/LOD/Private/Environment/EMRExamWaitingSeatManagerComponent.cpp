#include "Environment/EMRExamWaitingSeatManagerComponent.h"

#include "Environment/EMRExamWaitingArea.h"
#include "Environment/EMRWaitingRoomArea.h"
#include "Environment/EMRWaitingSeatComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "GAS/EMRTags.h"
#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "NavigationSystem.h"
#include "Net/UnrealNetwork.h"
#include "Subsystems/EMRExamQueueSubsystem.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogExamWaitingSeatManager, Log, All);

UEMRExamWaitingSeatManagerComponent::UEMRExamWaitingSeatManagerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);
}

void UEMRExamWaitingSeatManagerComponent::BeginPlay()
{
    Super::BeginPlay();

    if (bAutoRegisterSeats)
    {
        AutoRegisterSeats();
        UE_LOG(LogExamWaitingSeatManager, Log, TEXT("[ExamWaiting] Auto-registered %d seats on %s"), RegisteredSeats.Num(), *GetOwner()->GetName());
    }

    if (UWorld* World = GetWorld())
    {
        if (UGameInstance* GameInstance = World->GetGameInstance())
        {
            if (UEMRExamQueueSubsystem* ExamQueueSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>())
            {
                ExamQueueSubsystem->RegisterExamWaitingSeatManager(this);
            }
        }
    }
}

void UEMRExamWaitingSeatManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        if (UGameInstance* GameInstance = World->GetGameInstance())
        {
            if (UEMRExamQueueSubsystem* ExamQueueSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>())
            {
                ExamQueueSubsystem->UnregisterExamWaitingSeatManager(this);
            }
        }
    }

    Super::EndPlay(EndPlayReason);
}

void UEMRExamWaitingSeatManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UEMRExamWaitingSeatManagerComponent, RegisteredSeats);
    DOREPLIFETIME(UEMRExamWaitingSeatManagerComponent, WaitingPatients);
}

void UEMRExamWaitingSeatManagerComponent::RegisterSeat(UEMRWaitingSeatComponent* Seat)
{
    if (!Seat || RegisteredSeats.Contains(Seat))
    {
        UE_LOG(LogExamWaitingSeatManager, VeryVerbose, TEXT("[ExamWaiting] Skip register seat (invalid or already registered)."));
        return;
    }

    RegisteredSeats.Add(Seat);
    UE_LOG(LogExamWaitingSeatManager, Log, TEXT("[ExamWaiting] Registered seat %s | Total=%d"), *Seat->GetName(), RegisteredSeats.Num());

    ValidateSeatApproach(Seat);

    if (Seat->IsFree())
    {
        if (FEMRExamWaitingPatientEntry* QueuedEntry = FindOldestQueuedEntry())
        {
            AssignSpecificSeatToPatient(Seat, QueuedEntry->Patient.Get(), QueuedEntry->ExamTag);
        }
    }
}

void UEMRExamWaitingSeatManagerComponent::UnregisterSeat(UEMRWaitingSeatComponent* Seat)
{
    if (!Seat)
    {
        UE_LOG(LogExamWaitingSeatManager, Warning, TEXT("[ExamWaiting] Attempted to unregister null seat."));
        return;
    }

    UE_LOG(LogExamWaitingSeatManager, Log, TEXT("[ExamWaiting] Unregister seat %s"), *Seat->GetName());
    ReleaseSeatInternal(Seat);
    RegisteredSeats.Remove(Seat);
}

bool UEMRExamWaitingSeatManagerComponent::HandlesExamTag(const FGameplayTag& ExamTag) const
{
    if (!ExamTag.IsValid())
    {
        return false;
    }

    for (const FGameplayTag& ManagedTag : ManagedExamTags)
    {
        if (!ManagedTag.IsValid())
        {
            continue;
        }

        const bool bMatches = bMatchExamTagsByHierarchy ? ExamTag.MatchesTag(ManagedTag) : ExamTag.MatchesTagExact(ManagedTag);
        if (bMatches)
        {
            return true;
        }
    }

    return false;
}

void UEMRExamWaitingSeatManagerComponent::HandlePatientQueuedForExam(AActor* Patient, FGameplayTag ExamTag)
{
    if (!HandlesExamTag(ExamTag))
    {
        return;
    }

    UEMRWaitingSeatComponent* OutSeat = nullptr;
    RequestSeatForPatient(Patient, ExamTag, OutSeat);
}

void UEMRExamWaitingSeatManagerComponent::HandlePatientDequeuedFromExam(AActor* Patient, FGameplayTag ExamTag)
{
    if (!Patient)
    {
        return;
    }

    FEMRExamWaitingPatientEntry* Entry = FindEntryByPatient(Patient);
    if (!Entry)
    {
        return;
    }

    if (Entry->ExamTag != ExamTag && !(bMatchExamTagsByHierarchy && ExamTag.MatchesTag(Entry->ExamTag)))
    {
        return;
    }

    if (UEMRWaitingSeatComponent* Seat = Entry->Seat.Get())
    {
        ReleaseSeatInternal(Seat, Patient);
    }
    else
    {
        const int32 EntryIndex = static_cast<int32>(Entry - WaitingPatients.GetData());
        WaitingPatients.RemoveAtSwap(EntryIndex);
    }
}

UEMRWaitingSeatComponent* UEMRExamWaitingSeatManagerComponent::GetSeatForPatient(const AActor* Patient) const
{
    if (const FEMRExamWaitingPatientEntry* Entry = WaitingPatients.FindByPredicate([Patient](const FEMRExamWaitingPatientEntry& InEntry)
    { return InEntry.Patient.Get() == Patient; }))
    {
        return Entry->Seat.Get();
    }

    return nullptr;
}

bool UEMRExamWaitingSeatManagerComponent::RequestSeatForPatient(AActor* Patient, FGameplayTag ExamTag, UEMRWaitingSeatComponent*& OutSeat)
{
    OutSeat = nullptr;

    if (!Patient || !ExamTag.IsValid())
    {
        UE_LOG(LogExamWaitingSeatManager, Warning, TEXT("[ExamWaiting] RequestSeatForPatient called with invalid input."));
        return false;
    }

    if (FEMRExamWaitingPatientEntry* ExistingEntry = FindEntryByPatient(Patient))
    {
        OutSeat = ExistingEntry->Seat.Get();
        UE_LOG(LogExamWaitingSeatManager, Log, TEXT("[ExamWaiting] Patient %s already queued%s"), *Patient->GetName(), OutSeat ? *FString::Printf(TEXT(" with seat %s"), *OutSeat->GetName()) : TEXT(" without seat"));
        return OutSeat != nullptr;
    }

    for (UEMRWaitingSeatComponent* Seat : RegisteredSeats)
    {
        if (Seat && Seat->IsFree())
        {
            OutSeat = Seat;
            return AssignSpecificSeatToPatient(Seat, Patient, ExamTag);
        }
    }

    FEMRExamWaitingPatientEntry& Entry = WaitingPatients.AddDefaulted_GetRef();
    Entry.Patient = Patient;
    Entry.Seat = nullptr;
    Entry.ExamTag = ExamTag;
    Entry.ArrivalTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    UE_LOG(LogExamWaitingSeatManager, Log, TEXT("[ExamWaiting] Queued patient %s for exam %s (no seat). Queue size=%d"), *Patient->GetName(), *ExamTag.ToString(), WaitingPatients.Num());
    return false;
}

bool UEMRExamWaitingSeatManagerComponent::AssignSpecificSeatToPatient(UEMRWaitingSeatComponent* Seat, AActor* Patient, FGameplayTag ExamTag)
{
    if (!Seat || !Seat->IsFree() || !Patient)
    {
        UE_LOG(LogExamWaitingSeatManager, Warning, TEXT("[ExamWaiting] AssignSpecificSeat failed for seat %s"), Seat ? *Seat->GetName() : TEXT("<null>"));
        return false;
    }

    if (!Seat->ReserveSeat(Patient))
    {
        UE_LOG(LogExamWaitingSeatManager, Warning, TEXT("[ExamWaiting] Seat %s refused reservation for patient %s"), *Seat->GetName(), *Patient->GetName());
        return false;
    }

    FEMRExamWaitingPatientEntry& Entry = WaitingPatients.AddDefaulted_GetRef();
    Entry.Patient = Patient;
    Entry.Seat = Seat;
    Entry.ExamTag = ExamTag;
    Entry.ArrivalTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

    OnSeatAssigned.Broadcast(Seat, Patient);
    UE_LOG(LogExamWaitingSeatManager, Log, TEXT("[ExamWaiting] Seat %s reserved for patient %s (%s)"), *Seat->GetName(), *Patient->GetName(), *ExamTag.ToString());
    NotifyQueuedPatient(Patient, Seat);
    return true;
}

void UEMRExamWaitingSeatManagerComponent::ReleaseSeatInternal(UEMRWaitingSeatComponent* Seat, AActor* ReleasingActor)
{
    FEMRExamWaitingPatientEntry* Entry = FindEntryBySeat(Seat);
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
        const int32 EntryIndex = static_cast<int32>(Entry - WaitingPatients.GetData());
        WaitingPatients.RemoveAtSwap(EntryIndex);
    }

    OnSeatReleased.Broadcast(Seat);

    if (Seat && Seat->IsFree())
    {
        if (FEMRExamWaitingPatientEntry* QueuedEntry = FindOldestQueuedEntry())
        {
            AssignSpecificSeatToPatient(Seat, QueuedEntry->Patient.Get(), QueuedEntry->ExamTag);
        }
    }
}

void UEMRExamWaitingSeatManagerComponent::NotifyQueuedPatient(AActor* PatientActor, UEMRWaitingSeatComponent* Seat) const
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

FEMRExamWaitingPatientEntry* UEMRExamWaitingSeatManagerComponent::FindEntryBySeat(const UEMRWaitingSeatComponent* Seat)
{
    return WaitingPatients.FindByPredicate([Seat](const FEMRExamWaitingPatientEntry& Entry)
    { return Entry.Seat.Get() == Seat; });
}

FEMRExamWaitingPatientEntry* UEMRExamWaitingSeatManagerComponent::FindEntryByPatient(const AActor* Patient)
{
    return WaitingPatients.FindByPredicate([Patient](const FEMRExamWaitingPatientEntry& Entry)
    { return Entry.Patient.Get() == Patient; });
}

FEMRExamWaitingPatientEntry* UEMRExamWaitingSeatManagerComponent::FindOldestQueuedEntry()
{
    FEMRExamWaitingPatientEntry* OldestEntry = nullptr;
    float OldestArrival = TNumericLimits<float>::Max();

    for (FEMRExamWaitingPatientEntry& Entry : WaitingPatients)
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

void UEMRExamWaitingSeatManagerComponent::AutoRegisterSeats()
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

void UEMRExamWaitingSeatManagerComponent::GatherSeatComponentsFromOwner(TArray<UEMRWaitingSeatComponent*>& OutSeats) const
{
    if (const AActor* OwnerActor = GetOwner())
    {
        TInlineComponentArray<UEMRWaitingSeatComponent*> OwnerSeatComponents;
        OwnerActor->GetComponents(OwnerSeatComponents);
        OutSeats.Append(OwnerSeatComponents);
    }
}

void UEMRExamWaitingSeatManagerComponent::GatherSeatComponentsFromAttachedActors(TArray<UEMRWaitingSeatComponent*>& OutSeats) const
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

void UEMRExamWaitingSeatManagerComponent::GatherSeatComponentsFromAreaVolume(TArray<UEMRWaitingSeatComponent*>& OutSeats) const
{
    const UBoxComponent* AreaVolume = nullptr;

    if (const AEMRExamWaitingArea* ExamWaitingArea = Cast<AEMRExamWaitingArea>(GetOwner()))
    {
        AreaVolume = ExamWaitingArea->GetAreaVolume();
    }
    else if (const AEMRWaitingRoomArea* WaitingArea = Cast<AEMRWaitingRoomArea>(GetOwner()))
    {
        AreaVolume = WaitingArea->GetAreaVolume();
    }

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

bool UEMRExamWaitingSeatManagerComponent::ValidateSeatApproach(UEMRWaitingSeatComponent* Seat) const
{
    if (!Seat)
    {
        return false;
    }

    const UWorld* World = GetWorld();
    const UNavigationSystemV1* NavSystem = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
    if (!NavSystem)
    {
        return false;
    }

    const FTransform ApproachTransform = Seat->GetApproachTransform();
    FNavLocation ProjectedLocation;
    const bool bOnNavmesh = NavSystem->ProjectPointToNavigation(ApproachTransform.GetLocation(), ProjectedLocation);

    if (!bOnNavmesh)
    {
        const FString TargetKind = Seat->HasApproachPoint() ? TEXT("explicit approach point") : TEXT("derived offset");
        UE_LOG(LogExamWaitingSeatManager, Warning, TEXT("[ExamWaiting] Seat %s %s is not on the navmesh."), *Seat->GetName(), *TargetKind);
    }

    return bOnNavmesh;
}

void UEMRExamWaitingSeatManagerComponent::OnRep_WaitingPatients(const TArray<FEMRExamWaitingPatientEntry>& PreviousPatients)
{
    TMap<TWeakObjectPtr<AActor>, TWeakObjectPtr<UEMRWaitingSeatComponent>> PreviousPatientSeats;

    for (const FEMRExamWaitingPatientEntry& PreviousEntry : PreviousPatients)
    {
        if (PreviousEntry.Patient.IsValid())
        {
            PreviousPatientSeats.Add(PreviousEntry.Patient, PreviousEntry.Seat);
        }
    }

    for (const FEMRExamWaitingPatientEntry& Entry : WaitingPatients)
    {
        if (!Entry.Patient.IsValid())
        {
            continue;
        }

        if (const TWeakObjectPtr<UEMRWaitingSeatComponent>* PreviousSeatPtr = PreviousPatientSeats.Find(Entry.Patient))
        {
            if (Entry.Seat.IsValid() && PreviousSeatPtr->Get() != Entry.Seat)
            {
                OnSeatAssigned.Broadcast(Entry.Seat.Get(), Entry.Patient.Get());
            }

            PreviousPatientSeats.Remove(Entry.Patient);
        }
        else if (Entry.Seat.IsValid())
        {
            OnSeatAssigned.Broadcast(Entry.Seat.Get(), Entry.Patient.Get());
        }
    }

    for (const TPair<TWeakObjectPtr<AActor>, TWeakObjectPtr<UEMRWaitingSeatComponent>>& RemovedEntry : PreviousPatientSeats)
    {
        UEMRWaitingSeatComponent* Seat = RemovedEntry.Value.Get();
        OnSeatReleased.Broadcast(Seat);
    }
}

