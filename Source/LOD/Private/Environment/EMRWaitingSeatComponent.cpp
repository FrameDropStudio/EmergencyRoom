#include "Environment/EMRWaitingSeatComponent.h"

#include "GameFramework/Actor.h"

UEMRWaitingSeatComponent::UEMRWaitingSeatComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(false);
}

bool UEMRWaitingSeatComponent::ReserveSeat(AActor* InReservedFor)
{
    if (!IsFree() || !InReservedFor)
    {
        return false;
    }

    SeatState = EEMRWaitingSeatState::Reserved;
    ReservedActor = InReservedFor;
    CurrentOccupant.Reset();
    return true;
}

void UEMRWaitingSeatComponent::ReleaseSeat(AActor* ReleasingActor)
{
    if (ReservedActor.IsValid() && ReservedActor.Get() != ReleasingActor)
    {
        return;
    }

    ClearSeat();
}

void UEMRWaitingSeatComponent::OccupySeat(AActor* InOccupant)
{
    if (!InOccupant)
    {
        return;
    }

    ReservedActor = InOccupant;
    CurrentOccupant = InOccupant;
    SeatState = EEMRWaitingSeatState::Occupied;
}


void UEMRWaitingSeatComponent::ClearSeat()
{
    SeatState = EEMRWaitingSeatState::Free;
    ReservedActor.Reset();
    CurrentOccupant.Reset();
}
