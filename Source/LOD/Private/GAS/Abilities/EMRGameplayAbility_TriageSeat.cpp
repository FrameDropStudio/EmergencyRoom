#include "GAS/Abilities/EMRGameplayAbility_TriageSeat.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRTriageSeat.h"
#include "UI/Machines/Triage/EMRCommonTriageMainWidget.h"

UEMRGameplayAbility_TriageSeat::UEMRGameplayAbility_TriageSeat()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = EMRTags::Abilities::TriageSeat;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);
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

	const AEMRTriageSeat* SeatActor = TriggerEventData ? Cast<AEMRTriageSeat>(TriggerEventData->Target.Get()) : nullptr;
	if (!SeatActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("[GA_TriageSeat] Missing triage seat in event data"));
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	const FTransform SeatTransform = SeatActor->GetSeatTransform();
	PlayerCharacter->TeleportTo(SeatTransform.GetLocation(), SeatTransform.Rotator());
	PlayerCharacter->SetIsSeated(true);

	if (UCharacterMovementComponent* MovementComponent = PlayerCharacter->GetCharacterMovement())
	{
		MovementComponent->DisableMovement();
	}

	APlayerController* PlayerController = Cast<APlayerController>(PlayerCharacter->GetController());
	if (PlayerController && ActorInfo && ActorInfo->IsLocallyControlled())
	{
		TArray<UUserWidget*> TriageWidgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(PlayerCharacter, TriageWidgets, UEMRCommonTriageMainWidget::StaticClass(), false);

		UWidget* FocusWidget = nullptr;
		if (TriageWidgets.Num() > 0)
		{
			if (UEMRCommonTriageMainWidget* TriageWidget = Cast<UEMRCommonTriageMainWidget>(TriageWidgets[0]))
			{
				FocusWidget = TriageWidget->GetPreferredFocusWidget();
			}
		}

		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		if (FocusWidget)
		{
			InputMode.SetWidgetToFocus(FocusWidget->TakeWidget());
			FocusWidget->SetFocus();
		}

		PlayerController->SetInputMode(InputMode);
		PlayerController->SetShowMouseCursor(true);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
