
#include "EMRPlayerCharacter.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "EMRPlayerState.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "AbilitySystemComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRItemBox.h"
#include "EMRTags.h"
#include "LOD/EMRCollisionChannels.h"
#include "GAS/Abilities/EMRGameplayAbility_HandleItemBox.h"


AEMRPlayerCharacter::AEMRPlayerCharacter()
{
	InitializeCameraRig();
}


void AEMRPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	InvalidateAbilitySystemCache();

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		UE_LOG(LogTemp, Log, TEXT("[PlayerCharacter] ASC re-cached on client restart"));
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
		ensureMsgf(MoveInputAction, TEXT("MoveInputAction not set on %s"), *GetName());

	if (!bAllInputActionsValid)
	{
		return;
	}

	
        EnhancedInputComponent->BindAction(JumpInputAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
        EnhancedInputComponent->BindAction(LookInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandleLookInput);
        EnhancedInputComponent->BindAction(MoveInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMoveInput);

        if (PlaceItemBoxInputAction)
        {
                EnhancedInputComponent->BindAction(PlaceItemBoxInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandlePlaceItemBoxInput);
        }
        else
        {
                UE_LOG(LogTemp, Warning, TEXT("PlaceItemBoxInputAction not set on %s"), *GetName());
        }
	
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


void AEMRPlayerCharacter::HandlePlaceItemBoxInput(const FInputActionValue& /*InputActionValue*/)
{
        UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
        if (!ASC)
        {
                UE_LOG(LogTemp, Warning, TEXT("[PlayerCharacter] HandlePlaceItemBoxInput - ASC not available"));
                return;
        }

        FGameplayEventData EventData;
        EventData.EventTag   = EMRTags::Event::ItemBox::Place;
        EventData.Instigator = this;
        EventData.Target     = GetCarriedItemBox();
        EventData.OptionalObject = EventData.Target;

        ASC->HandleGameplayEvent(EMRTags::Event::ItemBox::Place, &EventData);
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


AEMRItemBox* AEMRPlayerCharacter::GetCarriedItemBox() const
{
        TArray<AActor*> AttachedActors;
        GetAttachedActors(AttachedActors);

        for (AActor* AttachedActor : AttachedActors)
        {
                if (AEMRItemBox* ItemBox = Cast<AEMRItemBox>(AttachedActor))
                {
                        if (UEMRCarryableComponent* Carryable = ItemBox->GetCarryableComponent())
                        {
                                if (Carryable->IsCarried() && ItemBox->GetAttachParentActor() == this)
                                {
                                        return ItemBox;
                                }
                        }
                }
        }

        return nullptr;
}


