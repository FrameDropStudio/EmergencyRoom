#include "GAS/Abilities/EMRGameplayAbility_TriageSeat.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRTriageSeat.h"
#include "UI/Common/EMRTransparentCommonActivatableWidget.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "UI/Machines/Triage/EMRCommonTriageMainWidget.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "UI/Frontend/Utils/DebugHelper.h"

UEMRGameplayAbility_TriageSeat::UEMRGameplayAbility_TriageSeat()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Abilities::TriageSeat;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);

	TransparentActivatableWidgetClass = UEMRTransparentCommonActivatableWidget::StaticClass();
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
		TArray<UUserWidget*> TriageWidgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(PlayerCharacter, TriageWidgets, UEMRCommonTriageMainWidget::StaticClass(), false);

		if (TriageWidgets.Num() > 0)
		{
			if (UEMRCommonTriageMainWidget* TriageWidget = Cast<UEMRCommonTriageMainWidget>(TriageWidgets[0]))
			{
				UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(PlayerCharacter);
				if (UISubsystem)
				{
					const TWeakObjectPtr<AEMRPlayerCharacter> WeakPlayer = PlayerCharacter;
					const TWeakObjectPtr<AEMRTriageSeat> WeakSeat = SeatActor;
					const TWeakObjectPtr<UEMRCommonTriageMainWidget> WeakTriageWidget = TriageWidget;
					const TWeakObjectPtr<APlayerController> WeakPlayerController = PlayerController;

					UISubsystem->PushSoftWidgetToStackAsync(
						TriageWidgetStackTag,
						TransparentActivatableWidgetClass,
						[WeakPlayer, WeakSeat, WeakTriageWidget, WeakPlayerController](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
						{
							if (!PushedWidget)
							{
								return;
							}

							if (PushState == EAsyncPushWidgetState::OnCreatedBeforePush)
							{
								if (APlayerController* Controller = WeakPlayerController.Get())
								{
									PushedWidget->SetOwningPlayer(Controller);
								}

								if (UEMRTransparentCommonActivatableWidget* TransparentWidget = Cast<UEMRTransparentCommonActivatableWidget>(PushedWidget))
								{
									if (WeakTriageWidget.IsValid())
									{
										TransparentWidget->SetFocusTargetWidget(WeakTriageWidget.Get());
									}
								}

								return;
							}

							if (PushState != EAsyncPushWidgetState::AfterPush)
							{
								return;
							}

							if (!PushedWidget->IsActivated())
							{
								PushedWidget->ActivateWidget();
							}

							UEMRTransparentCommonActivatableWidget* TransparentWidget = Cast<UEMRTransparentCommonActivatableWidget>(PushedWidget);
							if (!TransparentWidget)
							{
								return;
							}

							if (WeakTriageWidget.IsValid())
							{
								TransparentWidget->SetFocusTargetWidget(WeakTriageWidget.Get());
							}

							if (!PushedWidget->IsActivated())
							{
								PushedWidget->ActivateWidget();
							}

							TransparentWidget->OnTransparentWidgetDeactivated.AddLambda([WeakPlayer, WeakSeat]()
							{
								AEMRPlayerCharacter* Player = WeakPlayer.Get();
								if (!Player)
								{
									return;
								}

								Player->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

								if (UCharacterMovementComponent* MovementComponent = Player->GetCharacterMovement())
								{
									MovementComponent->SetMovementMode(MOVE_Walking);
								}

								if (AEMRTriageSeat* Seat = WeakSeat.Get())
								{
									Player->SetActorTransform(Seat->GetExitTransform(), false, nullptr, ETeleportType::TeleportPhysics);
								}
							});
						});
				}
			}
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
