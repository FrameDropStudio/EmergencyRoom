#include "GAS/Abilities/EMRGameplayAbility_TriageComputerInteract.h"

#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Abilities/Tasks/AbilityTask_WaitInputPress.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Components/WidgetComponent.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRGASConfig.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRTriageComputerActor.h"

UEMRGameplayAbility_TriageComputerInteract::UEMRGameplayAbility_TriageComputerInteract()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Abilities::TriageComputerInteract;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
}


void UEMRGameplayAbility_TriageComputerInteract::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	AEMRPlayerCharacter* PlayerCharacter = Cast<AEMRPlayerCharacter>(GetAvatarActorFromActorInfo());
	if (!PlayerCharacter || !TriggerEventData)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	AEMRTriageComputerActor* ComputerActor = const_cast<AEMRTriageComputerActor*>(Cast<AEMRTriageComputerActor>(TriggerEventData->Target.Get()));
	if (!ComputerActor)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	const AEMRNightShiftGameState* RunGS = GetWorld() ? GetWorld()->GetGameState<AEMRNightShiftGameState>() : nullptr;
	if (!RunGS || RunGS->GetRunPhase() != EER_RunPhase::InNightShift)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	AEMRPlayerState* LocalPlayerState = PlayerCharacter->GetPlayerState<AEMRPlayerState>();
	AEMRPlayerState* SeatedPlayerState = ComputerActor->GetSeatedPlayerState();
	if (SeatedPlayerState && SeatedPlayerState != LocalPlayerState)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	if (!SeatedPlayerState)
	{
		ComputerActor->Server_RequestSeat(PlayerCharacter);
	}

	ActiveComputer = ComputerActor;
	ActivePlayer = PlayerCharacter;

	if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		if (FGameplayAbilitySpec* Spec = ActorInfo->AbilitySystemComponent->FindAbilitySpecFromHandle(Handle))
		{
			CachedInputID = Spec->InputID;
			Spec->InputID = static_cast<int32>(EAbilityInputID::Confirm);
		}
	}

	StartConfirmTask();
	StartCancelTask();
}


void UEMRGameplayAbility_TriageComputerInteract::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	ConfirmTask = nullptr;
	CancelTask = nullptr;
	ActiveComputer.Reset();
	ActivePlayer.Reset();

	if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		if (FGameplayAbilitySpec* Spec = ActorInfo->AbilitySystemComponent->FindAbilitySpecFromHandle(Handle))
		{
			Spec->InputID = CachedInputID;
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}


void UEMRGameplayAbility_TriageComputerInteract::StartConfirmTask()
{
	if (ConfirmTask)
	{
		return;
	}

	ConfirmTask = UAbilityTask_WaitInputPress::WaitInputPress(this, false);
	if (!ConfirmTask)
	{
		return;
	}

	ConfirmTask->OnPress.AddDynamic(this, &ThisClass::HandleConfirmPressed);
	ConfirmTask->ReadyForActivation();
}


void UEMRGameplayAbility_TriageComputerInteract::StartCancelTask()
{
	if (CancelTask)
	{
		return;
	}

	// Ignore the activation event that triggered this ability.
	bIgnoreInitialCancelEvent = true;
	CancelTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, EMRTags::Abilities::TriageComputerInteract, nullptr, false, true);
	if (!CancelTask)
	{
		return;
	}

	CancelTask->EventReceived.AddDynamic(this, &ThisClass::HandleCancelEvent);
	CancelTask->ReadyForActivation();
}


void UEMRGameplayAbility_TriageComputerInteract::HandleConfirmPressed(float TimeWaited)
{
	ConfirmTask = nullptr;

	AEMRPlayerCharacter* PlayerCharacter = ActivePlayer.Get();
	AEMRTriageComputerActor* ComputerActor = ActiveComputer.Get();
	if (!PlayerCharacter || !ComputerActor)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		return;
	}

	AEMRPlayerState* LocalPlayerState = PlayerCharacter->GetPlayerState<AEMRPlayerState>();
	if (!LocalPlayerState || ComputerActor->GetSeatedPlayerState() != LocalPlayerState)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		return;
	}

	if (UWidgetComponent* WidgetComponent = ComputerActor->GetTriageWidgetComponent())
	{
		PlayerCharacter->TryHandleHoveredWidgetInteract(WidgetComponent);
	}

	StartConfirmTask();
}


void UEMRGameplayAbility_TriageComputerInteract::HandleCancelEvent(FGameplayEventData Payload)
{
	if (bIgnoreInitialCancelEvent)
	{
		bIgnoreInitialCancelEvent = false;
		return;
	}

	CancelTask = nullptr;

	AEMRPlayerCharacter* PlayerCharacter = ActivePlayer.Get();
	AEMRTriageComputerActor* ComputerActor = ActiveComputer.Get();
	if (PlayerCharacter && ComputerActor)
	{
		ComputerActor->Server_RequestUnseat(PlayerCharacter);
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}
