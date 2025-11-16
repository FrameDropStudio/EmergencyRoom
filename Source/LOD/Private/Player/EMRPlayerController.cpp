
#include "Player/EMRPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GenericTeamAgentInterface.h"
#include "EMRPlayerCharacter.h"
#include "EMRPlayerState.h"
#include "EMRTags.h"
#include "AI/EMRPatient.h"
#include "Blueprint/UserWidget.h"
#include "Data/Inventory/EMRShopTypes.h"
#include "Data/Inventory/EMRShopItemData.h"
#include "Framework/EMRExamQueueSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "Widgets/EMRGameplayWidget.h"
#include "Widgets/Machine/EMRMachineInteractionWidget.h"
#include "Widgets/Patient/EMRPatientUIController.h"


void AEMRPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	AEMRPlayerState* PS = GetPlayerState<AEMRPlayerState>();
	PlayerCharacter = Cast<AEMRPlayerCharacter>(InPawn);
	if (PS && PlayerCharacter)
	{
		// Init ASC on server
		PS->InitializeAbilitySystemForPawn(PlayerCharacter);

		// Grant abilities
		PlayerCharacter->GrantStartupAbilities();
	}
}




void AEMRPlayerController::AcknowledgePossession(class APawn* InPawn)
{
	Super::AcknowledgePossession(InPawn);
	
	PlayerCharacter = Cast<AEMRPlayerCharacter>(InPawn);
	AEMRPlayerState* PS = GetPlayerState<AEMRPlayerState>();
	if (PS)
	{
		// Client waits for bAbilityActorInfoReady to replicate
		// If already ready, TryInitAbilityActorInfo will run immediately

		PS->TryInitAbilityActorInfo();
	}

	SpawnGameplayWidget();
}


bool AEMRPlayerController::SendGameplayEvent(FGameplayTag EventTag, const FGameplayEventData& Payload)
{
	if (!EventTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerController] SendGameplayEvent - Invalid EventTag"));
		return false;
	}
	
	AEMRPlayerState* OwnerPlayerState = GetPlayerState<AEMRPlayerState>();
	if (!OwnerPlayerState)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerController] SendGameplayEvent - PlayerState not ready"));
		return false;
	}

	UAbilitySystemComponent* ASC = nullptr;
	if (IAbilitySystemInterface* PlayerStateASCI = Cast<IAbilitySystemInterface>(OwnerPlayerState))
	{
		ASC = PlayerStateASCI->GetAbilitySystemComponent();
	}
	
	if (!ASC)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerController] SendGameplayEvent - ASC not ready"));
		return false;
	}

	const TArray<FGameplayAbilitySpec>& ActivatableAbilities = ASC->GetActivatableAbilities();
	UE_LOG(LogTemp, Log, TEXT("[PlayerController] ASC contains %d abilities:"), ActivatableAbilities.Num());

	for (int32 i = 0; i < ActivatableAbilities.Num(); ++i)
	{
		const FGameplayAbilitySpec& Spec = ActivatableAbilities[i];
		if (Spec.Ability)
		{
			UE_LOG(LogTemp, Log, TEXT("  [%d] %s (Handle: %ls, Active: %s)"),
				i,
				*Spec.Ability->GetName(),
				*Spec.Handle.ToString(),
				Spec.IsActive() ? TEXT("YES") : TEXT("NO")
			);
		}
	}

	FGameplayTagContainer ActiveTags;
	ASC->GetOwnedGameplayTags(ActiveTags);
	UE_LOG(LogTemp, Log, TEXT("[PlayerController] ASC Active Tags: %s"), *ActiveTags.ToStringSimple());

	
	FGameplayEventData EventData = Payload;
	EventData.EventTag = EventTag;

	if (!IsValid(EventData.Instigator))
	{
		EventData.Instigator = GetPawn();
	}

	UE_LOG(LogTemp, Log, TEXT("[PlayerController] SendGameplayEvent - Tag: %s, Magnitude: %.0f"),
	*EventTag.ToString(), EventData.EventMagnitude);

	const int32 TriggeredAbilities = ASC->HandleGameplayEvent(EventTag, &EventData);

	UE_LOG(LogTemp, Log, TEXT("[PlayerController] SendGameplayEvent - Event %s triggered (%d abilities)"),
		*EventTag.ToString(), TriggeredAbilities);

	return TriggeredAbilities > 0;
}


bool AEMRPlayerController::SendGameplayEventToActor(AActor* TargetActor, FGameplayTag EventTag, const FGameplayEventData& Payload)
{
	if (!EventTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerController] SendGameplayEventToActor - Invalid EventTag"));
		return false;
	}

	AActor* Target = TargetActor ? TargetActor : GetPawn();
	if (!Target)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerController] SendGameplayEventToActor - No valid target"));
		return false;
	}

	UAbilitySystemComponent* TargetASC = nullptr;
	if (IAbilitySystemInterface* ASCI = Cast<IAbilitySystemInterface>(Target))
	{
		TargetASC = ASCI->GetAbilitySystemComponent();
	}

	if (!TargetASC)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerController] SendGameplayEventToActor - Target %s has no ASC"), *Target->GetName());
		return false;
	}

	FGameplayEventData EventData = Payload;
	EventData.EventTag = EventTag;

	if (!IsValid(EventData.Instigator))
	{
		EventData.Instigator = GetPawn();
	}

	const int32 TriggeredAbilities = TargetASC->HandleGameplayEvent(EventTag, &EventData);
	UE_LOG(LogTemp, Warning, TEXT("[PlayerController] SendGameplayEventToActor - Event %s sent to %s (%d abilities triggered)"),
		*EventTag.ToString(), *Target->GetName(), TriggeredAbilities);

	return TriggeredAbilities > 0;
}


void AEMRPlayerController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, TeamID)
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, bWonMatch, COND_OwnerOnly, REPNOTIFY_Always)
}


void AEMRPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UIInputMappingContext)
	{
		UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
		if (InputSubsystem)
		{
			constexpr int32 MappingPriority = 1;
			InputSubsystem->RemoveMappingContext(UIInputMappingContext);
			InputSubsystem->AddMappingContext(UIInputMappingContext, MappingPriority);	
		}
	}
	
	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInputComponent) { return; }

	EnhancedInputComponent->BindAction(ToggleShopInputAction, ETriggerEvent::Started, this, &AEMRPlayerController::ToggleShopVisibility);
	EnhancedInputComponent->BindAction(ToggleGameplayMenuInputAction, ETriggerEvent::Started, this, &AEMRPlayerController::ToggleGameplayMenu);
	EnhancedInputComponent->BindAction(CloseMachineUIInputAction, ETriggerEvent::Started, this, &AEMRPlayerController::OnCloseMachineUI);
}


void AEMRPlayerController::MatchFinished(AActor* ViewTarget, EEMRTeam WinningTeam)
{
	if (!HasAuthority()) { return; }
	
	if (PlayerCharacter)
	{
		PlayerCharacter->DisableInput(this);	
	}

	SetViewTargetWithBlend(ViewTarget, MatchFinishedBlendTimeDuration);

	const EEMRTeam PlayerTeam = static_cast<EEMRTeam>(GetGenericTeamId().GetId());
	if (PlayerTeam == WinningTeam)
	{
		bWonMatch = true;
	}
	else
	{
		bWonMatch = false;
	}

	// To make it work on the ListenServer;
	FTimerHandle DelayHandle;
	GetWorldTimerManager().SetTimer(DelayHandle, this, &ThisClass::OnRep_bHasWonMatch, 0.1f, false);
}


bool AEMRPlayerController::IsMachineUIOpen() const
{
	return CurrentMachineWidget != nullptr && CurrentMachineWidget->IsInViewport();
}


void AEMRPlayerController::Server_CompleteReceptionTask_Implementation(AEMRPatient* Patient, const TArray<FGameplayTag>& Exams)
{
        if (!Patient)
        {
                UE_LOG(LogTemp, Error, TEXT("[PlayerController::Server_CompleteReceptionTask] Patient is NULL"));
		return;
	}
    
	if (Exams.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("[PlayerController::Server_CompleteReceptionTask] No exams provided"));
		return;
	}

	UEMRExamQueueSubsystem* ExamQueue = GetGameInstance()->GetSubsystem<UEMRExamQueueSubsystem>();
	if (!ExamQueue)
	{
		UE_LOG(LogTemp, Error, TEXT("[PlayerController::Server_CompleteReceptionTask] ExamQueueSubsystem is NULL"));
		return;
	}
    
	UE_LOG(LogTemp, Warning, TEXT("[PlayerController::Server_CompleteReceptionTask] Adding %d exams for patient %s"), 
		Exams.Num(), *Patient->GetName());

        ExamQueue->AddPatientToExamQueue(Patient, Exams);
}

void AEMRPlayerController::Server_RequestShopPurchase_Implementation(const TArray<FShoppingCartEntry>& CartEntries, int32 ClientReportedCost)
{
        if (CartEntries.IsEmpty())
        {
                UE_LOG(LogTemp, Warning, TEXT("[PlayerController] ShopPurchase request rejected: empty cart."));
                return;
        }

        UEMRShoppingCartPayload* CartPayload = NewObject<UEMRShoppingCartPayload>(this);
        CartPayload->SetEntries(CartEntries);

        const int32 ServerComputedCost = CartPayload->ComputeTotalCost();
        if (ServerComputedCost <= 0)
        {
                UE_LOG(LogTemp, Warning, TEXT("[PlayerController] ShopPurchase request rejected: invalid cost."));
                return;
        }

        if (ClientReportedCost != ServerComputedCost)
        {
                UE_LOG(LogTemp, Warning, TEXT("[PlayerController] Client reported cost %d but server computed %d."), ClientReportedCost, ServerComputedCost);
        }

        FGameplayEventData Payload;
        Payload.Instigator   = GetPawn();
        Payload.EventTag     = EMRTags::Abilities::Player::ShopPurchase;
        Payload.EventMagnitude = ServerComputedCost;
        Payload.OptionalObject = CartPayload;

        UE_LOG(LogTemp, Log, TEXT("[PlayerController] Forwarding ShopPurchase (%d$) to ASC."), ServerComputedCost);
        SendGameplayEvent(EMRTags::Abilities::Player::ShopPurchase, Payload);
}




void AEMRPlayerController::SpawnGameplayWidget()
{
	if (!GameplayWidgetClass || !IsLocalPlayerController())
	{
		return;
	}
	
	GameplayWidget = CreateWidget<UEMRGameplayWidget>(this, GameplayWidgetClass);
	if (GameplayWidget)
	{
		GameplayWidget->AddToViewport();	
	}
}


void AEMRPlayerController::ShowWinLoseState()
{
	if (GameplayWidget)
	{
		GameplayWidget->ShowGameplayMenu();
	}
}


void AEMRPlayerController::ToggleShopVisibility()
{
	if (GameplayWidget)
	{
		GameplayWidget->ToggleShopVisibility();
	}
}


void AEMRPlayerController::ToggleGameplayMenu()
{
	if (GameplayWidget)
	{
		GameplayWidget->ToggleGameplayMenu();
	}
}


void AEMRPlayerController::OnRep_bHasWonMatch()
{
	UE_LOG(LogTemp, Warning, TEXT("OnRep_bHasWonMatch"))
	FString WinLoseMessage = TEXT("");
	WinLoseMessage = bWonMatch ? TEXT("You Win!") : TEXT("You Lose!");

	if (GameplayWidget)
	{
		GameplayWidget->SetGameplayMenuTitle(WinLoseMessage);	
	}

	FTimerHandle ShowWinLoseStateTimeHandle;
	GetWorldTimerManager().SetTimer(ShowWinLoseStateTimeHandle, this, &ThisClass::ShowWinLoseState, MatchFinishedBlendTimeDuration);
}


void AEMRPlayerController::OpenMachineInteractionUI(AEMRPatient* Patient, FGameplayTag MachineType)
{
	if (!Patient || !MachineType.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[PlayerController] Invalid patient or machine type"));
		return;
	}
	
	// Prevent multiple opens
	if (CurrentMachineWidget && CurrentMachineWidget->IsInViewport())
	{
		CloseMachineInteractionUI();
		return;
	}

	// Create UIController if needed
	if (!PatientUIController)
	{
		PatientUIController = NewObject<UEMRPatientUIController>(this);
	}

	PatientUIController->BindToPatient(Patient);
	PatientUIController->StartMonitoring();


	if (!MachineInteractionWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[PlayerController] MachineInteractionWidgetClass not set"));
		return;
	}

	CurrentMachineWidget = CreateWidget<UEMRMachineInteractionWidget>(this, MachineInteractionWidgetClass);
	if (CurrentMachineWidget)
	{
		CurrentMachineWidget->AddToViewport();
		CurrentMachineWidget->InitializeMachineInteraction(PatientUIController, Patient, MachineType);

		SetShowMouseCursor(true);
		
		// Use GameAndUI mode to allow input actions
		FInputModeGameAndUI InputMode;
		InputMode.SetWidgetToFocus(CurrentMachineWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false); // Keep cursor visible
		SetInputMode(InputMode);

		// Disable player movement
		if (PlayerCharacter)
		{
			PlayerCharacter->DisableInput(this);
		}
	}
}


void AEMRPlayerController::CloseMachineInteractionUI()
{
	if (PatientUIController)
	{
		PatientUIController->StopMonitoring();
		PatientUIController = nullptr;
	}

	if (CurrentMachineWidget)
	{
		CurrentMachineWidget->RemoveFromParent();
		CurrentMachineWidget = nullptr;
	}

	if (PlayerCharacter)
	{
		PlayerCharacter->EnableInput(this);
	}
	
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
}


void AEMRPlayerController::OnCloseMachineUI()
{
	if (IsMachineUIOpen())
	{
		UE_LOG(LogTemp, Log, TEXT("[PlayerController] Closing machine UI with Close action"));
		CloseMachineInteractionUI();
	}
}
