#include "GAS/Abilities/EMRGameplayAbility_TriageSeat.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRTriageSeat.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "UI/Machines/Triage/EMRCommonTriageMainWidget.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"

UEMRGameplayAbility_TriageSeat::UEMRGameplayAbility_TriageSeat()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Abilities::TriageSeat;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);

	TriageWidgetStackTag = EMRTags::UI::WidgetStack::GameHud;
}


void UEMRGameplayAbility_TriageSeat::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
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
	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GA_TriageSeat] Invalid player character"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	AEMRTriageSeat* SeatActor = const_cast<AEMRTriageSeat*>(Cast<AEMRTriageSeat>(TriggerEventData->Target.Get()));
	if (!SeatActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GA_TriageSeat] Missing triage seat in event data"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	USceneComponent* SeatPointComponent = SeatActor->GetSeatPointComponent();
	if (!SeatPointComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GA_TriageSeat] Missing seat point component"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	USkeletalMeshComponent* PlayerMesh = nullptr;
	TInlineComponentArray<USkeletalMeshComponent*> SkeletalMeshes;
	PlayerCharacter->GetComponents(SkeletalMeshes);
	for (USkeletalMeshComponent* MeshComponent : SkeletalMeshes)
	{
		if (MeshComponent && MeshComponent->DoesSocketExist(PlayerSeatSocketName))
		{
			PlayerMesh = MeshComponent;
			break;
		}
	}
	
	if (!PlayerMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GA_TriageSeat] Missing player seat socket: %s"), *PlayerSeatSocketName.ToString());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	const FTransform SeatWorld   = SeatPointComponent->GetComponentTransform();
	const FTransform SocketWorld = PlayerMesh->GetSocketTransform(PlayerSeatSocketName, RTS_World);
	const FTransform ActorWorld  = PlayerCharacter->GetActorTransform();

	// SocketWorld = SocketRelToActor * ActorWorld
	const FTransform SocketRelToActor = SocketWorld.GetRelativeTransform(ActorWorld);

	// ActorWorldNew = SocketRelToActor^-1 * SeatWorld
	const FTransform NewActorWorld = SocketRelToActor.Inverse() * SeatWorld;

	PlayerCharacter->SetActorTransform(NewActorWorld, false, nullptr, ETeleportType::TeleportPhysics);
	PlayerCharacter->AttachToComponent(SeatPointComponent, FAttachmentTransformRules::KeepWorldTransform);

	if (UCharacterMovementComponent* MovementComponent = PlayerCharacter->GetCharacterMovement())
	{
		MovementComponent->DisableMovement();
	}

	APlayerController* PlayerController = Cast<APlayerController>(PlayerCharacter->GetController());
	if (PlayerController && ActorInfo && ActorInfo->IsLocallyControlled())
	{
		UE_LOG(LogTemp, Warning, TEXT("[EMRUI][GA_TriageSeat] Attempting to push triage widget. StackTag=%s"), *TriageWidgetStackTag.ToString());

		if (TriageMainWidgetClass.IsNull())
		{
			UE_LOG(LogTemp, Warning, TEXT("[EMRUI][GA_TriageSeat] Missing triage main widget class"));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

		UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(PlayerCharacter);
		if (!UISubsystem)
		{
			UE_LOG(LogTemp, Warning, TEXT("[EMRUI][GA_TriageSeat] UI subsystem missing"));
			EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
			return;
		}

		UISubsystem->PushSoftWidgetToStackAsync(
			TriageWidgetStackTag,
			TriageMainWidgetClass,
			[this, PlayerController, PlayerCharacter, SeatActor](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
			{
				UEMRCommonTriageMainWidget* TriageWidget = Cast<UEMRCommonTriageMainWidget>(PushedWidget);
				if (!TriageWidget)
				{
					EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
					return;
				}
			
				if (PushState == EAsyncPushWidgetState::OnCreatedBeforePush)
				{
					PushedWidget->SetOwningPlayer(PlayerController);
				
					TriageWidget->OnTriageWidgetDeactivated.AddLambda([PlayerCharacter, SeatActor]()
					{
						if (!PlayerCharacter)
						{
							return;
						}

						PlayerCharacter->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

						if (UCharacterMovementComponent* MovementComponent = PlayerCharacter->GetCharacterMovement())
						{
							MovementComponent->SetMovementMode(MOVE_Walking);
						}

						if (SeatActor)
						{
							PlayerCharacter->SetActorTransform(SeatActor->GetExitTransform(), false, nullptr, ETeleportType::TeleportPhysics);
						}
					});
				}
			
				if (PushState != EAsyncPushWidgetState::AfterPush)
				{
					return;
				}

				if (!TriageWidget->IsActivated())
				{
					TriageWidget->ActivateWidget();
				}

				FInputModeUIOnly InputMode;
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
				InputMode.SetWidgetToFocus(TriageWidget->TakeWidget());
				PlayerController->SetInputMode(InputMode);

				PlayerController->bShowMouseCursor = true;
				EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
			});
		return;
	}
	
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
