#include "GAS/Abilities/EMRGameplayAbility_TriageSeat.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Characters/Player/EMRPlayerController.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRTriageSeat.h"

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

        PlayerCharacter->SetIsSeated(true);
        if (!PlayerCharacter->HasAuthority())
        {
                PlayerCharacter->ServerSetIsSeated(true);
        }

        AEMRPlayerController* PlayerController = Cast<AEMRPlayerController>(PlayerCharacter->GetController());
        if (PlayerController && ActorInfo && ActorInfo->IsLocallyControlled())
        {
		PlayerController->ShowTriageWidget(TriageMainWidgetClass, TriageWidgetStackTag, PlayerCharacter, SeatActor);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
