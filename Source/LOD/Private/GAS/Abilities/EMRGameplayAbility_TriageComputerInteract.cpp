#include "GAS/Abilities/EMRGameplayAbility_TriageComputerInteract.h"

#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRTriageComputerActor.h"
#include "Components/WidgetComponent.h"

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
	UWidgetComponent* WidgetComponent = ComputerActor->GetTriageWidgetComponent();

	const FHitResult* HitResult = nullptr;
	if (TriggerEventData && TriggerEventData->TargetData.Num() > 0)
	{
		if (const FGameplayAbilityTargetData* TargetData = TriggerEventData->TargetData.Get(0))
		{
			HitResult = TargetData->GetHitResult();
		}
	}

	const bool bIsLocallyControlled = ActorInfo && ActorInfo->IsLocallyControlled();

	if (!SeatedPlayerState)
	{
		ComputerActor->Server_RequestSeat(PlayerCharacter);
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	if (SeatedPlayerState != LocalPlayerState)
	{
		if (bIsLocallyControlled && WidgetComponent)
		{
			PlayerCharacter->TryHandleWorldWidgetInteract(WidgetComponent, HitResult);
		}

		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	if (bIsLocallyControlled && WidgetComponent)
	{
		const bool bClicked = PlayerCharacter->TryHandleWorldWidgetInteract(WidgetComponent, HitResult);
		if (bClicked)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}
	}

	ComputerActor->Server_RequestUnseat(PlayerCharacter);
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
