#include "EMRPlayerCharacter.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "EMRPlayerState.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "AbilitySystemComponent.h"
#include "EMRTags.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRItemBox.h"
#include "LOD/EMRCollisionChannels.h"
#include "GAS/Abilities/EMRGameplayAbility_HandleItemBox.h"
#include "Interaction/EMRClinicItemActor.h"


AEMRPlayerCharacter::AEMRPlayerCharacter()
{
	InitializeCameraRig();
}


void AEMRPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	InvalidateAbilitySystemCache();

	if (UAbilitySystemComponent* PlayerASC = GetAbilitySystemComponent())
	{
		UE_LOG(LogTemp, Log, TEXT("[PlayerCharacter] ASC re-cached on client restart: %s"), *PlayerASC->GetName());
		LogGrantedAbilities();
	}
	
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
                ensureMsgf(MoveInputAction, TEXT("MoveInputAction not set on %s"), *GetName()) &
                ensureMsgf(PlaceInputAction, TEXT("PlaceInputAction not set on %s"), *GetName());

	if (!bAllInputActionsValid)
	{
		return;
	}

	
    EnhancedInputComponent->BindAction(JumpInputAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
    EnhancedInputComponent->BindAction(LookInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandleLookInput);
    EnhancedInputComponent->BindAction(MoveInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMoveInput);
    EnhancedInputComponent->BindAction(PlaceInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandlePlaceInput);

    for (const TPair<EAbilityInputID, TObjectPtr<const UInputAction>>& InputActionPair : GameplayAbilityInputActions)
    {
		if (!InputActionPair.Value)
		{
			ensureMsgf(false, TEXT("Ability InputAction missing for %d on %s"), static_cast<int32>(InputActionPair.Key), *GetName());
			continue;
		}
		
		EnhancedInputComponent->BindAction(InputActionPair.Value, ETriggerEvent::Triggered, this, &ThisClass::HandleAbilityInput, InputActionPair.Key);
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

	InvalidateAbilitySystemCache();
}


void AEMRPlayerCharacter::InvalidateAbilitySystemCache()
{
	CachedAbilitySystemComponent = nullptr;
}


void AEMRPlayerCharacter::InitializeCameraRig()
{
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Camera Boom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->TargetArmLength = 300.f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->ProbeChannel = ECC_SpringArm;
	
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	
	// Character won't follow camera movement
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	// -1 in yaw make the rotation instant
	GetCharacterMovement()->RotationRate = FRotator(0.f, -1.f, 0.f);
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
	const FVector2D InputValue = InputActionValue.Get<FVector2D>();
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


void AEMRPlayerCharacter::HandlePlaceInput(const FInputActionValue& InputActionValue)
{
    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[PlayerCharacter] HandlePlaceInput - ASC not available"));
        return;
    }
	
    TArray<AActor*> AttachedActors;
    GetAttachedActors(AttachedActors);

	for (AActor* AttachedActor : AttachedActors)
	{
		if (!AttachedActor)
		{
			continue;
		}

		AEMRClinicItemActor* ClinicItem = Cast<AEMRClinicItemActor>(AttachedActor);
		if (!ClinicItem) continue;

		UEMRCarryableComponent* Carryable = AttachedActor->FindComponentByClass<UEMRCarryableComponent>();
		if (!Carryable || !Carryable->IsCarried() || AttachedActor->GetAttachParentActor() != this)
		{
			continue;
		}

		FGameplayEventData PlacementEvent;
		if (Carryable->BuildPlacementEventData(this, PlacementEvent))
		{
			ASC->HandleGameplayEvent(PlacementEvent.EventTag, &PlacementEvent);
			return;
		}
	}

	// 2) If carrying an item box, request a clinic item placement event instead of dropping the box.
	for (AActor* AttachedActor : AttachedActors)
	{
		AEMRItemBox* ItemBox = Cast<AEMRItemBox>(AttachedActor);
		if (!ItemBox)
		{
			continue;
		}

		UEMRCarryableComponent* Carryable = ItemBox->FindComponentByClass<UEMRCarryableComponent>();
		if (!Carryable || !Carryable->IsCarried() || ItemBox->GetAttachParentActor() != this)
		{
			continue;
		}

		// Prefer extracting a clinic item when the box still contains stock; otherwise fall back to placing the box itself.
		if (ItemBox->GetContainedCount() > 0)
		{
			FGameplayEventData PlacementEvent;
			PlacementEvent.EventTag       = EMRTags::Event::Item::Place;
			PlacementEvent.Instigator     = this;
			PlacementEvent.Target         = ItemBox;
			PlacementEvent.OptionalObject = ItemBox;

			ASC->HandleGameplayEvent(PlacementEvent.EventTag, &PlacementEvent);
			return;
		}

		FGameplayEventData PlacementEvent;
		if (Carryable->BuildPlacementEventData(this, PlacementEvent))
		{
			ASC->HandleGameplayEvent(PlacementEvent.EventTag, &PlacementEvent);
			return;
		}
	}
	
    UE_LOG(LogTemp, Verbose, TEXT("[PlayerCharacter] HandlePlaceInput - No carried actor to place"));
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


void AEMRPlayerCharacter::LogGrantedAbilities() const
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
}


AEMRItemBox* AEMRPlayerCharacter::GetCarriedItemBox() const
{
    TArray<AActor*> AttachedActors;
    GetAttachedActors(AttachedActors);

    for (AActor* AttachedActor : AttachedActors)
    {
    	AEMRItemBox* ItemBox = Cast<AEMRItemBox>(AttachedActor);
        if (!ItemBox) continue;

    	UEMRCarryableComponent* Carryable = ItemBox->GetCarryableComponent();
        if (!Carryable) continue;
    	
        if (Carryable->IsCarried() && ItemBox->GetAttachParentActor() == this)
        {
            return ItemBox;
        }
    }

    return nullptr;
}
