#include "Characters/Player/EMRPlayerCharacter.h"

#include "Characters/Player/EMRPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Components/EMRInteractableDetectionComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRHubTabletActor.h"
#include "Shop/EMRItemActor.h"
#include "Shop/EMRItemData.h"
#include "Components/ChildActorComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "TimerManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "CommonInputSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "UI/Frontend/EMRGameUserSettings.h"
#include "Components/CapsuleComponent.h"
#include "Framework/EMRNightShiftGameState.h"
#include "InputCoreTypes.h"
#include "Components/WidgetComponent.h"


AEMRPlayerCharacter::AEMRPlayerCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    SetActorTickEnabled(false);

    // Character won't follow camera movement
    bUseControllerRotationYaw = false;
    bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->bUseControllerDesiredRotation = true;
    // -1 in yaw make the rotation instant
    GetCharacterMovement()->RotationRate = FRotator(0.f, -1.f, 0.f);

    InteractableDetectionComponent = CreateDefaultSubobject<UEMRInteractableDetectionComponent>(TEXT("InteractableDetectionComponent"));

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->TargetArmLength = 0.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom);
	
	LookTarget = CreateDefaultSubobject<USceneComponent>(TEXT("LookTarget"));
	LookTarget->SetupAttachment(Camera);

    HubTabletComponent = CreateDefaultSubobject<UChildActorComponent>(TEXT("HubTabletComponent"));
    HubTabletComponent->SetupAttachment(GetRootComponent());
	
	HubTabletInteraction = CreateDefaultSubobject<UWidgetInteractionComponent>(TEXT("HubTabletInteraction"));
	HubTabletInteraction->SetupAttachment(GetRootComponent());
	HubTabletInteraction->InteractionSource = EWidgetInteractionSource::CenterScreen;
	HubTabletInteraction->TraceChannel = ECC_Visibility;
	HubTabletInteraction->InteractionDistance = HubTabletInteractionDistance;
	HubTabletInteraction->bEnableHitTesting = true;
	HubTabletInteraction->bShowDebug = false;

    FirstPersonCarriedItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FirstPersonCarriedItemMesh"));
    if (FirstPersonCarriedItemMesh)
    {
    	FirstPersonCarriedItemMesh->SetupAttachment(Camera);
        FirstPersonCarriedItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        FirstPersonCarriedItemMesh->SetGenerateOverlapEvents(false);
        FirstPersonCarriedItemMesh->SetHiddenInGame(true);
        FirstPersonCarriedItemMesh->SetOnlyOwnerSee(true);
        FirstPersonCarriedItemMesh->SetCastShadow(false);
        FirstPersonCarriedItemMesh->bCastDynamicShadow = false;
    }
}

void AEMRPlayerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bCameraTransitionActive)
    {
        UpdateCameraTransition(DeltaSeconds);
    }

    if (bIsSeated && IsLocallyControlled())
    {
        UpdateLookTargetLocation(false);
    }
}


void AEMRPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (UCapsuleComponent* PlayerCapsuleComponent = GetCapsuleComponent())
    {
        PlayerCapsuleComponent->SetCapsuleSize(FixedCapsuleRadius, FixedCapsuleHalfHeight, true);
    }

    CachedPlayerController = GetController<APlayerController>();

    if (InteractableDetectionComponent && IsLocallyControlled())
    {
        InteractableDetectionComponent->OnTargetChanged.AddDynamic(this, &ThisClass::HandleInteractableTargetChanged);
    }

    CacheDefaultCameraBoomTransform();
    HandleSeatedCameraStateChanged();
    UpdateTickState();

    if (CameraBoom)
    {
        AddTickPrerequisiteComponent(CameraBoom);
    }

    InitializeFirstPersonCarriedItemMesh();
        InitializeHubTabletComponent();
        BindToHubTabletState();
}

void AEMRPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindFromHubTabletState();
	Super::EndPlay(EndPlayReason);
}


void AEMRPlayerCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();

    CachedAbilitySystemComponent = nullptr;
    CachedPlayerController = GetController<APlayerController>();

    AddGameplayMappingContext();

    CacheDefaultCameraBoomTransform();
    HandleSeatedCameraStateChanged();
    UpdateTickState();

    if (CameraBoom)
    {
        AddTickPrerequisiteComponent(CameraBoom);
    }

    InitializeFirstPersonCarriedItemMesh();
        InitializeHubTabletComponent();
        BindToHubTabletState();
}


void AEMRPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!ensureMsgf(EnhancedInputComponent, TEXT("%s: EnhancedInputComponent is null"), *GetName()))
	{
		return;
	}

	const bool bAllInputActionsValid =
		ensureMsgf(JumpInputAction, TEXT("JumpInputAction not set on %s"), *GetName()) &
			ensureMsgf(LookInputAction, TEXT("LookInputAction not set on %s"), *GetName()) &
				ensureMsgf(MoveInputAction, TEXT("MoveInputAction not set on %s"), *GetName());

	if (!bAllInputActionsValid)
	{
		return;
	}

	
    EnhancedInputComponent->BindAction(JumpInputAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
    EnhancedInputComponent->BindAction(LookInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandleLookInput);
    EnhancedInputComponent->BindAction(MoveInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMoveInput);

    for (const TPair<EAbilityInputID, TObjectPtr<const UInputAction>>& InputActionPair : GameplayAbilityInputActions)
    {
		if (!InputActionPair.Value)
		{
			ensureMsgf(false, TEXT("Ability InputAction missing for %d on %s"), static_cast<int32>(InputActionPair.Key), *GetName());
			continue;
		}
		
		EnhancedInputComponent->BindAction(InputActionPair.Value, ETriggerEvent::Started, this, &ThisClass::HandleAbilityInput, InputActionPair.Key);
	}
}


UAbilitySystemComponent* AEMRPlayerCharacter::GetAbilitySystemComponent() const
{
	if (!CachedAbilitySystemComponent)
	{
		const AEMRPlayerState* PS = GetPlayerState<AEMRPlayerState>();
		if (PS)
		{
			CachedAbilitySystemComponent = PS->GetAbilitySystemComponent();
		}
	}

	return CachedAbilitySystemComponent;
}


bool AEMRPlayerCharacter::HandleHubTabletInteract(AEMRHubTabletActor* TabletActor)
{
	return HandleHubTabletInteractInternal(TabletActor, nullptr);
}

AEMRHubTabletActor* AEMRPlayerCharacter::GetOwnedHubTablet() const
{
	return ResolveOwnedHubTablet();
}

bool AEMRPlayerCharacter::HandleHubTabletInteractWithHit(AEMRHubTabletActor* TabletActor, const FHitResult& HitResult)
{
	return HandleHubTabletInteractInternal(TabletActor, &HitResult);
}

bool AEMRPlayerCharacter::TryHandleWorldWidgetInteract(UWidgetComponent* TargetWidget, const FHitResult* HitResultOverride)
{
	if (!IsLocallyControlled() || !TargetWidget || !HubTabletInteraction || !Camera)
	{
		return false;
	}

	FHitResult LocalHitResult;
	const FHitResult* UseHitResult = HitResultOverride;

	if (!UseHitResult)
	{
		if (!GetWorld())
		{
			return false;
		}

		const FVector TraceStart = Camera->GetComponentLocation();
		const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * HubTabletInteractionDistance);
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TriageWidgetInteractTrace), false, this);
		TArray<FHitResult> HitResults;
		const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
		if (!bHit || HitResults.Num() == 0)
		{
			return false;
		}

		const FHitResult* BestWidgetHit = nullptr;
		for (const FHitResult& Hit : HitResults)
		{
			if (Hit.GetComponent() == TargetWidget)
			{
				if (!BestWidgetHit || Hit.Distance < BestWidgetHit->Distance)
				{
					BestWidgetHit = &Hit;
				}
			}
		}

		if (!BestWidgetHit)
		{
			return false;
		}

		LocalHitResult = *BestWidgetHit;
		UseHitResult = &LocalHitResult;
	}

	if (UseHitResult->GetComponent() != TargetWidget)
	{
		return false;
	}

	const bool bWasActive = HubTabletInteraction->IsActive();
	const bool bWasHitTesting = HubTabletInteraction->bEnableHitTesting;
	const EWidgetInteractionSource PreviousSource = HubTabletInteraction->InteractionSource;

	HubTabletInteraction->SetActive(true);
	HubTabletInteraction->bEnableHitTesting = true;
	HubTabletInteraction->InteractionSource = EWidgetInteractionSource::Custom;
	HubTabletInteraction->SetCustomHitResult(*UseHitResult);
	HubTabletInteraction->PressPointerKey(EKeys::LeftMouseButton);
	HubTabletInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
	HubTabletInteraction->InteractionSource = PreviousSource;
	HubTabletInteraction->bEnableHitTesting = bWasHitTesting;
	HubTabletInteraction->SetActive(bWasActive);
	return true;
}

bool AEMRPlayerCharacter::TryHandleHoveredWidgetInteract(UWidgetComponent* TargetWidget)
{
	if (!IsLocallyControlled() || !TargetWidget || !HubTabletInteraction)
	{
		return false;
	}

	if (HubTabletInteraction->GetHoveredWidgetComponent() != TargetWidget)
	{
		return false;
	}

	HubTabletInteraction->PressPointerKey(EKeys::LeftMouseButton);
	HubTabletInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
	return true;
}

bool AEMRPlayerCharacter::HandleHubTabletInteractInternal(AEMRHubTabletActor* TabletActor, const FHitResult* HitResultOverride)
{
	(void)HitResultOverride;

        if (!IsLocallyControlled())
        {
                return false;
        }

	const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
	if (!RunGS && GetWorld())
	{
		RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>();
	}

    if (!RunGS || RunGS->GetRunPhase() != EER_RunPhase::Hub || !RunGS->GetPendingTravelURL().IsEmpty()
            || RunGS->IsNightShiftSelectionCommitted())
    {
            return false;
    }

        if (!HubTabletInteraction)
        {
                return false;
        }

        if (!GetWorld() || !Camera)
        {
                return false;
        }

        const FHitResult* UseHitResult = nullptr;
        FHitResult TraceHitResult;
        if (!UseHitResult)
        {
                const FVector TraceStart = Camera->GetComponentLocation();
                const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * HubTabletInteractionDistance);
                FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HubTabletInteractTrace), false, this);
                QueryParams.AddIgnoredActor(this);

                TArray<FHitResult> HitResults;
                const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
                if (!bHit || HitResults.Num() == 0)
                {
                        return false;
                }

                const FHitResult* BestWidgetHit = nullptr;
                for (const FHitResult& Hit : HitResults)
                {
                        if (Cast<UWidgetComponent>(Hit.GetComponent()))
                        {
                                if (!BestWidgetHit || Hit.Distance < BestWidgetHit->Distance)
                                {
                                        BestWidgetHit = &Hit;
                                }
                        }
                }

                if (!BestWidgetHit)
                {
                        return false;
                }

                TraceHitResult = *BestWidgetHit;
                UseHitResult = &TraceHitResult;
        }

        UWidgetComponent* HitWidget = UseHitResult ? Cast<UWidgetComponent>(UseHitResult->GetComponent()) : nullptr;
        if (!HitWidget)
        {
                return false;
        }

        if (!TabletActor)
        {
                TabletActor = Cast<AEMRHubTabletActor>(HitWidget->GetOwner());
                if (!TabletActor)
                {
                        return false;
                }
        }

        UWidgetComponent* TabletWidget = TabletActor->GetTabletWidgetComponent();
        if (!TabletWidget || TabletWidget != HitWidget)
        {
                return false;
        }

        const bool bWasActive = HubTabletInteraction->IsActive();
        const bool bWasHitTesting = HubTabletInteraction->bEnableHitTesting;
        HubTabletInteraction->SetActive(true);
        HubTabletInteraction->bEnableHitTesting = true;

        const EWidgetInteractionSource PreviousSource = HubTabletInteraction->InteractionSource;
        HubTabletInteraction->InteractionSource = EWidgetInteractionSource::Custom;
        HubTabletInteraction->SetCustomHitResult(*UseHitResult);
        HubTabletInteraction->PressPointerKey(EKeys::LeftMouseButton);
        HubTabletInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
        HubTabletInteraction->InteractionSource = PreviousSource;
        HubTabletInteraction->bEnableHitTesting = bWasHitTesting;
        HubTabletInteraction->SetActive(bWasActive);
        return true;
}


void AEMRPlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	CachedAbilitySystemComponent = nullptr;
	BindToHubTabletState();
}

void AEMRPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRPlayerCharacter, bIsSeated);
    DOREPLIFETIME_CONDITION(AEMRPlayerCharacter, LookTargetLocation, COND_SkipOwner);
}

void AEMRPlayerCharacter::SetIsSeated(bool bInIsSeated)
{
    if (bIsSeated == bInIsSeated)
    {
        return;
    }

    bIsSeated = bInIsSeated;
    HandleSeatedCameraStateChanged();
    UpdateTickState();

    if (bIsSeated && IsLocallyControlled())
    {
        UpdateLookTargetLocation(true);
    }
}

void AEMRPlayerCharacter::ServerSetIsSeated_Implementation(bool bInIsSeated)
{
    SetIsSeated(bInIsSeated);
}

void AEMRPlayerCharacter::ServerSetLookTargetLocation_Implementation(const FVector& InLocation)
{
    if (!bIsSeated)
    {
        return;
    }

    LookTargetLocation = InLocation;
}

void AEMRPlayerCharacter::OnRep_IsSeated()
{
        HandleSeatedCameraStateChanged();
}

USkeletalMeshComponent* AEMRPlayerCharacter::ResolveSeatedCameraMesh() const    
{
        UActorComponent* Component = SeatedCameraMesh.GetComponent(const_cast<AEMRPlayerCharacter*>(this));
        return Cast<USkeletalMeshComponent>(Component);
}

USkeletalMeshComponent* AEMRPlayerCharacter::ResolvePlayerMeshComponent() const
{
    UActorComponent* Component = PlayerMeshComponent.GetComponent(const_cast<AEMRPlayerCharacter*>(this));
    return Cast<USkeletalMeshComponent>(Component);
}

bool AEMRPlayerCharacter::CanUseSeatedCameraSocket(const USkeletalMeshComponent* InMesh) const
{
        return InMesh && InMesh->DoesSocketExist(SeatedCameraSocketName);
}

void AEMRPlayerCharacter::HandleSeatedCameraStateChanged()
{
        if (!IsLocallyControlled() || !CameraBoom)
        {
                return;
        }

        if (!bCameraTransitionActive && bIsSeated == bCameraAttachedToSeat)
        {
                return;
        }

        StartCameraTransition(bIsSeated);
}

void AEMRPlayerCharacter::StartCameraTransition(bool bToSeated)
{
    if (!CameraBoom)
    {
        return;
        }

        if (bToSeated)
        {
                USkeletalMeshComponent* TargetMesh = ResolveSeatedCameraMesh();
                if (!CanUseSeatedCameraSocket(TargetMesh))
                {
                        return;
                }

                CameraTransitionTargetWorld = TargetMesh->GetSocketTransform(SeatedCameraSocketName, RTS_World);
        }
        else
        {
                CameraTransitionTargetWorld = GetDefaultCameraBoomWorldTransform();
        }

        CameraBoom->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

        CameraTransitionStartWorld = CameraBoom->GetComponentTransform();
    CameraTransitionElapsed = 0.f;
    bCameraTransitionActive = true;
    bCameraTransitionToSeated = bToSeated;
    UpdateTickState();

        if (SeatedCameraBlendDuration <= 0.f)
        {
                UpdateCameraTransition(0.f);
        }
}

void AEMRPlayerCharacter::UpdateCameraTransition(float DeltaSeconds)
{
        if (!bCameraTransitionActive || !CameraBoom)
        {
                return;
        }

        CameraTransitionElapsed += DeltaSeconds;
        const float Duration = FMath::Max(SeatedCameraBlendDuration, 0.f);
        const float Alpha = Duration > 0.f ? FMath::Clamp(CameraTransitionElapsed / Duration, 0.f, 1.f) : 1.f;

        const FVector StartLocation = CameraTransitionStartWorld.GetLocation();
        const FVector TargetLocation = CameraTransitionTargetWorld.GetLocation();
        const FVector NewLocation = FMath::Lerp(StartLocation, TargetLocation, Alpha);

        const FQuat StartRotation = CameraTransitionStartWorld.GetRotation();
        const FQuat TargetRotation = CameraTransitionTargetWorld.GetRotation();
        const FQuat NewRotation = FQuat::Slerp(StartRotation, TargetRotation, Alpha).GetNormalized();

        CameraBoom->SetWorldLocationAndRotation(NewLocation, NewRotation, false, nullptr, ETeleportType::None);

        if (Alpha >= 1.f)
        {
                FinishCameraTransition();
        }
}

void AEMRPlayerCharacter::FinishCameraTransition()
{
    bCameraTransitionActive = false;
    UpdateTickState();

        if (!CameraBoom)
        {
                return;
        }

        if (bCameraTransitionToSeated)
        {
                USkeletalMeshComponent* TargetMesh = ResolveSeatedCameraMesh();
                if (!CanUseSeatedCameraSocket(TargetMesh))
                {
                        return;
                }

                CameraBoom->AttachToComponent(TargetMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SeatedCameraSocketName);
                bCameraAttachedToSeat = true;
        }
        else
        {
                if (USceneComponent* RootComp = GetRootComponent())
                {
                        CameraBoom->AttachToComponent(RootComp, FAttachmentTransformRules::KeepWorldTransform);
                        CameraBoom->SetRelativeTransform(DefaultCameraBoomRelativeTransform);
                }

                bCameraAttachedToSeat = false;
        }
} 

FTransform AEMRPlayerCharacter::GetDefaultCameraBoomWorldTransform() const
{
        if (USceneComponent* RootComp = GetRootComponent())
        {
                return DefaultCameraBoomRelativeTransform * RootComp->GetComponentTransform();
        }

        return CameraBoom ? CameraBoom->GetComponentTransform() : FTransform::Identity;
}

void AEMRPlayerCharacter::CacheDefaultCameraBoomTransform()
{
    if (CameraBoom)
    {
        DefaultCameraBoomRelativeTransform = CameraBoom->GetRelativeTransform();
    }
}


void AEMRPlayerCharacter::UpdateLookTargetLocation(bool bForceReplication)
{
    if (!IsLocallyControlled() || !bIsSeated)
    {
        return;
    }
	

    const FVector NewLocation = LookTarget->GetComponentLocation();
    const bool bShouldReplicate = bForceReplication || !NewLocation.Equals(LookTargetLocation, 0.1f);
    LookTargetLocation = NewLocation;

    if (bShouldReplicate)
    {
        if (HasAuthority())
        {
            LookTargetLocation = NewLocation;
        }
        else
        {
            ServerSetLookTargetLocation(NewLocation);
        }
    }
}

void AEMRPlayerCharacter::UpdateTickState()
{
    const bool bShouldTick = bCameraTransitionActive || (bIsSeated && IsLocallyControlled());
    SetActorTickEnabled(bShouldTick);
}



void AEMRPlayerCharacter::AddGameplayMappingContext() const
{
	if (CachedPlayerController.IsValid() && GameplayInputMappingContext)
	{
		UEnhancedInputLocalPlayerSubsystem* InputSubsystem = CachedPlayerController->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
		
		if (InputSubsystem)
		{
			constexpr int32 MappingPriority = 0;
			InputSubsystem->RemoveMappingContext(GameplayInputMappingContext);
			InputSubsystem->AddMappingContext(GameplayInputMappingContext, MappingPriority);	
		}
	}
}


void AEMRPlayerCharacter::HandleLookInput(const FInputActionValue& InputActionValue) 
{
	FVector2D InputValue = InputActionValue.Get<FVector2D>();
	if (CachedPlayerController.IsValid() && !InputValue.IsNearlyZero())
	{
		const UEMRGameUserSettings* GameUserSettings = UEMRGameUserSettings::Get();
		const UCommonInputSubsystem* CommonInputSubsystem = UCommonInputSubsystem::Get(CachedPlayerController->GetLocalPlayer());
		const ECommonInputType CurrentInputType = CommonInputSubsystem ? CommonInputSubsystem->GetCurrentInputType() : ECommonInputType::MouseAndKeyboard;

		float Sensitivity = LookSensitivity;
		bool bInvertX = false;
		bool bInvertY = false;

		if (GameUserSettings)
		{
			if (CurrentInputType == ECommonInputType::Gamepad)
			{
				Sensitivity *= GameUserSettings->GetGamepadSensitivity();
				bInvertX = GameUserSettings->GetGamepadInvertX();
				bInvertY = GameUserSettings->GetGamepadInvertY();
			}
			else
			{
				Sensitivity *= GameUserSettings->GetMouseSensitivity();
				bInvertX = GameUserSettings->GetMouseInvertX();
				bInvertY = GameUserSettings->GetMouseInvertY();
			}
		}

		InputValue *= Sensitivity;
		InputValue.X *= bInvertX ? -1.f : 1.f;
		InputValue.Y *= bInvertY ? -1.f : 1.f;

		AddControllerYawInput(InputValue.X);
		AddControllerPitchInput(InputValue.Y);
	}
}


void AEMRPlayerCharacter::HandleMoveInput(const FInputActionValue& InputActionValue)
{
    if (bIsSeated)
    {
        return;
    }

    const FVector2D InputValue = InputActionValue.Get<FVector2D>();
    if (CachedPlayerController.IsValid() && !InputValue.IsNearlyZero())
    {
        const FRotator PlayerControllerRotation = CachedPlayerController->GetControlRotation();
        const FRotator PlayerControllerRotationYaw = FRotator(0.f, PlayerControllerRotation.Yaw, 0.f);

        const FVector PlayerControllerForwardDirection = FRotationMatrix(PlayerControllerRotationYaw).GetUnitAxis(EAxis::X);
        const FVector PlayerControllerRightDirection = FRotationMatrix(PlayerControllerRotationYaw).GetUnitAxis(EAxis::Y);

        AddMovementInput(PlayerControllerRightDirection, InputValue.X);
        AddMovementInput(PlayerControllerForwardDirection, InputValue.Y);
    }
}


void AEMRPlayerCharacter::HandleInteractableTargetChanged(AActor* NewTarget)
{
    if (PreviousInteractableTarget.IsValid())
    {
        if (UEMRInteractableComponent* PreviousInteractableComponent = PreviousInteractableTarget->FindComponentByClass<UEMRInteractableComponent>())
        {
            PreviousInteractableComponent->ClearHighlight();
            PreviousInteractableComponent->HideNameWidget();
        }
    }

    PreviousInteractableTarget = NewTarget;

    if (!IsValid(NewTarget))
    {
        return;
    }

    if (!NewTarget->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
    {
        return;
    }

    if (UEMRInteractableComponent* InteractableComponent = NewTarget->FindComponentByClass<UEMRInteractableComponent>())
    {
        InteractableComponent->ApplyHighlight();
        InteractableComponent->ShowNameWidget();
    }
}


void AEMRPlayerCharacter::HandleAbilityInput(EAbilityInputID AbilityInputID)
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PlayerCharacter] HandleAbilityInput - ASC not available"));
        return;
        }

        if (AbilityInputID == EAbilityInputID::Confirm)
        {
                UE_LOG(LogTemp, Warning, TEXT("[PlayerCharacter] Confirm input pressed (%s)"), *GetName());
        }

        if (TryHandleWorldWidgetClick(AbilityInputID))
        {
                return;
        }

        ASC->AbilityLocalInputPressed(static_cast<int32>(AbilityInputID));
}


void AEMRPlayerCharacter::SetInputEnabled(const bool bIsEnabled)
{
    APlayerController* PlayerController = CachedPlayerController.Get();
    if (!PlayerController) { return; }
	
	if (bIsEnabled)
	{
		EnableInput(PlayerController);	
	}
	else
	{
        DisableInput(PlayerController);
    }
}


void AEMRPlayerCharacter::InitializeFirstPersonCarriedItemMesh()
{
    if (FirstPersonCarriedItemMesh)
    {
        FirstPersonCarriedItemMesh->SetHiddenInGame(true);
    }

    if (IsLocallyControlled())
    {
        StartCarriedItemRefreshTimer();
        RefreshFirstPersonCarriedItem();
    }
}


void AEMRPlayerCharacter::StartCarriedItemRefreshTimer()
{
    if (!IsLocallyControlled() || !GetWorld())
    {
        return;
    }

    if (!GetWorldTimerManager().IsTimerActive(CarriedItemRefreshHandle))
    {
        const float Interval = FMath::Max(FirstPersonCarriedItemRefreshInterval, 0.05f);
        GetWorldTimerManager().SetTimer(CarriedItemRefreshHandle, this, &ThisClass::RefreshFirstPersonCarriedItem, Interval, true);
    }
}


void AEMRPlayerCharacter::StopCarriedItemRefreshTimer()
{
    if (GetWorld())
    {
        GetWorldTimerManager().ClearTimer(CarriedItemRefreshHandle);
    }
}


void AEMRPlayerCharacter::RefreshFirstPersonCarriedItem()
{
    if (!FirstPersonCarriedItemMesh)
    {
        return;
    }

    if (!IsLocallyControlled())
    {
        FirstPersonCarriedItemMesh->SetStaticMesh(nullptr);
        FirstPersonCarriedItemMesh->SetHiddenInGame(true);
        CachedCarriedActor = nullptr;
        StopCarriedItemRefreshTimer();
        return;
    }
	

    AActor* CarriedActor = FindCarriedActor();
    CachedCarriedActor = CarriedActor;

    UStaticMesh* CarriedMesh = nullptr;
    FVector RelativeLocation = FVector::ZeroVector;
    FRotator RelativeRotation = FRotator::ZeroRotator;
    FVector RelativeScale = FVector::OneVector;
    if (const AEMRItemActor* ItemActor = Cast<AEMRItemActor>(CarriedActor))
    {
        if (const UEMRItemData* ItemData = ItemActor->GetItemData())
        {
            CarriedMesh = ItemData->GetWorldItemMesh();
            RelativeLocation = ItemData->GetFirstPersonMeshRelativeLocation();
            RelativeRotation = ItemData->GetFirstPersonMeshRelativeRotation();
            RelativeScale = ItemData->GetFirstPersonMeshRelativeScale();
        }

        if (!CarriedMesh)
        {
            if (const UStaticMeshComponent* StaticMeshComponent = ItemActor->FindComponentByClass<UStaticMeshComponent>())
            {
                CarriedMesh = StaticMeshComponent->GetStaticMesh();
            }
        }
    }
    else if (const UStaticMeshComponent* StaticMeshComponent = CarriedActor ? CarriedActor->FindComponentByClass<UStaticMeshComponent>() : nullptr)
    {
        CarriedMesh = StaticMeshComponent->GetStaticMesh();
    }

    FirstPersonCarriedItemMesh->SetStaticMesh(CarriedMesh);
    FirstPersonCarriedItemMesh->SetRelativeLocation(RelativeLocation);
    FirstPersonCarriedItemMesh->SetRelativeRotation(RelativeRotation);
    FirstPersonCarriedItemMesh->SetRelativeScale3D(RelativeScale);
    const bool bShouldShowMesh = CarriedMesh != nullptr && CarriedActor != nullptr;
    FirstPersonCarriedItemMesh->SetHiddenInGame(!bShouldShowMesh);
}


AActor* AEMRPlayerCharacter::FindCarriedActor() const
{
    TArray<AActor*> AttachedActors;
    GetAttachedActors(AttachedActors);

    for (AActor* Attached : AttachedActors)
    {
        if (!Attached)
        {
            continue;
        }

        if (UEMRCarryableComponent* Carryable = Attached->FindComponentByClass<UEMRCarryableComponent>())
        {
            if (Carryable->IsCarried() && Attached->GetAttachParentActor() == this)
            {
                return Attached;
            }
        }
    }

    return nullptr;
}

void AEMRPlayerCharacter::InitializeHubTabletComponent()
{
	if (!HubTabletComponent)
	{
		return;
	}

	if (HubTabletClass && HubTabletComponent->GetChildActorClass() != HubTabletClass)
	{
		HubTabletComponent->SetChildActorClass(HubTabletClass);
	}

        if (USkeletalMeshComponent* MeshComponent = ResolvePlayerMeshComponent())
        {
                if (MeshComponent->DoesSocketExist(HubTabletSocketName))
                {
                        HubTabletComponent->AttachToComponent(MeshComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HubTabletSocketName);
                }
                else
                {
                        HubTabletComponent->AttachToComponent(MeshComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
                        UE_LOG(LogTemp, Warning, TEXT("[HubTablet] Socket %s missing on %s"), *HubTabletSocketName.ToString(), *GetNameSafe(MeshComponent));
                }

                if (HubTabletInteraction)
                {
                        HubTabletInteraction->AttachToComponent(MeshComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
                }
        }

	if (HubTabletInteraction)
	{
		HubTabletInteraction->InteractionSource = EWidgetInteractionSource::CenterScreen;
		HubTabletInteraction->TraceChannel = ECC_Visibility;
		HubTabletInteraction->InteractionDistance = HubTabletInteractionDistance;
		HubTabletInteraction->bEnableHitTesting = false;
		HubTabletInteraction->SetActive(false);

		if (!IsLocallyControlled())
		{
			HubTabletInteraction->SetActive(false);
			HubTabletInteraction->bEnableHitTesting = false;
		}
	}

	if (AEMRHubTabletActor* TabletActor = ResolveOwnedHubTablet())
	{
		TabletActor->SetOwner(this);
		TabletActor->RefreshOwnerPlayer();
	}
}

void AEMRPlayerCharacter::BindToHubTabletState()
{
	if (!GetWorld())
	{
		return;
	}

	if (AEMRNightShiftGameState* RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>())
	{
		CachedNightShiftGameState = RunGS;

		if (!HubTabletRunPhaseHandle.IsValid())
		{
			HubTabletRunPhaseHandle = RunGS->OnRunPhaseChanged().AddUObject(this, &ThisClass::HandleHubTabletRunPhaseChanged);
		}

		if (!HubTabletPendingTravelHandle.IsValid())
		{
			HubTabletPendingTravelHandle = RunGS->OnPendingTravelChanged().AddUObject(this, &ThisClass::HandleHubTabletPendingTravelChanged);
		}

		if (!HubTabletSelectionCommittedHandle.IsValid())
		{
			HubTabletSelectionCommittedHandle = RunGS->OnNightShiftSelectionCommittedChanged().AddUObject(this, &ThisClass::HandleHubTabletSelectionCommittedChanged);
		}

		UpdateHubTabletState();
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(HubTabletBindRetryHandle);
	GetWorld()->GetTimerManager().SetTimer(HubTabletBindRetryHandle, this, &ThisClass::BindToHubTabletState, 0.2f, false);
}

void AEMRPlayerCharacter::UnbindFromHubTabletState()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HubTabletBindRetryHandle);
	}

	if (AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get())
	{
		if (HubTabletRunPhaseHandle.IsValid())
		{
			RunGS->OnRunPhaseChanged().Remove(HubTabletRunPhaseHandle);
			HubTabletRunPhaseHandle.Reset();
		}

		if (HubTabletPendingTravelHandle.IsValid())
		{
			RunGS->OnPendingTravelChanged().Remove(HubTabletPendingTravelHandle);
			HubTabletPendingTravelHandle.Reset();
		}

		if (HubTabletSelectionCommittedHandle.IsValid())
		{
			RunGS->OnNightShiftSelectionCommittedChanged().Remove(HubTabletSelectionCommittedHandle);
			HubTabletSelectionCommittedHandle.Reset();
		}
	}

	CachedNightShiftGameState.Reset();
}

void AEMRPlayerCharacter::UpdateHubTabletState()
{
	const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
	if (!RunGS && GetWorld())
	{
		RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>();
	}

	UpdateHubRotationBehavior(RunGS);

	const bool bInHubPhase = RunGS && RunGS->GetRunPhase() == EER_RunPhase::Hub;
	const bool bHasPendingTravel = RunGS && !RunGS->GetPendingTravelURL().IsEmpty();
	const bool bSelectionCommitted = RunGS && RunGS->IsNightShiftSelectionCommitted();
	const bool bShouldShowTablet = bInHubPhase && !bHasPendingTravel;

	if (AEMRHubTabletActor* TabletActor = ResolveOwnedHubTablet())
	{
		TabletActor->SetActorHiddenInGame(!bShouldShowTablet);
		TabletActor->SetTabletInteractionEnabled(bShouldShowTablet && !bSelectionCommitted);
	}

        if (HubTabletInteraction)
        {
                const bool bEnableInteraction = IsLocallyControlled() && bShouldShowTablet && !bSelectionCommitted;
                HubTabletInteraction->SetActive(bEnableInteraction);
                HubTabletInteraction->bEnableHitTesting = false;
        }
}

void AEMRPlayerCharacter::UpdateHubRotationBehavior(const AEMRNightShiftGameState* RunGS)
{
	if (!RunGS)
	{
		return;
	}

	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		const bool bUseControllerRotation = RunGS->GetRunPhase() != EER_RunPhase::Hub;
		MovementComponent->bUseControllerDesiredRotation = bUseControllerRotation;
	}
}

void AEMRPlayerCharacter::HandleHubTabletRunPhaseChanged(EER_RunPhase NewPhase, EER_RunPhase PreviousPhase)
{
	UpdateHubTabletState();
}

void AEMRPlayerCharacter::HandleHubTabletPendingTravelChanged()
{
	UpdateHubTabletState();
}

void AEMRPlayerCharacter::HandleHubTabletSelectionCommittedChanged()
{
	UpdateHubTabletState();
}

bool AEMRPlayerCharacter::TryHandleTabletInteract(EAbilityInputID AbilityInputID)
{
        if (!IsLocallyControlled() || AbilityInputID != HubTabletInteractInput)
        {
                return false;
        }

	const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
	if (!RunGS && GetWorld())
	{
		RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>();
	}

	if (!RunGS || RunGS->GetRunPhase() != EER_RunPhase::Hub || !RunGS->GetPendingTravelURL().IsEmpty() || RunGS->IsNightShiftSelectionCommitted())
	{
		return false;
	}

	if (!HubTabletInteraction)
	{
		return false;
	}

	AEMRHubTabletActor* TabletActor = ResolveOwnedHubTablet();
	if (!TabletActor)
	{
		return false;
	}

	UWidgetComponent* TabletWidget = TabletActor->GetTabletWidgetComponent();
	if (!TabletWidget)
	{
		return false;
	}

	if (HubTabletInteraction->GetHoveredWidgetComponent() != TabletWidget)
	{
		return false;
	}

	HubTabletInteraction->PressPointerKey(EKeys::LeftMouseButton);
        HubTabletInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
        return true;
}

bool AEMRPlayerCharacter::TryHandleWorldWidgetClick(EAbilityInputID AbilityInputID)
{
        if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Confirm)
        {
                return false;
        }

        if (!GetWorld() || !Camera || !HubTabletInteraction)
        {
                return false;
        }

        const FVector TraceStart = Camera->GetComponentLocation();
        const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * WorldWidgetInteractionDistance);
        FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WorldWidgetInteractTrace), false, this);
        QueryParams.AddIgnoredActor(this);

        TArray<FHitResult> HitResults;
        const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, WorldWidgetInteractionTraceChannel, QueryParams);
        if (!bHit || HitResults.Num() == 0)
        {
                return false;
        }

        const FHitResult* BestWidgetHit = nullptr;
        for (const FHitResult& Hit : HitResults)
        {
                if (Cast<UWidgetComponent>(Hit.GetComponent()))
                {
                        if (!BestWidgetHit || Hit.Distance < BestWidgetHit->Distance)
                        {
                                BestWidgetHit = &Hit;
                        }
                }
        }

        if (!BestWidgetHit)
        {
                return false;
        }

        const bool bWasActive = HubTabletInteraction->IsActive();
        const bool bWasHitTesting = HubTabletInteraction->bEnableHitTesting;
        const EWidgetInteractionSource PreviousSource = HubTabletInteraction->InteractionSource;
        HubTabletInteraction->SetActive(true);
        HubTabletInteraction->bEnableHitTesting = true;
        HubTabletInteraction->InteractionSource = EWidgetInteractionSource::Custom;
        HubTabletInteraction->SetCustomHitResult(*BestWidgetHit);
        HubTabletInteraction->PressPointerKey(EKeys::LeftMouseButton);
        HubTabletInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
        HubTabletInteraction->InteractionSource = PreviousSource;
        HubTabletInteraction->bEnableHitTesting = bWasHitTesting;
        HubTabletInteraction->SetActive(bWasActive);
        UE_LOG(LogTemp, Warning, TEXT("[WorldWidgetClick] Clicked widget component %s (%s)"),
                *GetNameSafe(BestWidgetHit->GetComponent()), *GetName());
        return true;
}

AEMRHubTabletActor* AEMRPlayerCharacter::ResolveOwnedHubTablet() const
{
	return HubTabletComponent ? Cast<AEMRHubTabletActor>(HubTabletComponent->GetChildActor()) : nullptr;
}


void AEMRPlayerCharacter::GrantStartupAbilities()
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (StartupAbilities.IsEmpty() || !ASC || !HasAuthority())
    {
		return;
	}
	

	for (const TPair<EAbilityInputID, TSubclassOf<UGameplayAbility>>& AbilityPair : StartupAbilities)
	{
		if (AbilityPair.Value)
		{
			const int32 InputID = static_cast<int32>(AbilityPair.Key);
            
			FGameplayAbilitySpec AbilitySpec(
				AbilityPair.Value,  
				1,                  
				InputID,     
				this 
			);

			ASC->GiveAbility(AbilitySpec);
		}
	}

    for (const TSubclassOf<UGameplayAbility>& AbilityClass : PassiveAbilities)
    {
        if (AbilityClass)
        {
            FGameplayAbilitySpec AbilitySpec(
                    AbilityClass,
                    1,
                    INDEX_NONE,
                    this
            );
            ASC->GiveAbility(AbilitySpec);
        }
    }
}
