#include "Characters/Player/EMRPlayerController.h"

#include "AbilitySystemComponent.h"
#include "UI/Common/Subsystems/EMRUIManagerSubsystem.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Abilities/GameplayAbility.h"
#include "Characters/Player/EMRPlayerCharacter.h"
#include "Characters/Player/EMRPlayerState.h"
#include "GAS/EMRTags.h"
#include "Characters/Patient/EMRPatient.h"
#include "Blueprint/UserWidget.h"
#include "Components/Widget.h"
#include "Shop/EMRShopTypes.h"
#include "Subsystems/EMRExamQueueSubsystem.h"
#include "Subsystems/EMRNavigationIntentSubsystem.h"
#include "UI/Machines/EMRBaseMachineTaskWidget.h"
#include "UI/Machines/EMRMachineInteractionWidget.h"
#include "Framework/EMRNightShiftGameState.h"
#include "UI/EMRNightShiftStatusWidget.h"
#include "UI/Hub/EMRCommonHubNightShiftSelectionWidget.h"
#include "UI/Hub/DEPRECATEDEMRNightShiftSummaryWidget.h"
#include "UI/Shop/EMRShopWidget.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "UI/Reference/EMREmergencyBookWidget.h"
#include "UI/Machines/Triage/EMRCommonTriageMainWidget.h"
#include "Interaction/EMRBaseMachine.h"
#include "Interaction/EMRTriageSeat.h"
#include "UI/Frontend/Core/EMRCommonPrimaryLayoutWidget.h"
#include "GameFramework/CharacterMovementComponent.h"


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

	BindToRunState();
}



void AEMRPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (IsLocalController())
    {
        bIsTraveling = false;
        UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] BeginPlay local controller."));
        if (AEMRNightShiftGameState* RunGS = GetWorld() ? GetWorld()->GetGameState<AEMRNightShiftGameState>() : nullptr)
        {
            UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] BeginPlay RunGS=%s RunPhase=%d"),
                *GetNameSafe(RunGS),
                static_cast<int32>(RunGS->GetRunPhase()));
            PendingTravelDelegateHandle = RunGS->OnPendingTravelChanged().AddUObject(this, &ThisClass::HandlePendingTravelUpdated);
            HandlePendingTravelUpdated();
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] BeginPlay missing RunGS."));
        }
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] BeginPlay non-local controller."));
    }

    BindToRunState();
}


void AEMRPlayerController::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    if (IsLocalController())
    {
        UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] OnRep_PlayerState local controller."));
        if (AEMRNightShiftGameState* RunGS = GetWorld() ? GetWorld()->GetGameState<AEMRNightShiftGameState>() : nullptr)
        {
            if (!PendingTravelDelegateHandle.IsValid())
            {
                PendingTravelDelegateHandle = RunGS->OnPendingTravelChanged().AddUObject(this, &ThisClass::HandlePendingTravelUpdated);
            }
            HandlePendingTravelUpdated();
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] OnRep_PlayerState missing RunGS."));
        }
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] OnRep_PlayerState non-local controller."));
    }

    BindToRunState();
}


void AEMRPlayerController::PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel)
{
    bIsTraveling = true;
    CleanupHubUI();

    Super::PreClientTravel(PendingURL, TravelType, bIsSeamlessTravel);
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

    CleanupHubUI();
    UnbindFromRunState();

    Super::EndPlay(EndPlayReason);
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


void AEMRPlayerController::SpawnHUDWidgets()
{
    if (!IsLocalController())
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] SpawnHUDWidgets aborted: not local controller."));
        return;
    }

    if (bIsTraveling)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] SpawnHUDWidgets aborted: traveling."));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] SpawnHUDWidgets start."));
    UE_LOG(LogTemp, Log, TEXT("[RunPhaseDebug] SpawnHUDWidgets start - World=%s RunPhaseCached=%d"),
        *GetNameSafe(GetWorld()),
        CachedNightShiftGameState.IsValid() ? static_cast<int32>(CachedNightShiftGameState->GetRunPhase()) : -1);

    if (PrimaryLayoutWidgetClass.IsValid())
    {
        if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
        {
        	CachedPrimaryLayoutWidget = UISubsystem->EnsurePrimaryLayout(this, PrimaryLayoutWidgetClass.Get());
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] SpawnHUDWidgets: UI subsystem missing."));
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] SpawnHUDWidgets: PrimaryLayoutWidgetClass is not loaded/valid."));
    }

    const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
    if (!RunGS && GetWorld())
    {
        RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>();
    }

    UE_LOG(LogTemp, Log, TEXT("[RunPhaseDebug] SpawnHUDWidgets resolved RunPhase=%d HasNightShiftWidget=%s"),
        RunGS ? static_cast<int32>(RunGS->GetRunPhase()) : -1,
        NightShiftSelectionWidget ? TEXT("true") : TEXT("false"));

    if (RunGS && RunGS->GetRunPhase() == EER_RunPhase::Hub)
    {
        if (NightShiftSelectionWidgetClass.IsNull())
        {
            UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] SpawnHUDWidgets aborted: NightShiftSelectionWidgetClass is null on %s."), *GetName());
            return;
        }

        if (!NightShiftSelectionWidget)
        {
            if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
            {
                UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] SpawnHUDWidgets pushing widget to stack. StackTag=%s Class=%s"),
                    *WidgetStackTag.ToString(),
                    *NightShiftSelectionWidgetClass.ToSoftObjectPath().ToString());
                UISubsystem->PushSoftWidgetToStackAsync(
                    WidgetStackTag,
                    NightShiftSelectionWidgetClass,
                    [this](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
                    {
                        UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] SpawnHUDWidgets push callback state=%d Widget=%s"),
                            static_cast<int32>(PushState),
                            PushedWidget ? *PushedWidget->GetName() : TEXT("None"));
                        UEMRCommonHubNightShiftSelectionWidget* CreatedWidget = Cast<UEMRCommonHubNightShiftSelectionWidget>(PushedWidget);
                        if (!CreatedWidget)
                        {
                            return;
                        }

                        if (PushState == EAsyncPushWidgetState::OnCreatedBeforePush)
                        {
                            NightShiftSelectionWidget = CreatedWidget;
                            return;
                        }

                        if (PushState != EAsyncPushWidgetState::AfterPush)
                        {
                            return;
                        }

                        if (bIsTraveling || !IsInHubPhase())
                        {
                            if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
                            {
                                UISubsystem->RemoveWidgetFromStack(WidgetStackTag, CreatedWidget);
                            }
                            return;
                        }

                        if (!CreatedWidget->IsActivated())
                        {
                            CreatedWidget->ActivateWidget();
                        }
                    });
            }
        }
    }
}


void AEMRPlayerController::ToggleShopVisibility()
{
    if (!ShopWidget)
    {
        return;
    }

    if (bIsShopOpen)
    {
        CloseShop();
    }
    else
    {
        OpenShop();
    }
}


void AEMRPlayerController::OpenShop()
{
    if (!ShopWidget)
    {
        return;
    }

    bIsShopOpen = true;
    ShopWidget->SetVisibility(ESlateVisibility::Visible);
    ShopWidget->SetRenderTransform(FWidgetTransform());
    ShopWidget->SetFocus();
}


void AEMRPlayerController::CloseShop()
{
    if (ShopWidget)
    {
        FWidgetTransform ShopTransform;
        ShopTransform.Scale = FVector2D::ZeroVector;
        ShopWidget->SetRenderTransform(ShopTransform);
        ShopWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
    }

    bIsShopOpen = false;


}


bool AEMRPlayerController::IsInHubPhase() const
{
    const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
    return RunGS && RunGS->GetRunPhase() == EER_RunPhase::Hub;
}

void AEMRPlayerController::ShowTriageWidget(TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> TriageWidgetClass, FGameplayTag TriageStackTag, AEMRPlayerCharacter* InPlayerCharacter, AEMRTriageSeat* SeatActor)
{
    if (!IsLocalController())
    {
        return;
    }

    if (TriageWidgetClass.IsNull())
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][PlayerController] Missing triage main widget class"));
        return;
    }

    UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this);
    if (!UISubsystem)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][PlayerController] UI subsystem missing"));
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("[EMRUI][PlayerController] Triage push requested. Stack=%s WidgetClass=%s"),
        *TriageStackTag.ToString(),
        *TriageWidgetClass.ToSoftObjectPath().ToString());

    TWeakObjectPtr<AEMRPlayerCharacter> PlayerCharacterPtr = InPlayerCharacter;
    TWeakObjectPtr<AEMRTriageSeat> SeatActorPtr = SeatActor;

    UISubsystem->PushSoftWidgetToStackAsync(
        TriageStackTag,
        TriageWidgetClass,
        [this, PlayerCharacterPtr, SeatActorPtr](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
        {
            UEMRCommonTriageMainWidget* TriageWidget = Cast<UEMRCommonTriageMainWidget>(PushedWidget);
            if (!TriageWidget)
            {
                return;
            }

            if (PushState == EAsyncPushWidgetState::OnCreatedBeforePush)
            {
                PushedWidget->SetOwningPlayer(this);

                TriageWidget->OnTriageWidgetDeactivated.AddLambda([PlayerCharacterPtr, SeatActorPtr]()
                {
                    AEMRPlayerCharacter* PlayerCharacter = PlayerCharacterPtr.Get();
                    if (!PlayerCharacter)
                    {
                        return;
                    }

                    PlayerCharacter->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

                    if (UCharacterMovementComponent* MovementComponent = PlayerCharacter->GetCharacterMovement())
                    {
                        MovementComponent->SetMovementMode(MOVE_Walking);
                    }

                    if (AEMRTriageSeat* Seat = SeatActorPtr.Get())
                    {
                        PlayerCharacter->SetActorTransform(Seat->GetExitTransform(), false, nullptr, ETeleportType::TeleportPhysics);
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
        });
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

    EmergencyBookWidget->AddToViewport();
    EmergencyBookWidget->RefreshBookEntries();
}


void AEMRPlayerController::CloseEmergencyBook()
{
    if (EmergencyBookWidget)
    {
        EmergencyBookWidget->RemoveFromParent();
    }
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

    bIsTraveling = true;
    CleanupHubUI();
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][PlayerController] ClientTravel -> %s"), *TravelURL);
    ClientTravel(TravelURL, TRAVEL_Relative, true, FGuid());
}


void AEMRPlayerController::BindToRunState()
{
    if (!IsLocalController())
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRUI][ClientUIFlow] BindToRunState aborted: not local controller."));
        return;
    }

    if (UWorld* World = GetWorld())
    {
        CachedNightShiftGameState = World->GetGameState<AEMRNightShiftGameState>();
    }

    UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] BindToRunState RunGS=%s RunPhase=%d"),
        *GetNameSafe(CachedNightShiftGameState.Get()),
        CachedNightShiftGameState.IsValid() ? static_cast<int32>(CachedNightShiftGameState->GetRunPhase()) : -1);

    UE_LOG(LogTemp, Log, TEXT("[RunPhaseDebug] BindToRunState - World=%s RunPhase=%d"),
        *GetNameSafe(GetWorld()),
        CachedNightShiftGameState.IsValid() ? static_cast<int32>(CachedNightShiftGameState->GetRunPhase()) : -1);

    if (AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get())
    {
        if (!RunPhaseChangedHandle.IsValid())
        {
            RunPhaseChangedHandle = RunGS->OnRunPhaseChanged().AddUObject(
                this,
                &ThisClass::HandleRunPhaseChanged);
        }

        if (RunGS->GetRunPhase() == EER_RunPhase::Hub)
        {
            UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] BindToRunState: RunPhase is Hub, ensuring HUD widgets."));
            SpawnHUDWidgets();
        }
    }
}


void AEMRPlayerController::UnbindFromRunState()
{
    if (AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get())
    {
        if (RunPhaseChangedHandle.IsValid())
        {
            RunGS->OnRunPhaseChanged().Remove(RunPhaseChangedHandle);
            RunPhaseChangedHandle.Reset();
        }
    }

    CachedNightShiftGameState.Reset();
}


void AEMRPlayerController::HandleRunPhaseChanged(EER_RunPhase NewPhase, EER_RunPhase /*PreviousPhase*/)
{
    UE_LOG(LogTemp, Log, TEXT("[EMRUI][ClientUIFlow] HandleRunPhaseChanged -> SpawnHUDWidgets."));
    if (NewPhase != EER_RunPhase::Hub)
    {
        CleanupHubUI();
    }

    SpawnHUDWidgets();
}

void AEMRPlayerController::CleanupHubUI()
{
    if (!IsLocalController())
    {
        return;
    }

    if (NightShiftSelectionWidget)
    {
        if (NightShiftSelectionWidget->IsActivated())
        {
            NightShiftSelectionWidget->DeactivateWidget();
        }

        if (UEMRUIManagerSubsystem* UISubsystem = UEMRUIManagerSubsystem::Get(this))
        {
            UISubsystem->RemoveWidgetFromStack(WidgetStackTag, NightShiftSelectionWidget);
        }

        NightShiftSelectionWidget = nullptr;
    }

    if (EmergencyBookWidget && EmergencyBookWidget->IsInViewport())
    {
        CloseEmergencyBook();
    }
}


UWidget* AEMRPlayerController::GetHubWidgetToFocus() const
{
    if (NightShiftSelectionWidget && NightShiftSelectionWidget->GetVisibility() == ESlateVisibility::Visible)
    {
        return NightShiftSelectionWidget;
    }


    return nullptr;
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
    }
}


void AEMRPlayerController::CloseMachineInteractionUI()
{
    if (ActiveMachineWidget)
        {
                ActiveMachineWidget->RemoveFromParent();
                ActiveMachineWidget = nullptr;
        }
}


void AEMRPlayerController::OnCloseMachineUI()
{
    if (IsMachineUIOpen())
    {
        UE_LOG(LogTemp, Log, TEXT("[PlayerController] Closing machine UI with Close action"));
        CloseMachineInteractionUI();
    }
}
