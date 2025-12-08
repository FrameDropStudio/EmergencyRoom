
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
#include "Materials/MaterialInstanceDynamic.h"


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
}


void AEMRPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();

    CachedPlayerController = GetController<APlayerController>();

    if (InteractableHighlightMaterialInstance)
    {
        InteractableHighlightDynamicMaterial = UMaterialInstanceDynamic::Create(InteractableHighlightMaterialInstance, this);
        UpdateInteractableOutlineColor(FLinearColor::Transparent);

        if (Camera && InteractableHighlightDynamicMaterial)
        {
            // If the camera already has a blendable set up in the editor (e.g., a MI on a post process volume), swap it to the
            // dynamic instance so runtime color updates are visible. Otherwise, add the dynamic material as a new blendable.
            bool bUpdatedExistingBlendable = false;
            float ExistingBlendWeight = 1.0f;
            FPostProcessSettings& PostProcessSettings = Camera->PostProcessSettings;
            for (FWeightedBlendable& Blendable : PostProcessSettings.WeightedBlendables.Array)
            {
                if (Blendable.Object == InteractableHighlightMaterialInstance || Blendable.Object == InteractableHighlightDynamicMaterial)
                {
                    Blendable.Object = InteractableHighlightDynamicMaterial;
                    ExistingBlendWeight = Blendable.Weight;
                    bUpdatedExistingBlendable = true;
                }
            }

            if (IsLocallyControlled())
            {
                // Attach the dynamic highlight material to the local camera so runtime color changes drive the post-process outline.
                Camera->AddOrUpdateBlendable(InteractableHighlightDynamicMaterial, ExistingBlendWeight);
            }
            else if (!bUpdatedExistingBlendable)
            {
                // Ensure non-local instances still reference the dynamic material if they were configured in the editor.
                PostProcessSettings.WeightedBlendables.Array.Add(FWeightedBlendable(ExistingBlendWeight, InteractableHighlightDynamicMaterial));
            }
        }
    }

    if (InteractableDetectionComponent && IsLocallyControlled())
    {
        InteractableDetectionComponent->OnTargetChanged.AddDynamic(this, &ThisClass::HandleInteractableTargetChanged);
    }

    if (IsLocallyControlled() && CachedPlayerController.IsValid() && InteractableNameWidgetClass)
    {
        InteractableNameWidgetInstance = CreateWidget<UEMRInteractableNameWidget>(CachedPlayerController.Get(), InteractableNameWidgetClass);

        if (InteractableNameWidgetInstance)
        {
            InteractableNameWidgetInstance->AddToViewport();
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
        if (InteractableNameWidgetInstance)
        {
            InteractableNameWidgetInstance->ClearInteractableInfo();
        }
        UpdateInteractableOutlineColor(FLinearColor::Transparent);
        return;
    }

    if (!NewTarget->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
    {
        if (InteractableNameWidgetInstance)
        {
            InteractableNameWidgetInstance->ClearInteractableInfo();
        }
        UpdateInteractableOutlineColor(FLinearColor::Transparent);
        return;
    }

    if (UEMRInteractableComponent* InteractableComponent = NewTarget->FindComponentByClass<UEMRInteractableComponent>())
    {
        InteractableComponent->ApplyHighlight();
        UpdateInteractableOutlineColor(InteractableComponent->GetHighlightColor());
    }
    else
    {
        const FLinearColor HighlightColor = IEMRInteractableInterface::Execute_GetInteractableHighlightColor(NewTarget);
        UpdateInteractableOutlineColor(HighlightColor);
    }

    if (InteractableNameWidgetInstance)
    {
        const FText DisplayName = IEMRInteractableInterface::Execute_GetInteractableDisplayName(NewTarget);
        InteractableNameWidgetInstance->UpdateInteractableInfo(DisplayName);
    }
}


void AEMRPlayerCharacter::UpdateInteractableOutlineColor(const FLinearColor& HighlightColor)
{
    if (InteractableHighlightDynamicMaterial && !InteractableHighlightColorParameterName.IsNone())
    {
        InteractableHighlightDynamicMaterial->SetVectorParameterValue(InteractableHighlightColorParameterName, HighlightColor);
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


