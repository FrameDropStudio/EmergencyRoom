
#include "Characters/Player/EMRPlayerCharacter.h"


#include "Characters/Player/EMRPlayerState.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "AbilitySystemComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "GAS/Abilities/EMRGameplayAbility_PickItemBox.h"
#include "GAS/Abilities/EMRGameplayAbility_SelectNightShift.h"
#include "Components/EMRInteractableDetectionComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "UI/Interaction/EMRInteractableNameWidget.h"
#include "Components/WidgetComponent.h"


AEMRPlayerCharacter::AEMRPlayerCharacter()
{
    // Character won't follow camera movement
    bUseControllerRotationYaw = false;
    bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	
	GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->bUseControllerDesiredRotation = true;
    // -1 in yaw make the rotation instant
    GetCharacterMovement()->RotationRate = FRotator(0.f, -1.f, 0.f);

    InteractableDetectionComponent = CreateDefaultSubobject<UEMRInteractableDetectionComponent>(TEXT("InteractableDetectionComponent"));
    InteractableNameWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractableNameWidgetComponent"));
    InteractableNameWidgetComponent->SetupAttachment(RootComponent);
    InteractableNameWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
    InteractableNameWidgetComponent->SetDrawAtDesiredSize(true);
    InteractableNameWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InteractableNameWidgetComponent->SetVisibility(false);
}


void AEMRPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();

    CachedPlayerController = GetController<APlayerController>();

    if (InteractableDetectionComponent && IsLocallyControlled())
    {
        InteractableDetectionComponent->OnTargetChanged.AddDynamic(this, &ThisClass::HandleInteractableTargetChanged);
    }

    if (IsLocallyControlled() && CachedPlayerController.IsValid() && InteractableNameWidgetClass)
    {
        InteractableNameWidgetComponent->SetWidgetClass(InteractableNameWidgetClass);
        InteractableNameWidgetComponent->InitWidget();
        InteractableNameWidgetComponent->SetHiddenInGame(true);

        InteractableNameWidgetInstance = Cast<UEMRInteractableNameWidget>(InteractableNameWidgetComponent->GetUserWidgetObject());

        if (InteractableNameWidgetInstance)
        {
            InteractableNameWidgetInstance->ClearInteractableInfo();
        }
    }
}


void AEMRPlayerCharacter::PawnClientRestart()
{
        Super::PawnClientRestart();

	CachedAbilitySystemComponent = nullptr;
	CachedPlayerController = GetController<APlayerController>();
	
	AddGameplayMappingContext();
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


void AEMRPlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	CachedAbilitySystemComponent = nullptr;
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
	const FVector2D InputValue = InputActionValue.Get<FVector2D>() * LookSensitivity;
	if (CachedPlayerController.IsValid() && !InputValue.IsNearlyZero())
	{
		AddControllerYawInput(InputValue.X);
		AddControllerPitchInput(InputValue.Y);
	}
}


void AEMRPlayerCharacter::HandleMoveInput(const FInputActionValue& InputActionValue)
{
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
        }
    }

    PreviousInteractableTarget = NewTarget;

    if (!IsValid(NewTarget))
    {
        HideInteractableNameWidget();
        return;
    }

    if (!NewTarget->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
    {
        HideInteractableNameWidget();
        return;
    }

    if (UEMRInteractableComponent* InteractableComponent = NewTarget->FindComponentByClass<UEMRInteractableComponent>())
    {
        InteractableComponent->ApplyHighlight();
    }

    if (InteractableNameWidgetInstance)
    {
        const FText DisplayName = IEMRInteractableInterface::Execute_GetInteractableDisplayName(NewTarget);
        InteractableNameWidgetInstance->UpdateInteractableInfo(DisplayName);
        UpdateInteractableWidgetTransform(NewTarget);
        InteractableNameWidgetComponent->SetHiddenInGame(false);
    }
}


void AEMRPlayerCharacter::HideInteractableNameWidget()
{
    if (InteractableNameWidgetInstance)
    {
        InteractableNameWidgetInstance->ClearInteractableInfo();
    }

    if (InteractableNameWidgetComponent)
    {
        InteractableNameWidgetComponent->SetHiddenInGame(true);
    }
}


void AEMRPlayerCharacter::UpdateInteractableWidgetTransform(AActor* TargetActor)
{
    if (!TargetActor || !InteractableNameWidgetComponent)
    {
        return;
    }

    FVector BoundsOrigin;
    FVector BoundsExtent;
    TargetActor->GetActorBounds(true, BoundsOrigin, BoundsExtent);

    FVector ViewLocation = FVector::ZeroVector;
    FRotator ViewRotation = FRotator::ZeroRotator;
    if (CachedPlayerController.IsValid())
    {
        CachedPlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
    }

    const FVector UpOffset(0.f, 0.f, BoundsExtent.Z + InteractableWidgetHeightOffset);
    FVector RightVector = FVector::CrossProduct(ViewRotation.Vector(), FVector::UpVector);
    if (!RightVector.Normalize())
    {
        RightVector = FVector::RightVector;
    }

    const float SideDistance = FMath::Max(BoundsExtent.Size() * 0.25f, InteractableWidgetSideOffset);
    const FVector SideOffset = RightVector * SideDistance;

    const FVector WidgetLocation = BoundsOrigin + UpOffset + SideOffset;
    const FRotator WidgetRotation = (ViewLocation - WidgetLocation).Rotation();

    InteractableNameWidgetComponent->SetWorldLocation(WidgetLocation);
    InteractableNameWidgetComponent->SetWorldRotation(WidgetRotation);
}


void AEMRPlayerCharacter::HandleAbilityInput(EAbilityInputID AbilityInputID)
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC)
    {
		UE_LOG(LogTemp, Warning, TEXT("[PlayerCharacter] HandleAbilityInput - ASC not available"));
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


/*void AEMRPlayerCharacter::LogGrantedAbilities() const
{
    if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
    {
        UE_LOG(LogTemp, Log, TEXT("[PlayerCharacter] --- Granted Abilities ---"));
        for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
        {
            const FString AbilityName = Spec.Ability ? Spec.Ability->GetName() : TEXT("None");
            UE_LOG(LogTemp, Log, TEXT("  - %s | Level %d | InputID %d"), *AbilityName, Spec.Level, Spec.InputID);
        }
    }
}*/


