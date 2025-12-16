#include "Characters/Player/EMRPlayerController.h"

#include "AbilitySystemComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Abilities/GameplayAbility.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Characters/Player/EMRPlayerState.h"
#include "GAS/EMRTags.h"
#include "Characters/Patient/EMRPatient.h"
#include "Blueprint/UserWidget.h"
#include "Shop/EMRShopTypes.h"
#include "Subsystems/EMRExamQueueSubsystem.h"
#include "Subsystems/EMRNavigationIntentSubsystem.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"
#include "UI/Machines/EMRMachineInteractionWidget.h"
#include "Framework/EMRNightShiftGameState.h"
#include "UI/EMRGameplayWidget.h"
#include "UI/Reference/EMREmergencyBookWidget.h"
#include "Interaction/EMRBaseMachine.h"
#include "Automation/EMRTestBotComponent.h"
#include "Misc/CommandLine.h"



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
	EnhancedInputComponent->BindAction(CloseMachineUIInputAction, ETriggerEvent::Started, this, &AEMRPlayerController::OnCloseMachineUI);
}


bool AEMRPlayerController::IsMachineUIOpen() const
{
return ActiveMachineWidget != nullptr && ActiveMachineWidget->IsInViewport();
}


void AEMRPlayerController::Server_CompleteReceptionTask_Implementation(AEMRPatient* Patient, const TArray<FGameplayTag>& Exams, bool bNoExamNeeded)
{
        if (!Patient)
        {
                UE_LOG(LogTemp, Error, TEXT("[PlayerController::Server_CompleteReceptionTask] Patient is NULL"));
                return;
        }

        if (!bNoExamNeeded && Exams.Num() == 0)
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

        if (bNoExamNeeded)
        {
                ExamQueue->BypassExamQueueToTreatment(Patient);
        }
        else
        {
                ExamQueue->AddPatientToExamQueue(Patient, Exams);
        }

    if (const UEMRNavigationIntentSubsystem* NavigationSubsystem = GetGameInstance()->GetSubsystem<UEMRNavigationIntentSubsystem>())
    {
        AActor* ReferenceActor = GetPawn();
        if (!ReferenceActor)
        {
            ReferenceActor = this;
        }

        if (AEMRBaseMachine* ReceptionMachine = NavigationSubsystem->FindClosestMachine(ReferenceActor, EMRTags::Machine::Reception))
        {
            ReceptionMachine->ClearOccupiedPatient(Patient);
        }
    }
}

void AEMRPlayerController::Server_CallWaitingPatient_Implementation(AEMRPatient* Patient)
{
    if (!Patient)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PlayerController] CallWaitingPatient aborted: null patient."));
        return;
    }

    FGameplayEventData Payload;
    Payload.EventTag = EMRTags::Abilities::CallWaitingPatient;
    Payload.Instigator = GetPawn();
    Payload.Target = Patient;
    Payload.OptionalObject = Patient;

    const bool bTriggered = SendGameplayEvent(EMRTags::Abilities::CallWaitingPatient, Payload);
    if (!bTriggered)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PlayerController] Failed to trigger CallWaitingPatient gameplay event."));
    }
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

    FGameplayEventData Payload;
    Payload.Instigator   = GetPawn();
    Payload.EventTag     = EMRTags::Abilities::ShopPurchase;
    Payload.EventMagnitude = ClientReportedCost;
    Payload.OptionalObject = CartPayload;

    SendGameplayEvent(EMRTags::Abilities::ShopPurchase, Payload);
}


void AEMRPlayerController::Server_SelectNightShiftByIndex_Implementation(int32 OfferIndex)
{
    if (OfferIndex < 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PlayerController] NightShift selection rejected: invalid index."));
        return;
    }

    FGameplayEventData Payload;
    Payload.Instigator = GetPawn();
    Payload.EventMagnitude = OfferIndex;
    Payload.EventTag = EMRTags::Abilities::SelectNightShift;

    const bool bTriggered = SendGameplayEvent(EMRTags::Abilities::SelectNightShift, Payload);
    if (!bTriggered)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PlayerController] NightShift selection event not handled by GAS."));
    }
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


void AEMRPlayerController::ToggleShopVisibility()
{
        if (GameplayWidget)
        {
                GameplayWidget->ToggleShopVisibility();
        }
}


void AEMRPlayerController::ToggleEmergencyBook()
{
    if (EmergencyBookWidget && EmergencyBookWidget->IsInViewport())
    {
        CloseEmergencyBook();
    }
    else
    {
        OpenEmergencyBook();
    }
}


void AEMRPlayerController::OpenEmergencyBook()
{
    if (!EmergencyBookWidget && EmergencyBookWidgetClass)
    {
        EmergencyBookWidget = CreateWidget<UEMREmergencyBookWidget>(this, EmergencyBookWidgetClass);
    }

    if (!EmergencyBookWidget)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PlayerController] EmergencyBookWidgetClass not set"));
        return;
    }

    bEmergencyBookCursorVisibleBeforeOpen = bShowMouseCursor;

    EmergencyBookWidget->AddToViewport();
    EmergencyBookWidget->RefreshBookEntries();

    SetShowMouseCursor(true);

    FInputModeGameAndUI InputMode;
    InputMode.SetWidgetToFocus(EmergencyBookWidget->TakeWidget());
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    InputMode.SetHideCursorDuringCapture(false);
    SetInputMode(InputMode);
}


void AEMRPlayerController::CloseEmergencyBook()
{
    if (EmergencyBookWidget)
    {
        EmergencyBookWidget->RemoveFromParent();
    }

    const bool bShouldShowCursor = bEmergencyBookCursorVisibleBeforeOpen || IsMachineUIOpen();
    SetShowMouseCursor(bShouldShowCursor);

    if (bShouldShowCursor)
    {
        FInputModeGameAndUI InputMode;
        InputMode.SetHideCursorDuringCapture(false);
        SetInputMode(InputMode);
    }
    else
    {
        SetInputMode(FInputModeGameOnly());
    }
}


void AEMRPlayerController::OpenMachineInteractionUI(AEMRPatient* Patient, FGameplayTag MachineType)
{
    if (!Patient || !MachineType.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[PlayerController] Invalid patient or machine type"));
        return;
    }

        // Prevent multiple opens
        if (ActiveMachineWidget && ActiveMachineWidget->IsInViewport())
        {
                CloseMachineInteractionUI();
                return;
        }

        TSubclassOf<UEMRBaseMachineTaskWidget> MachineWidgetClass = nullptr;

    if (MachineWidgetClassMap.Num() > 0)
    {
        if (const TSubclassOf<UEMRBaseMachineTaskWidget>* FoundClass = MachineWidgetClassMap.Find(MachineType))
        {
            MachineWidgetClass = *FoundClass;
        }
    }

    if (!MachineWidgetClass && MachineInteractionWidgetClass)
    {
        const UEMRMachineInteractionWidget* MachineCDO = MachineInteractionWidgetClass->GetDefaultObject<UEMRMachineInteractionWidget>();
        MachineWidgetClass = MachineCDO ? MachineCDO->GetMachineWidgetClass(MachineType) : nullptr;
    }

        if (!MachineWidgetClass)
        {
                UE_LOG(LogTemp, Error, TEXT("[PlayerController] No machine widget class set for %s"), *MachineType.ToString());
                return;
        }

        ActiveMachineWidget = CreateWidget<UEMRBaseMachineTaskWidget>(this, MachineWidgetClass);
    if (ActiveMachineWidget)
    {
        ActiveMachineWidget->AddToViewport();
        ActiveMachineWidget->InitializeMachineWidget(Patient);

                bWasIgnoringMoveInputBeforeMachineUI = IsMoveInputIgnored();
                bWasIgnoringLookInputBeforeMachineUI = IsLookInputIgnored();

                SetIgnoreMoveInput(true);
                SetIgnoreLookInput(true);

                SetShowMouseCursor(true);

                FInputModeGameAndUI InputMode;
                InputMode.SetWidgetToFocus(ActiveMachineWidget->TakeWidget());
                InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
                InputMode.SetHideCursorDuringCapture(false);
                SetInputMode(InputMode);
    }
}


void AEMRPlayerController::CloseMachineInteractionUI()
{
    if (ActiveMachineWidget)
        {
                ActiveMachineWidget->RemoveFromParent();
                ActiveMachineWidget = nullptr;
        }

        if (PlayerCharacter)
        {
                if (!bWasIgnoringMoveInputBeforeMachineUI)
                {
                        SetIgnoreMoveInput(false);
                }

                if (!bWasIgnoringLookInputBeforeMachineUI)
                {
                        SetIgnoreLookInput(false);
                }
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


void AEMRPlayerController::BeginPlay()
{
    Super::BeginPlay();

    SpawnGameplayWidget();

    if (IsLocalController() && FParse::Param(FCommandLine::Get(), TEXT("TestBots")))
    {
        UEMRTestBotComponent* TestBot = NewObject<UEMRTestBotComponent>(this, UEMRTestBotComponent::StaticClass());
        if (TestBot)
        {
            TestBot->RegisterComponent();
        }
    }

    if (IsLocalController())
    {
        if (AEMRNightShiftGameState* RunGS = GetWorld() ? GetWorld()->GetGameState<AEMRNightShiftGameState>() : nullptr)
        {
            PendingTravelDelegateHandle = RunGS->OnPendingTravelChanged().AddUObject(this, &ThisClass::HandlePendingTravelUpdated);
            HandlePendingTravelUpdated();
        }
    }
}


void AEMRPlayerController::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    if (IsLocalController())
    {
        if (AEMRNightShiftGameState* RunGS = GetWorld() ? GetWorld()->GetGameState<AEMRNightShiftGameState>() : nullptr)
        {
            if (!PendingTravelDelegateHandle.IsValid())
            {
                PendingTravelDelegateHandle = RunGS->OnPendingTravelChanged().AddUObject(this, &ThisClass::HandlePendingTravelUpdated);
            }
            HandlePendingTravelUpdated();
        }
    }
}


void AEMRPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (PendingTravelDelegateHandle.IsValid())
    {
        if (AEMRNightShiftGameState* RunGS = GetWorld() ? GetWorld()->GetGameState<AEMRNightShiftGameState>() : nullptr)
        {
            RunGS->OnPendingTravelChanged().Remove(PendingTravelDelegateHandle);
        }
        PendingTravelDelegateHandle.Reset();
    }

    Super::EndPlay(EndPlayReason);
}

void AEMRPlayerController::HandlePendingTravelUpdated()
{
    if (!IsLocalController())
    {
        return;
    }

    const UWorld* World = GetWorld();
    const AEMRNightShiftGameState* RunGS = World ? World->GetGameState<AEMRNightShiftGameState>() : nullptr;
    if (!RunGS)
    {
        return;
    }

    const FString TravelURL = RunGS->GetPendingTravelURL();
    if (TravelURL.IsEmpty())
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][PlayerController] ClientTravel -> %s"), *TravelURL);
    ClientTravel(TravelURL, TRAVEL_Relative, true, FGuid());
}
