#include "Characters/Player/EMRPlayerCharacter.h"

#include "Characters/Player/EMRPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "GAS/Abilities/EMRGameplayAbility_SelectNightShift.h"
#include "Components/EMRInteractableDetectionComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Shop/EMRItemActor.h"
#include "Shop/EMRItemData.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "TimerManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "CommonInputSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "UI/Frontend/EMRGameUserSettings.h"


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

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->TargetArmLength = 0.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom);
	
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


void AEMRPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();

    CachedPlayerController = GetController<APlayerController>();

    if (InteractableDetectionComponent && IsLocallyControlled())
    {
        InteractableDetectionComponent->OnTargetChanged.AddDynamic(this, &ThisClass::HandleInteractableTargetChanged);
    }

    InitializeFirstPersonCarriedItemMesh();
}


void AEMRPlayerCharacter::PawnClientRestart()
{
    Super::PawnClientRestart();

    CachedAbilitySystemComponent = nullptr;
    CachedPlayerController = GetController<APlayerController>();

    AddGameplayMappingContext();

    InitializeFirstPersonCarriedItemMesh();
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


void AEMRPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, PlayerInfos);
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


FPlayerInfos AEMRPlayerCharacter::GetPlayerInfos() const
{
	return PlayerInfos;
}


void AEMRPlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	CachedAbilitySystemComponent = nullptr;
}

void AEMRPlayerCharacter::SetIsSeated(bool bInIsSeated)
{
	bIsSeated = bInIsSeated;
}


void AEMRPlayerCharacter::UpdatePlayerInfo(const FPlayerInfos& InPlayerInfos)
{
	if (!HasAuthority())
	{
		Server_UpdatePlayerInfo(InPlayerInfos);
		return;
	}

	// On listen server
	PlayerInfos.PlayerName = InPlayerInfos.PlayerName;
	PlayerInfos.PlayerController = InPlayerInfos.PlayerController;
	PlayerInfos.PlayerState = InPlayerInfos.PlayerState;
	PlayerInfos.bIsPlayerReady = InPlayerInfos.bIsPlayerReady;
	
	OnRep_PlayerInfos();
}


void AEMRPlayerCharacter::Server_UpdatePlayerInfo_Implementation(const FPlayerInfos& InPlayerInfos)
{
	UpdatePlayerInfo(InPlayerInfos);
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
