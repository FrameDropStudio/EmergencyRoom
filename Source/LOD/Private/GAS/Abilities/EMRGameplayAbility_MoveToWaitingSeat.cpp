#include "GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.h"

#include "Characters/Patient/EMRPatient.h"
#include "Environment/EMRWaitingRoomArea.h"
#include "Environment/EMRWaitingRoomManagerComponent.h"
#include "Environment/EMRWaitingSeatComponent.h"
#include "GAS/EMRTags.h"
#include "Subsystems/EMRNavigationIntentSubsystem.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"
#include "EngineUtils.h"

UEMRGameplayAbility_MoveToWaitingSeat::UEMRGameplayAbility_MoveToWaitingSeat()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

    AbilityTags.AddTag(EMRTags::Abilities::MoveToSeat);

    FAbilityTriggerData& Trigger = AbilityTriggers.AddDefaulted_GetRef();
    Trigger.TriggerTag = EMRTags::Abilities::MoveToSeat;
    Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
}

void UEMRGameplayAbility_MoveToWaitingSeat::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    if (!HasAuthority(&ActivationInfo))
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    AEMRPatient* Patient = Cast<AEMRPatient>(GetAvatarActorFromActorInfo());
    if (!Patient)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    UWorld* World = Patient->GetWorld();
    if (!World)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    UEMRWaitingRoomManagerComponent* Manager = FindWaitingRoomManager(World);
    if (!Manager)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    UEMRWaitingSeatComponent* Seat = EnsureSeatReservation(Patient, Manager);
    if (!Seat)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
        return;
    }

    SendNavigationIntent(Patient, Seat);
    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UEMRWaitingRoomManagerComponent* UEMRGameplayAbility_MoveToWaitingSeat::FindWaitingRoomManager(const UWorld* World) const
{
    if (!World)
    {
        return nullptr;
    }

    for (TActorIterator<AEMRWaitingRoomArea> It(World); It; ++It)
    {
        if (AEMRWaitingRoomArea* WaitingArea = *It)
        {
            if (UEMRWaitingRoomManagerComponent* Manager = WaitingArea->GetManagerComponent())
            {
                return Manager;
            }
        }
    }

    return nullptr;
}

UEMRWaitingSeatComponent* UEMRGameplayAbility_MoveToWaitingSeat::EnsureSeatReservation(AActor* PatientActor, UEMRWaitingRoomManagerComponent* Manager) const
{
    if (!PatientActor || !Manager)
    {
        return nullptr;
    }

    if (UEMRWaitingSeatComponent* ExistingSeat = Manager->GetSeatForPatient(PatientActor))
    {
        return ExistingSeat;
    }

    UEMRWaitingSeatComponent* ReservedSeat = nullptr;
    Manager->RequestSeatForPatient(PatientActor, ReservedSeat);
    return ReservedSeat;
}

void UEMRGameplayAbility_MoveToWaitingSeat::SendNavigationIntent(AEMRPatient* Patient, UEMRWaitingSeatComponent* Seat) const
{
    if (!Patient || !Seat)
    {
        return;
    }

    if (UEMRNavigationIntentSubsystem* NavigationSubsystem = Patient->GetGameInstance()->GetSubsystem<UEMRNavigationIntentSubsystem>())
    {
        const FTransform SeatTransform = Seat->GetSeatTransform();
        NavigationSubsystem->BroadcastNavigationIntent(Patient, EMRTags::GMS::AI::Navigation::MoveToWaitingSeat, nullptr, SeatTransform.GetLocation(), SeatTransform.GetRotation().Rotator());
    }
}
