#include "Characters/Player/EMRPlayerCharacter.h"

#include "Characters/Player/EMRPlayerController.h"
#include "Characters/Player/EMRPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Components/EMRInteractableDetectionComponent.h"
#include "Characters/Patient/EMRPatient.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Interfaces/EMRInteractableInterface.h"
#include "Interaction/EMRCarryableComponent.h"
#include "Interaction/EMRItemPlacementComponent.h"
#include "Interaction/EMRHubTabletActor.h"
#include "Interaction/EMRReceptionMachine.h"
#include "Interaction/EMRXRayMachine.h"
#include "Interaction/EMRUltrasoundMachine.h"
#include "Interaction/EMRCTScanMachine.h"
#include "Interaction/EMRIntravenousMedicationStand.h"
#include "Interaction/EMRLabAnalyzerMachine.h"
#include "Interaction/EMRLabAnalyzerTube.h"
#include "Interaction/EMRItemDispenser.h"
#include "Interaction/EMRLabAnalyzerTrash.h"
#include "Interaction/EMROxygenMachine.h"
#include "Interaction/EMROxygenMask.h"
#include "Interfaces/EMRFirstPersonCarryViewInterface.h"
#include "EMRLabAnalyzerLog.h"
#include "GAS/Abilities/EMRGameplayAbility_PerformXRay.h"
#include "GAS/EMRTags.h"
#include "Shop/EMRItemActor.h"
#include "Shop/EMRItemData.h"
#include "Blueprint/UserWidget.h"
#include "Components/ChildActorComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "CommonInputSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "UI/Frontend/EMRGameUserSettings.h"
#include "Components/CapsuleComponent.h"
#include "Framework/EMRNightShiftGameState.h"
#include "Interfaces/EMRGameplayEventInterface.h"
#include "InputCoreTypes.h"
#include "Components/WidgetComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameplayEffectTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ReferenceSkeleton.h"
#include "EngineUtils.h"
#include "LOD/EMRCollisionChannels.h"

namespace
{
    void GatherAttachedActors(AActor* RootActor, TArray<AActor*>& OutActors)
    {
        if (!RootActor)
        {
            return;
        }

        TArray<AActor*> Stack;
        Stack.Add(RootActor);

        while (!Stack.IsEmpty())
        {
            AActor* Current = Stack.Pop(EAllowShrinking::No);
            if (!Current || OutActors.Contains(Current))
            {
                continue;
            }

            OutActors.Add(Current);

            TArray<AActor*> Attached;
            Current->GetAttachedActors(Attached);
            for (AActor* Child : Attached)
            {
                if (Child && !OutActors.Contains(Child))
                {
                    Stack.Add(Child);
                }
            }
        }
    }

    AEMRLabAnalyzerMachine* ResolveLabAnalyzerFromHit(const UPrimitiveComponent* HitComponent)
    {
        return HitComponent ? Cast<AEMRLabAnalyzerMachine>(HitComponent->GetOwner()) : nullptr;
    }

    bool IsLabAnalyzerOperator(const AEMRPlayerCharacter* Player, AEMRLabAnalyzerMachine*& OutMachine)
    {
        OutMachine = nullptr;
        if (!Player)
        {
            return false;
        }

        UWorld* World = Player->GetWorld();
        if (!World)
        {
            return false;
        }

        for (TActorIterator<AEMRLabAnalyzerMachine> It(World); It; ++It)
        {
            if (It->GetCurrentOperator() == Player)
            {
                OutMachine = *It;
                return true;
            }
        }

        return false;
    }
}

static const TCHAR* GetNetModeLabel(ENetMode NetMode)
{
	switch (NetMode)
	{
	case NM_Client:
		return TEXT("Client");
	case NM_ListenServer:
		return TEXT("ListenServer");
	case NM_DedicatedServer:
		return TEXT("DedicatedServer");
	default:
		return TEXT("Standalone");
	}
}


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
	
	WorldWidgetInteraction = CreateDefaultSubobject<UWidgetInteractionComponent>(TEXT("WorldWidgetInteraction"));
	WorldWidgetInteraction->SetupAttachment(GetRootComponent());
	WorldWidgetInteraction->InteractionSource = EWidgetInteractionSource::CenterScreen;
	WorldWidgetInteraction->TraceChannel = WorldWidgetInteractionTraceChannel;
	WorldWidgetInteraction->InteractionDistance = WorldWidgetInteractionDistance;
	WorldWidgetInteraction->bEnableHitTesting = true;
	WorldWidgetInteraction->bShowDebug = false;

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

	FirstPersonCarriedItemWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("FirstPersonCarriedItemWidget"));
	if (FirstPersonCarriedItemWidget)
	{
		FirstPersonCarriedItemWidget->SetupAttachment(FirstPersonCarriedItemMesh);
		FirstPersonCarriedItemWidget->SetWidgetSpace(EWidgetSpace::World);
		FirstPersonCarriedItemWidget->SetDrawAtDesiredSize(true);
		FirstPersonCarriedItemWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FirstPersonCarriedItemWidget->SetGenerateOverlapEvents(false);
		FirstPersonCarriedItemWidget->SetHiddenInGame(true);
		FirstPersonCarriedItemWidget->SetOnlyOwnerSee(true);
		FirstPersonCarriedItemWidget->SetCastShadow(false);
		FirstPersonCarriedItemWidget->bCastDynamicShadow = false;
		FirstPersonCarriedItemWidget->SetWindowFocusable(false);
	}

	FirstPersonWatchProxyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonWatchProxyMesh"));
	if (FirstPersonWatchProxyMesh)
	{
		FirstPersonWatchProxyMesh->SetupAttachment(Camera);
		FirstPersonWatchProxyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FirstPersonWatchProxyMesh->SetGenerateOverlapEvents(false);
		FirstPersonWatchProxyMesh->SetHiddenInGame(true);
		FirstPersonWatchProxyMesh->SetOnlyOwnerSee(true);
		FirstPersonWatchProxyMesh->SetCastShadow(false);
		FirstPersonWatchProxyMesh->bCastDynamicShadow = false;
	}

	FirstPersonWatchMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FirstPersonWatchMesh"));
	if (FirstPersonWatchMesh)
	{
		FirstPersonWatchMesh->SetupAttachment(FirstPersonWatchProxyMesh);
		FirstPersonWatchMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FirstPersonWatchMesh->SetGenerateOverlapEvents(false);
		FirstPersonWatchMesh->SetHiddenInGame(true);
		FirstPersonWatchMesh->SetOnlyOwnerSee(true);
		FirstPersonWatchMesh->SetCastShadow(false);
		FirstPersonWatchMesh->bCastDynamicShadow = false;
	}

	FirstPersonWatchWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("FirstPersonWatchWidget"));
	if (FirstPersonWatchWidget)
	{
		FirstPersonWatchWidget->SetupAttachment(FirstPersonWatchProxyMesh);
		FirstPersonWatchWidget->SetWidgetSpace(EWidgetSpace::World);
		FirstPersonWatchWidget->SetDrawAtDesiredSize(true);
		FirstPersonWatchWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FirstPersonWatchWidget->SetGenerateOverlapEvents(false);
		FirstPersonWatchWidget->SetHiddenInGame(true);
		FirstPersonWatchWidget->SetOnlyOwnerSee(true);
		FirstPersonWatchWidget->SetCastShadow(false);
		FirstPersonWatchWidget->bCastDynamicShadow = false;
		FirstPersonWatchWidget->SetWindowFocusable(false);
	}

	ThirdPersonWatchMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThirdPersonWatchMesh"));
	if (ThirdPersonWatchMesh)
	{
		ThirdPersonWatchMesh->SetupAttachment(GetRootComponent());
		ThirdPersonWatchMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ThirdPersonWatchMesh->SetGenerateOverlapEvents(false);
	}


	ItemPlacementComponent = CreateDefaultSubobject<UEMRItemPlacementComponent>(TEXT("ItemPlacementComponent"));

	PlacementPreviewMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlacementPreviewMesh"));
	if (PlacementPreviewMesh)
	{
		PlacementPreviewMesh->SetupAttachment(GetRootComponent());
		PlacementPreviewMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PlacementPreviewMesh->SetGenerateOverlapEvents(false);
		PlacementPreviewMesh->SetHiddenInGame(true);
		PlacementPreviewMesh->SetOnlyOwnerSee(true);
		PlacementPreviewMesh->SetCastShadow(false);
		PlacementPreviewMesh->bCastDynamicShadow = false;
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

	if (bPlacementPreviewActive && IsLocallyControlled())
	{
		UpdatePlacementPreview();
	}

#if !(UE_BUILD_SHIPPING)
    if (IsLocallyControlled())
    {
        AActor* CarriedActor = FindCarriedActor();
        AEMROxygenMask* OxygenMask = Cast<AEMROxygenMask>(CarriedActor);
        if (OxygenMask && OxygenMask->IsMaskCarried())
        {
            if (AEMROxygenMachine* OxygenMachine = OxygenMask->OwningMachine)
            {
                FVector ViewLocation = Camera ? Camera->GetComponentLocation() : GetPawnViewLocation();
                FRotator ViewRotation = Camera ? Camera->GetComponentRotation() : GetViewRotation();
                if (APlayerController* PlayerController = CachedPlayerController.Get())
                {
                    PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
                }

                const FVector ViewDirection = ViewRotation.Vector();
                FHitResult UsableTargetHit;
                if (FindBestUsableTargetHit(ViewLocation, ViewDirection, CarriedActor, UsableTargetHit))
                {
                    if (const AEMRPatient* Patient = Cast<AEMRPatient>(UsableTargetHit.GetActor()))
                    {
                        OxygenMachine->DebugDrawMaskTargetsForPatient(Patient);
                    }
                }
            }
        }

    }
#endif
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
	InitializeFirstPersonWatchProxy();
	InitializeThirdPersonWatchMesh();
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
	InitializeFirstPersonWatchProxy();
	InitializeThirdPersonWatchMesh();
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

    if (ToggleGameMenuInputAction)
    {
        EnhancedInputComponent->BindAction(ToggleGameMenuInputAction, ETriggerEvent::Started, this, &ThisClass::HandleToggleGameMenuInput);
    }

    if (XRayMoveLeftInputAction)
    {
        EnhancedInputComponent->BindAction(XRayMoveLeftInputAction, ETriggerEvent::Started, this, &ThisClass::HandleXRayMoveLeftStarted);
        EnhancedInputComponent->BindAction(XRayMoveLeftInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleXRayMoveLeftCompleted);
    }

    if (XRayMoveRightInputAction)
    {
        EnhancedInputComponent->BindAction(XRayMoveRightInputAction, ETriggerEvent::Started, this, &ThisClass::HandleXRayMoveRightStarted);
        EnhancedInputComponent->BindAction(XRayMoveRightInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleXRayMoveRightCompleted);
    }

    if (XRayMoveForwardInputAction)
    {
        EnhancedInputComponent->BindAction(XRayMoveForwardInputAction, ETriggerEvent::Started, this, &ThisClass::HandleXRayMoveForwardStarted);
        EnhancedInputComponent->BindAction(XRayMoveForwardInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleXRayMoveForwardCompleted);
    }

    if (XRayMoveBackwardInputAction)
    {
        EnhancedInputComponent->BindAction(XRayMoveBackwardInputAction, ETriggerEvent::Started, this, &ThisClass::HandleXRayMoveBackwardStarted);
        EnhancedInputComponent->BindAction(XRayMoveBackwardInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleXRayMoveBackwardCompleted);
    }

    if (UltrasoundMoveLeftInputAction)
    {
        EnhancedInputComponent->BindAction(UltrasoundMoveLeftInputAction, ETriggerEvent::Started, this, &ThisClass::HandleUltrasoundMoveLeftStarted);
        EnhancedInputComponent->BindAction(UltrasoundMoveLeftInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleUltrasoundMoveLeftCompleted);
    }

    if (UltrasoundMoveRightInputAction)
    {
        EnhancedInputComponent->BindAction(UltrasoundMoveRightInputAction, ETriggerEvent::Started, this, &ThisClass::HandleUltrasoundMoveRightStarted);
        EnhancedInputComponent->BindAction(UltrasoundMoveRightInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleUltrasoundMoveRightCompleted);
    }

    if (UltrasoundMoveForwardInputAction)
    {
        EnhancedInputComponent->BindAction(UltrasoundMoveForwardInputAction, ETriggerEvent::Started, this, &ThisClass::HandleUltrasoundMoveForwardStarted);
        EnhancedInputComponent->BindAction(UltrasoundMoveForwardInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleUltrasoundMoveForwardCompleted);
    }

    if (UltrasoundMoveBackwardInputAction)
    {
        EnhancedInputComponent->BindAction(UltrasoundMoveBackwardInputAction, ETriggerEvent::Started, this, &ThisClass::HandleUltrasoundMoveBackwardStarted);
        EnhancedInputComponent->BindAction(UltrasoundMoveBackwardInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleUltrasoundMoveBackwardCompleted);
    }

    if (UltrasoundSliderAdjustInputAction)
    {
        EnhancedInputComponent->BindAction(UltrasoundSliderAdjustInputAction, ETriggerEvent::Triggered, this, &ThisClass::HandleUltrasoundAdjustInputTriggered);
        EnhancedInputComponent->BindAction(UltrasoundSliderAdjustInputAction, ETriggerEvent::Completed, this, &ThisClass::HandleUltrasoundAdjustInputCompleted);
    }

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


bool AEMRPlayerCharacter::TryHandleHoveredWidgetInteract(UWidgetComponent* TargetWidget)
{
	if (!IsLocallyControlled() || !TargetWidget || !WorldWidgetInteraction)
	{
		return false;
	}

	if (WorldWidgetInteraction->GetHoveredWidgetComponent() != TargetWidget)
	{
		return false;
	}

	WorldWidgetInteraction->PressPointerKey(EKeys::LeftMouseButton);
	WorldWidgetInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
	return true;
}

void AEMRPlayerCharacter::HandleToggleWatchAbility()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	ToggleWatchView();
}


void AEMRPlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	CachedAbilitySystemComponent = nullptr;
	InitializeThirdPersonWatchMesh();
	BindToHubTabletState();
}

void AEMRPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(AEMRPlayerCharacter, bIsSeated);
    DOREPLIFETIME(AEMRPlayerCharacter, SeatedAnimationTag);
    DOREPLIFETIME_CONDITION(AEMRPlayerCharacter, LookTargetLocation, COND_SkipOwner);
}

void AEMRPlayerCharacter::SetIsSeated(bool bInIsSeated)
{
    if (bIsSeated == bInIsSeated)
    {
        return;
    }

    bIsSeated = bInIsSeated;
    UE_LOG(LogTemp, Log, TEXT("[ReceptionSeat] %s SetIsSeated=%d (Local=%d)"),
        *GetName(), bIsSeated ? 1 : 0, IsLocallyControlled() ? 1 : 0);
    RefreshSeatedRenderState();
    HandleSeatedCameraStateChanged();
    UpdateTickState();

    if (bIsSeated && IsLocallyControlled())
    {
        UpdateLookTargetLocation(true);
    }
    else if (!bIsSeated && bSeatedRotateBodyWithCamera)
    {
        SetSeatedRotateBodyWithCamera(false);
    }

    if (!bIsSeated)
    {
        SeatedAnimationTag = FGameplayTag();
    }
}

void AEMRPlayerCharacter::ServerSetIsSeated_Implementation(bool bInIsSeated)    
{
    SetIsSeated(bInIsSeated);
}

void AEMRPlayerCharacter::SetSeatedAnimationTag_Implementation(const FGameplayTag& InTag)
{
    SeatedAnimationTag = InTag;
}

FGameplayTag AEMRPlayerCharacter::GetSeatedAnimationTag_Implementation() const
{
    return SeatedAnimationTag;
}

USkeletalMeshComponent* AEMRPlayerCharacter::GetPlayerMeshComponentForSeating() const
{
    return ResolvePlayerMeshComponent();
}


void AEMRPlayerCharacter::SetSeatedRotateBodyWithCamera(bool bEnable)
{
    if (bSeatedRotateBodyWithCamera == bEnable)
    {
        return;
    }

    bSeatedRotateBodyWithCamera = bEnable;
    UE_LOG(LogTemp, Log, TEXT("[ReceptionSeat] %s SetSeatedRotateBodyWithCamera=%d (bUseControllerRotationYaw=%d)"),
        *GetName(), bSeatedRotateBodyWithCamera ? 1 : 0, bUseControllerRotationYaw ? 1 : 0);

    if (bSeatedRotateBodyWithCamera)
    {
        if (!bHasSavedSeatedRotation)
        {
            bSavedUseControllerRotationYaw = bUseControllerRotationYaw;
            bHasSavedSeatedRotation = true;
        }

        bUseControllerRotationYaw = true;
    }
    else
    {
        if (bHasSavedSeatedRotation)
        {
            bUseControllerRotationYaw = bSavedUseControllerRotationYaw;
            bHasSavedSeatedRotation = false;
        }
    }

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
    RefreshSeatedRenderState();
    HandleSeatedCameraStateChanged();
}

void AEMRPlayerCharacter::RefreshSeatedRenderState()
{
    TArray<AActor*> ActorHierarchy;
    GatherAttachedActors(this, ActorHierarchy);
    for (AActor* HierarchyActor : ActorHierarchy)
    {
        if (!HierarchyActor)
        {
            continue;
        }

        TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(HierarchyActor);
        for (UPrimitiveComponent* Component : PrimitiveComponents)
        {
            if (!Component)
            {
                continue;
            }

            if (USkinnedMeshComponent* Skinned = Cast<USkinnedMeshComponent>(Component))
            {
                Skinned->InvalidateCachedBounds();
            }

            Component->UpdateBounds();
            Component->MarkRenderTransformDirty();
            Component->MarkRenderDynamicDataDirty();
        }
    }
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
    const bool bShouldTick = bCameraTransitionActive || (bIsSeated && IsLocallyControlled()) || (bPlacementPreviewActive && IsLocallyControlled());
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

void AEMRPlayerCharacter::HandleToggleGameMenuInput(const FInputActionValue& InputActionValue)
{
    if (!IsLocallyControlled())
    {
        return;
    }

    if (AEMRPlayerController* EMRPlayerController = Cast<AEMRPlayerController>(GetController()))
    {
        EMRPlayerController->ToggleGameplayMenu();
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
        UE_LOG(LogTemp, Warning, TEXT("[PlayerCharacter] Confirm input pressed (%s) ultrasound=%d"),
            *GetName(),
            bUltrasoundExamActive ? 1 : 0);
        if (!IsLocallyControlled())
        {
            return;
        }

        const bool bHasCarriedItem = FindCarriedActor() != nullptr;
        FVector ViewLocation = Camera ? Camera->GetComponentLocation() : GetPawnViewLocation();
        FRotator ViewRotation = Camera ? Camera->GetComponentRotation() : GetViewRotation();
        if (APlayerController* PlayerController = CachedPlayerController.Get())
        {
            PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
        }
        const FVector ViewDirection = ViewRotation.Vector();

        if (bHasCarriedItem)
        {
            FHitResult WidgetHit;
            if (HasWorldWidgetUnderCrosshair(WidgetHit))
            {
                return;
            }

            Server_HandleConfirmInteraction(ViewLocation, ViewDirection);
            return;
        }

        FHitResult ItemHit;
        if (FindBestItemHit(ViewLocation, ViewDirection, ItemHit))
        {
            Server_HandleConfirmInteraction(ViewLocation, ViewDirection);
            return;
        }

        if (ActiveUltrasoundMachine.IsValid())
        {
            if (TryHandleUltrasoundSliderSelect(EAbilityInputID::Confirm))
            {
                return;
            }

            TryHandleWorldWidgetClick(EAbilityInputID::Confirm);
            return;
        }

        if (ActiveCTScanMachine.IsValid())
        {
            if (TryHandleCTScanButtonSelect(EAbilityInputID::Confirm))
            {
                return;
            }

            TryHandleWorldWidgetClick(EAbilityInputID::Confirm);
            return;
        }

        if (ActiveIVStand.IsValid())
        {
            if (TryHandleIVStandConfirm(EAbilityInputID::Confirm))
            {
                return;
            }

            return;
        }

        if (TryHandleItemDispenserButtonSelect(EAbilityInputID::Confirm))
        {
            return;
        }

        if (TryHandleLabAnalyzerButtonSelect(EAbilityInputID::Confirm))
        {
            return;
        }

        TryHandleWorldWidgetClick(EAbilityInputID::Confirm);
        return;
    }

    if (TryHandleXRayCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleUltrasoundCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleCTScanCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleIVStandCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleOxygenMaskCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleOxygenMachineCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleLabAnalyzerCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleReceptionCancelInput(AbilityInputID))
    {
        return;
    }

    if (TryHandleWorldWidgetClick(AbilityInputID))
    {
        UE_LOG(LogTemp, Log, TEXT("[PlayerCharacter] Confirm consumed by world widget click player=%s"),
            *GetNameSafe(this));
        return;
    }

    ASC->AbilityLocalInputPressed(static_cast<int32>(AbilityInputID));      
}

bool AEMRPlayerCharacter::TryHandleReceptionCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel || !bIsSeated)
    {
        return false;
    }

    AEMRReceptionMachine* ReceptionMachine = FindSeatedReceptionMachine();
    if (!ReceptionMachine)
    {
        return false;
    }

    APlayerController* PlayerController = CachedPlayerController.Get();
    if (!PlayerController)
    {
        PlayerController = Cast<APlayerController>(GetController());
    }

    if (!PlayerController)
    {
        return false;
    }

    if (!HasAuthority())
    {
        Server_RequestReceptionUnseat(ReceptionMachine);
        return true;
    }

    if (!ReceptionMachine->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
    {
        return false;
    }

    FGameplayEventData EventData = IEMRInteractableInterface::Execute_GetInteractionEventData(ReceptionMachine, this);
    if (!EventData.OptionalObject)
    {
        EventData.OptionalObject = ReceptionMachine;
    }

    if (IEMRGameplayEventInterface* GameplayEventInterface = Cast<IEMRGameplayEventInterface>(PlayerController))
    {
        return GameplayEventInterface->SendGameplayEvent(EventData.EventTag, EventData);
    }

    return false;
}

bool AEMRPlayerCharacter::TryHandleXRayCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel)
    {
        return false;
    }

    if (!ActiveXRayMachine.IsValid())
    {
        return false;
    }

    UE_LOG(LogTemp, Log, TEXT("[XRayInput] Cancel pressed by %s"), *GetNameSafe(this));
    UE_LOG(LogTemp, Log, TEXT("[XRayFlow] Cancel input local player=%s machine=%s"),
        *GetNameSafe(this), *GetNameSafe(ActiveXRayMachine.Get()));
    ResetXRayMoveInput();
    Server_RequestXRayExit(ActiveXRayMachine.Get());
    return true;
}

bool AEMRPlayerCharacter::TryHandleUltrasoundCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel)
    {
        return false;
    }

    if (!ActiveUltrasoundMachine.IsValid())
    {
        return false;
    }

    ResetUltrasoundMoveInput();
    ResetUltrasoundAdjustInput();
    Server_RequestUltrasoundExit(ActiveUltrasoundMachine.Get());
    return true;
}

bool AEMRPlayerCharacter::TryHandleCTScanCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel)
    {
        return false;
    }

    if (!ActiveCTScanMachine.IsValid())
    {
        return false;
    }

    UE_LOG(LogTemp, Log, TEXT("[CTScanInput] Cancel pressed by %s"), *GetNameSafe(this));
    Server_RequestCTScanExit(ActiveCTScanMachine.Get());
    return true;
}

bool AEMRPlayerCharacter::TryHandleIVStandCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel)
    {
        return false;
    }

    if (!ActiveIVStand.IsValid())
    {
        return false;
    }

    Server_RequestIVStandExit(ActiveIVStand.Get());
    return true;
}

bool AEMRPlayerCharacter::TryHandleOxygenMachineCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel)
    {
        return false;
    }

    if (!ActiveOxygenMachine.IsValid())
    {
        return false;
    }

    Server_RequestOxygenMachineExit(ActiveOxygenMachine.Get());
    return true;
}

bool AEMRPlayerCharacter::TryHandleLabAnalyzerCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel)
    {
        return false;
    }

    if (!ActiveLabAnalyzerMachine.IsValid())
    {
        return false;
    }

    EMR_LAB_LOG(Log, "Player cancel lab exam player=%s", *GetNameSafe(this));
    Server_RequestLabAnalyzerExit(ActiveLabAnalyzerMachine.Get());
    return true;
}

void AEMRPlayerCharacter::Server_RequestReceptionUnseat_Implementation(AEMRReceptionMachine* ReceptionMachine)
{
    if (!HasAuthority() || !ReceptionMachine)
    {
        return;
    }

    if (ReceptionMachine->GetSeatedPlayer() != this)
    {
        return;
    }

    ReceptionMachine->UnseatPlayer(this);
}

void AEMRPlayerCharacter::Server_SetXRayMoveInput_Implementation(AEMRXRayMachine* Machine, float InputX, float InputY)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    Machine->SetMoveInput(this, InputX, InputY);
}

void AEMRPlayerCharacter::Server_SetUltrasoundMoveInput_Implementation(AEMRUltrasoundMachine* Machine, float InputX, float InputY)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    Machine->SetMoveInput(this, InputX, InputY);
}

void AEMRPlayerCharacter::Server_SetUltrasoundActiveSlider_Implementation(AEMRUltrasoundMachine* Machine, int32 SliderIndex)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    Machine->SetActiveSlider(this, SliderIndex);
}

void AEMRPlayerCharacter::Server_SetUltrasoundSliderAdjust_Implementation(AEMRUltrasoundMachine* Machine, float InputValue)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    Machine->SetSliderAdjustInput(this, InputValue);
}

void AEMRPlayerCharacter::Server_RequestXRayExit_Implementation(AEMRXRayMachine* Machine)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[XRayInput] Server_RequestXRayExit: %s -> %s"), *GetNameSafe(this), *GetNameSafe(Machine));
    UE_LOG(LogTemp, Log, TEXT("[XRayFlow] Server_RequestXRayExit operator=%s machine=%s"),
        *GetNameSafe(this), *GetNameSafe(Machine));
    Machine->StopExam(this, true);
}

void AEMRPlayerCharacter::Server_RequestUltrasoundExit_Implementation(AEMRUltrasoundMachine* Machine)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    Machine->StopExam(this, true);
}

void AEMRPlayerCharacter::Server_RequestCTScanExit_Implementation(AEMRCTScanMachine* Machine)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    Machine->StopExam(this, true);
}

void AEMRPlayerCharacter::Server_RequestIVStandExit_Implementation(AEMRIntravenousMedicationStand* Stand)
{
    if (!HasAuthority() || !Stand)
    {
        return;
    }

    if (Stand->GetCurrentOperator() != this)
    {
        return;
    }

    Stand->StopTreatment(this, true);
}

void AEMRPlayerCharacter::Server_RequestOxygenMachineExit_Implementation(AEMROxygenMachine* Machine)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    if (Machine->GetCurrentMover() != this)
    {
        return;
    }

    Machine->StopMove(this);
}

void AEMRPlayerCharacter::Server_RequestOxygenMaskReturn_Implementation(AEMROxygenMask* Mask)
{
    if (!HasAuthority() || !Mask)
    {
        return;
    }

    if (Mask->IsMaskAttached())
    {
        return;
    }

    if (!Mask->IsCarriedBy(this))
    {
        return;
    }

    Mask->ReturnToMachine();
}

void AEMRPlayerCharacter::Server_HandleCTScanButtonPressed_Implementation(AEMRCTScanMachine* Machine, int32 ButtonIndex)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    if (ButtonIndex == 0)
    {
        Machine->HandleStartButtonPressed(this);
        return;
    }

    if (ButtonIndex == 1)
    {
        Machine->HandleValidateButtonPressed(this);
    }
}

void AEMRPlayerCharacter::Server_HandleIVStandConfirm_Implementation(AEMRIntravenousMedicationStand* Stand)
{
    if (!HasAuthority() || !Stand)
    {
        return;
    }

    if (Stand->GetCurrentOperator() != this)
    {
        return;
    }

    Stand->HandleConfirmPressed(this);
}

void AEMRPlayerCharacter::Server_RequestLabAnalyzerExit_Implementation(AEMRLabAnalyzerMachine* Machine)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    EMR_LAB_LOG(Log, "Server_RequestLabAnalyzerExit player=%s machine=%s", *GetNameSafe(this), *GetNameSafe(Machine));
    Machine->StopExam(this, true);
}

void AEMRPlayerCharacter::Server_HandleLabAnalyzerStartPressed_Implementation(AEMRLabAnalyzerMachine* Machine)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    EMR_LAB_LOG(Log, "Server_StartPressed player=%s machine=%s", *GetNameSafe(this), *GetNameSafe(Machine));
    Machine->HandleStartButtonPressed(this);
}

void AEMRPlayerCharacter::Server_HandleLabAnalyzerLidPressed_Implementation(AEMRLabAnalyzerMachine* Machine)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    EMR_LAB_LOG(Log, "Server_LidPressed player=%s machine=%s", *GetNameSafe(this), *GetNameSafe(Machine));
    Machine->HandleLidTogglePressed(this);
}

void AEMRPlayerCharacter::Server_HandleLabAnalyzerTestButtonPressed_Implementation(AEMRLabAnalyzerMachine* Machine, FGameplayTag TestTag)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    EMR_LAB_LOG(Log, "Server_TestButtonPressed player=%s machine=%s tag=%s", *GetNameSafe(this), *GetNameSafe(Machine), *TestTag.ToString());
    Machine->HandleTestButtonPressed(this, TestTag);
}

void AEMRPlayerCharacter::Server_HandleItemDispenserButtonPressed_Implementation(AEMRItemDispenser* Dispenser, EEMRItemDispenserButtonType ButtonType, int32 Digit)
{
    if (!HasAuthority() || !Dispenser)
    {
        return;
    }

    switch (ButtonType)
    {
    case EEMRItemDispenserButtonType::Digit:
        UE_LOG(LogTemp, Warning, TEXT("[ItemDispenser] Server button press Digit=%d player=%s dispenser=%s"),
            Digit, *GetNameSafe(this), *GetNameSafe(Dispenser));
        Dispenser->HandleDigitPressed(Digit, this);
        break;
    case EEMRItemDispenserButtonType::Confirm:
        UE_LOG(LogTemp, Warning, TEXT("[ItemDispenser] Server button press Confirm player=%s dispenser=%s"),
            *GetNameSafe(this), *GetNameSafe(Dispenser));
        Dispenser->HandleConfirmPressed(this);
        break;
    case EEMRItemDispenserButtonType::Reset:
        UE_LOG(LogTemp, Warning, TEXT("[ItemDispenser] Server button press Reset player=%s dispenser=%s"),
            *GetNameSafe(this), *GetNameSafe(Dispenser));
        Dispenser->HandleResetPressed(this);
        break;
    case EEMRItemDispenserButtonType::Increase:
        UE_LOG(LogTemp, Warning, TEXT("[ItemDispenser] Server button press Increase player=%s dispenser=%s"),
            *GetNameSafe(this), *GetNameSafe(Dispenser));
        Dispenser->HandleIncreasePressed();
        break;
    case EEMRItemDispenserButtonType::Decrease:
        UE_LOG(LogTemp, Warning, TEXT("[ItemDispenser] Server button press Decrease player=%s dispenser=%s"),
            *GetNameSafe(this), *GetNameSafe(Dispenser));
        Dispenser->HandleDecreasePressed();
        break;
    default:
        break;
    }
}

void AEMRPlayerCharacter::Server_HandleConfirmInteraction_Implementation(const FVector_NetQuantize& ViewLocation, const FVector_NetQuantizeNormal& ViewDirection)
{
    if (!HasAuthority())
    {
        return;
    }

    const FVector SafeViewDirection = ViewDirection.GetSafeNormal();
    if (SafeViewDirection.IsNearlyZero())
    {
        return;
    }

    APlayerController* PlayerController = Cast<APlayerController>(GetController());
    IEMRGameplayEventInterface* GameplayEventInterface = Cast<IEMRGameplayEventInterface>(PlayerController);
    if (!GameplayEventInterface)
    {
        return;
    }

    AActor* CarriedActor = FindCarriedActor();
    if (CarriedActor)
    {
        UEMRCarryableComponent* Carryable = CarriedActor->FindComponentByClass<UEMRCarryableComponent>();
        if (!Carryable || !Carryable->IsCarried())
        {
            return;
        }

        FHitResult TargetHit;
        if (FindBestUsableTargetHit(ViewLocation, SafeViewDirection, CarriedActor, TargetHit))
        {
            if (AEMRLabAnalyzerTube* LabTube = Cast<AEMRLabAnalyzerTube>(CarriedActor))
            {
                if (Cast<AEMRLabAnalyzerTrash>(TargetHit.GetActor()))
                {
                    AEMRLabAnalyzerMachine* OperatorMachine = nullptr;
                    const bool bIsOperator = IsLabAnalyzerOperator(this, OperatorMachine);
                    if (!bIsOperator || !LabTube->CanBeTrashed())
                    {
                        return;
                    }
                }
            }

            FGameplayEventData UseEvent;
            if (Carryable->BuildUseObjectEventData(this, UseEvent, TargetHit.GetActor()))
            {
                if (TargetHit.bBlockingHit)
                {
                    UseEvent.TargetData = FGameplayAbilityTargetDataHandle(new FGameplayAbilityTargetData_SingleTargetHit(TargetHit));
                }
                GameplayEventInterface->SendGameplayEvent(UseEvent.EventTag, UseEvent);
            }

            return;
        }

        FEMRItemPlacementResult PlacementResult;
        bool bHasPlacementHit = false;
        if (AEMRItemActor* CarriedItem = Cast<AEMRItemActor>(CarriedActor))
        {
            if (ItemPlacementComponent)
            {
                const bool bQuerySucceeded = ItemPlacementComponent->QueryPlacement(*this, *CarriedItem, ViewLocation, SafeViewDirection, PlacementResult);
                if (bQuerySucceeded && PlacementResult.bHasHit)
                {
                    bHasPlacementHit = true;
                }
            }
        }

        if (AEMRLabAnalyzerTube* LabTube = Cast<AEMRLabAnalyzerTube>(CarriedActor))
        {
            if (bHasPlacementHit)
            {
                if (AEMRLabAnalyzerTrash* Trash = Cast<AEMRLabAnalyzerTrash>(PlacementResult.SurfaceHit.GetActor()))
                {
                    AEMRLabAnalyzerMachine* OperatorMachine = nullptr;
                    const bool bIsOperator = IsLabAnalyzerOperator(this, OperatorMachine);
                    if (!bIsOperator || !LabTube->CanBeTrashed())
                    {
                        return;
                    }

                    FGameplayEventData UseEvent;
                    if (Carryable->BuildUseObjectEventData(this, UseEvent, Trash))
                    {
                        UseEvent.TargetData = FGameplayAbilityTargetDataHandle(new FGameplayAbilityTargetData_SingleTargetHit(PlacementResult.SurfaceHit));
                        GameplayEventInterface->SendGameplayEvent(UseEvent.EventTag, UseEvent);
                    }

                    return;
                }
            }
        }

        FGameplayEventData PlaceEvent;
        if (Carryable->BuildPlaceObjectEventData(this, PlaceEvent))
        {
            if (bHasPlacementHit)
            {
                PlaceEvent.TargetData = FGameplayAbilityTargetDataHandle(new FGameplayAbilityTargetData_SingleTargetHit(PlacementResult.SurfaceHit));
            }

            GameplayEventInterface->SendGameplayEvent(PlaceEvent.EventTag, PlaceEvent);
        }

        return;
    }

    FHitResult ItemHit;
    if (!FindBestItemHit(ViewLocation, SafeViewDirection, ItemHit))
    {
        return;
    }

    AActor* ItemActor = ItemHit.GetActor();
    if (!ItemActor || !ItemActor->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
    {
        return;
    }

    if (!IEMRInteractableInterface::Execute_IsInteractableEnabled(ItemActor))
    {
        return;
    }

    FGameplayEventData InteractionData = IEMRInteractableInterface::Execute_GetInteractionEventData(ItemActor, this);
    if (ItemHit.bBlockingHit)
    {
        InteractionData.TargetData = FGameplayAbilityTargetDataHandle(new FGameplayAbilityTargetData_SingleTargetHit(ItemHit));
    }

    if (!InteractionData.OptionalObject)
    {
        InteractionData.OptionalObject = ItemActor;
    }

    GameplayEventInterface->SendGameplayEvent(InteractionData.EventTag, InteractionData);
}

void AEMRPlayerCharacter::Server_NotifyUltrasoundCompletionCueFinished_Implementation(AEMRUltrasoundMachine* Machine, bool bCanceled)
{
    if (!HasAuthority() || !Machine)
    {
        return;
    }

    Machine->HandleCompletionCueFinished(this, bCanceled);
}


void AEMRPlayerCharacter::SetUltrasoundHandTarget(const FVector& WorldLocation, const FRotator& WorldRotation)
{
    bUltrasoundExamActive = true;
    UltrasoundHandTargetLocation = WorldLocation;
    UltrasoundHandTargetRotation = WorldRotation;

    USkeletalMeshComponent* PlayerMesh = GetPlayerMeshComponentForSeating();
    if (!PlayerMesh)
    {
        PlayerMesh = GetMesh();
    }

    if (PlayerMesh)
    {
        const FTransform MeshTransform = PlayerMesh->GetComponentTransform();
        UltrasoundHandTargetLocationCS = MeshTransform.InverseTransformPosition(WorldLocation);
        UltrasoundHandTargetRotationCS = MeshTransform.InverseTransformRotation(WorldRotation.Quaternion()).Rotator();

        bool bSetElbowTarget = false;
        if (UltrasoundElbowTargetSocketName != NAME_None
            && PlayerMesh->DoesSocketExist(UltrasoundElbowTargetSocketName))
        {
            const FTransform ElbowSocketCS =
                PlayerMesh->GetSocketTransform(UltrasoundElbowTargetSocketName, RTS_Component);
            UltrasoundElbowTargetLocationCS = ElbowSocketCS.GetLocation();
            bSetElbowTarget = true;
        }
        if (!bSetElbowTarget)
        {
            UltrasoundElbowTargetLocationCS = FVector::ZeroVector;
        }
    }
    else
    {
        UltrasoundHandTargetLocationCS = WorldLocation;
        UltrasoundHandTargetRotationCS = WorldRotation;
        UltrasoundElbowTargetLocationCS = FVector::ZeroVector;
    }
}

void AEMRPlayerCharacter::ClearUltrasoundHandTarget()
{
    bUltrasoundExamActive = false;
    UltrasoundHandTargetLocation = FVector::ZeroVector;
    UltrasoundHandTargetRotation = FRotator::ZeroRotator;
    UltrasoundHandTargetLocationCS = FVector::ZeroVector;
    UltrasoundHandTargetRotationCS = FRotator::ZeroRotator;
    UltrasoundElbowTargetLocationCS = FVector::ZeroVector;
}

void AEMRPlayerCharacter::Client_BeginXRayExam_Implementation(AEMRXRayMachine* Machine, UInputMappingContext* ExamIMC)
{
    ActiveXRayMachine = Machine;
    ActiveXRayInputMappingContext = ExamIMC;

    ResetXRayMoveInput();

    UE_LOG(LogTemp, Log, TEXT("[XRayInput] Client_BeginXRayExam: machine=%s, imc=%s"),
        *GetNameSafe(Machine), *GetNameSafe(ExamIMC));
    UE_LOG(LogTemp, Log, TEXT("[XRayFlow] Client_BeginXRayExam player=%s machine=%s"),
        *GetNameSafe(this), *GetNameSafe(Machine));

    if (!IsLocallyControlled())
    {
        return;
    }

    APlayerController* PlayerController = CachedPlayerController.Get();
    if (!PlayerController)
    {
        PlayerController = Cast<APlayerController>(GetController());
    }

    if (!PlayerController)
    {
        return;
    }

    {
        FInputModeGameOnly InputMode;
        PlayerController->SetInputMode(InputMode);
        PlayerController->bShowMouseCursor = false;
    }

    if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (GameplayInputMappingContext)
            {
                InputSubsystem->RemoveMappingContext(GameplayInputMappingContext);
            }

            if (ExamIMC)
            {
                constexpr int32 XRayMappingPriority = 1;
                InputSubsystem->AddMappingContext(ExamIMC, XRayMappingPriority);
            }
            else if (GameplayInputMappingContext)
            {
                InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
            }
        }
    }
}

void AEMRPlayerCharacter::Client_EndXRayExam_Implementation(AEMRXRayMachine* Machine)
{
    ResetXRayMoveInput();

    UE_LOG(LogTemp, Log, TEXT("[XRayInput] Client_EndXRayExam: machine=%s"), *GetNameSafe(Machine));
    UE_LOG(LogTemp, Log, TEXT("[XRayFlow] Client_EndXRayExam player=%s machine=%s"),
        *GetNameSafe(this), *GetNameSafe(Machine));

    if (IsLocallyControlled())
    {
        APlayerController* PlayerController = CachedPlayerController.Get();
        if (!PlayerController)
        {
            PlayerController = Cast<APlayerController>(GetController());
        }

        if (PlayerController)
        {
            FInputModeGameOnly InputMode;
            PlayerController->SetInputMode(InputMode);
            PlayerController->bShowMouseCursor = false;

            if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
            {
                if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
                {
                    if (ActiveXRayInputMappingContext)
                    {
                        InputSubsystem->RemoveMappingContext(ActiveXRayInputMappingContext);
                    }

                    if (GameplayInputMappingContext)
                    {
                        InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
                    }
                }
            }
        }
    }

    ActiveXRayMachine.Reset();
    ActiveXRayInputMappingContext = nullptr;
}

void AEMRPlayerCharacter::Client_BeginUltrasoundExam_Implementation(AEMRUltrasoundMachine* Machine, UInputMappingContext* ExamIMC)
{
    ActiveUltrasoundMachine = Machine;
    ActiveUltrasoundInputMappingContext = ExamIMC;

    ResetUltrasoundMoveInput();
    ResetUltrasoundAdjustInput();

    if (!IsLocallyControlled())
    {
        return;
    }

    APlayerController* PlayerController = CachedPlayerController.Get();
    if (!PlayerController)
    {
        PlayerController = Cast<APlayerController>(GetController());
    }

    if (!PlayerController)
    {
        return;
    }

    if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (GameplayInputMappingContext)
            {
                InputSubsystem->RemoveMappingContext(GameplayInputMappingContext);
            }

            if (ExamIMC)
            {
                constexpr int32 UltrasoundMappingPriority = 1;
                InputSubsystem->AddMappingContext(ExamIMC, UltrasoundMappingPriority);
            }

            UE_LOG(LogTemp, Log, TEXT("[UltrasoundIMC] Begin exam player=%s examIMC=%s gameplayIMC=%s"),
                *GetNameSafe(this),
                *GetNameSafe(ExamIMC),
                *GetNameSafe(GameplayInputMappingContext));
        }
    }

    if (WorldWidgetInteraction)
    {
        WorldWidgetInteraction->SetActive(true);
        WorldWidgetInteraction->bEnableHitTesting = true;
    }

}

void AEMRPlayerCharacter::Client_EndUltrasoundExam_Implementation(AEMRUltrasoundMachine* Machine)
{
    ResetUltrasoundMoveInput();
    ResetUltrasoundAdjustInput();

    ClearUltrasoundHandTarget();

    if (IsLocallyControlled())
    {
        APlayerController* PlayerController = CachedPlayerController.Get();
        if (!PlayerController)
        {
            PlayerController = Cast<APlayerController>(GetController());
        }

        if (PlayerController)
        {
            if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
            {
                if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
                {
                    if (ActiveUltrasoundInputMappingContext)
                    {
                        InputSubsystem->RemoveMappingContext(ActiveUltrasoundInputMappingContext);
                    }

                    if (GameplayInputMappingContext)
                    {
                        InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
                    }

                    UE_LOG(LogTemp, Log, TEXT("[UltrasoundIMC] End exam player=%s examIMC=%s gameplayIMC=%s"),
                        *GetNameSafe(this),
                        *GetNameSafe(ActiveUltrasoundInputMappingContext),
                        *GetNameSafe(GameplayInputMappingContext));
                }
            }
        }
    }

    if (WorldWidgetInteraction)
    {
        WorldWidgetInteraction->SetActive(false);
        WorldWidgetInteraction->bEnableHitTesting = false;
    }

    ActiveUltrasoundMachine.Reset();
    ActiveUltrasoundInputMappingContext = nullptr;
}

void AEMRPlayerCharacter::Client_BeginCTScanExam_Implementation(AEMRCTScanMachine* Machine, UInputMappingContext* ExamIMC)
{
    ActiveCTScanMachine = Machine;
    ActiveCTScanInputMappingContext = ExamIMC;

    if (!IsLocallyControlled())
    {
        return;
    }

    APlayerController* PlayerController = CachedPlayerController.Get();
    if (!PlayerController)
    {
        PlayerController = Cast<APlayerController>(GetController());
    }

    if (!PlayerController)
    {
        return;
    }

    {
        FInputModeGameOnly InputMode;
        PlayerController->SetInputMode(InputMode);
        PlayerController->bShowMouseCursor = false;
    }

    if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (GameplayInputMappingContext)
            {
                InputSubsystem->RemoveMappingContext(GameplayInputMappingContext);
            }

            if (ExamIMC)
            {
                constexpr int32 CTScanMappingPriority = 1;
                InputSubsystem->AddMappingContext(ExamIMC, CTScanMappingPriority);
            }
            else if (GameplayInputMappingContext)
            {
                InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
            }
        }
    }
}

void AEMRPlayerCharacter::Client_EndCTScanExam_Implementation(AEMRCTScanMachine* Machine)
{
    if (IsLocallyControlled())
    {
        APlayerController* PlayerController = CachedPlayerController.Get();
        if (!PlayerController)
        {
            PlayerController = Cast<APlayerController>(GetController());
        }

        if (PlayerController)
        {
            FInputModeGameOnly InputMode;
            PlayerController->SetInputMode(InputMode);
            PlayerController->bShowMouseCursor = false;

            if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
            {
                if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
                {
                    if (ActiveCTScanInputMappingContext)
                    {
                        InputSubsystem->RemoveMappingContext(ActiveCTScanInputMappingContext);
                    }

                    if (GameplayInputMappingContext)
                    {
                        InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
                    }
                }
            }
        }
    }

    ActiveCTScanMachine.Reset();
    ActiveCTScanInputMappingContext = nullptr;
}

void AEMRPlayerCharacter::Client_BeginIVTreatment_Implementation(AEMRIntravenousMedicationStand* Stand, UInputMappingContext* ExamIMC)
{
    ActiveIVStand = Stand;
    ActiveIVInputMappingContext = ExamIMC;

    if (!IsLocallyControlled())
    {
        return;
    }

    APlayerController* PlayerController = CachedPlayerController.Get();
    if (!PlayerController)
    {
        PlayerController = Cast<APlayerController>(GetController());
    }

    if (!PlayerController)
    {
        return;
    }

    {
        FInputModeGameOnly InputMode;
        PlayerController->SetInputMode(InputMode);
        PlayerController->bShowMouseCursor = false;
    }

    if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (GameplayInputMappingContext)
            {
                InputSubsystem->RemoveMappingContext(GameplayInputMappingContext);
            }

            if (ExamIMC)
            {
                constexpr int32 IVStandMappingPriority = 1;
                InputSubsystem->AddMappingContext(ExamIMC, IVStandMappingPriority);
            }
            else if (GameplayInputMappingContext)
            {
                InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
            }
        }
    }
}

void AEMRPlayerCharacter::Client_EndIVTreatment_Implementation(AEMRIntravenousMedicationStand* Stand)
{
    if (IsLocallyControlled())
    {
        APlayerController* PlayerController = CachedPlayerController.Get();
        if (!PlayerController)
        {
            PlayerController = Cast<APlayerController>(GetController());
        }

        if (PlayerController)
        {
            FInputModeGameOnly InputMode;
            PlayerController->SetInputMode(InputMode);
            PlayerController->bShowMouseCursor = false;

            if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
            {
                if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
                {
                    if (ActiveIVInputMappingContext)
                    {
                        InputSubsystem->RemoveMappingContext(ActiveIVInputMappingContext);
                    }

                    if (GameplayInputMappingContext)
                    {
                        InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
                    }
                }
            }
        }
    }

    ActiveIVStand.Reset();
    ActiveIVInputMappingContext = nullptr;
}

void AEMRPlayerCharacter::Client_BeginOxygenMove_Implementation(AEMROxygenMachine* Machine)
{
    ActiveOxygenMachine = Machine;
}

void AEMRPlayerCharacter::Client_EndOxygenMove_Implementation(AEMROxygenMachine* Machine)
{
    if (ActiveOxygenMachine.Get() == Machine)
    {
        ActiveOxygenMachine.Reset();
    }
}

void AEMRPlayerCharacter::Client_BeginLabAnalyzerExam_Implementation(AEMRLabAnalyzerMachine* Machine, UInputMappingContext* ExamIMC)
{
    ActiveLabAnalyzerMachine = Machine;
    ActiveLabAnalyzerInputMappingContext = ExamIMC;

    EMR_LAB_LOG(Log, "Client_BeginLabAnalyzerExam player=%s machine=%s", *GetNameSafe(this), *GetNameSafe(Machine));
    if (!IsLocallyControlled())
    {
        return;
    }

    APlayerController* PlayerController = CachedPlayerController.Get();
    if (!PlayerController)
    {
        PlayerController = Cast<APlayerController>(GetController());
    }

    if (!PlayerController)
    {
        return;
    }

    {
        FInputModeGameOnly InputMode;
        PlayerController->SetInputMode(InputMode);
        PlayerController->bShowMouseCursor = false;
    }

    if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (GameplayInputMappingContext)
            {
                InputSubsystem->RemoveMappingContext(GameplayInputMappingContext);
            }

            if (ExamIMC)
            {
                constexpr int32 LabAnalyzerMappingPriority = 1;
                InputSubsystem->AddMappingContext(ExamIMC, LabAnalyzerMappingPriority);
            }
            else if (GameplayInputMappingContext)
            {
                InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
            }
        }
    }
}

void AEMRPlayerCharacter::Client_EndLabAnalyzerExam_Implementation(AEMRLabAnalyzerMachine* Machine)
{
    EMR_LAB_LOG(Log, "Client_EndLabAnalyzerExam player=%s machine=%s", *GetNameSafe(this), *GetNameSafe(Machine));
    if (IsLocallyControlled())
    {
        APlayerController* PlayerController = CachedPlayerController.Get();
        if (!PlayerController)
        {
            PlayerController = Cast<APlayerController>(GetController());
        }

        if (PlayerController)
        {
            FInputModeGameOnly InputMode;
            PlayerController->SetInputMode(InputMode);
            PlayerController->bShowMouseCursor = false;

            if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
            {
                if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
                {
                    if (ActiveLabAnalyzerInputMappingContext)
                    {
                        InputSubsystem->RemoveMappingContext(ActiveLabAnalyzerInputMappingContext);
                    }

                    if (GameplayInputMappingContext)
                    {
                        InputSubsystem->AddMappingContext(GameplayInputMappingContext, 0);
                    }
                }
            }
        }
    }

    ActiveLabAnalyzerMachine.Reset();
    ActiveLabAnalyzerInputMappingContext = nullptr;
}

void AEMRPlayerCharacter::HandleXRayMoveLeftStarted(const FInputActionValue& InputActionValue)
{
    bXRayMoveLeft = true;
    UpdateXRayMoveAxis();
}

void AEMRPlayerCharacter::HandleXRayMoveLeftCompleted(const FInputActionValue& InputActionValue)
{
    bXRayMoveLeft = false;
    UpdateXRayMoveAxis();
}

void AEMRPlayerCharacter::HandleXRayMoveRightStarted(const FInputActionValue& InputActionValue)
{
    bXRayMoveRight = true;
    UpdateXRayMoveAxis();
}

void AEMRPlayerCharacter::HandleXRayMoveRightCompleted(const FInputActionValue& InputActionValue)
{
    bXRayMoveRight = false;
    UpdateXRayMoveAxis();
}

void AEMRPlayerCharacter::HandleXRayMoveForwardStarted(const FInputActionValue& InputActionValue)
{
    bXRayMoveForward = true;
    UpdateXRayMoveAxis();
}

void AEMRPlayerCharacter::HandleXRayMoveForwardCompleted(const FInputActionValue& InputActionValue)
{
    bXRayMoveForward = false;
    UpdateXRayMoveAxis();
}

void AEMRPlayerCharacter::HandleXRayMoveBackwardStarted(const FInputActionValue& InputActionValue)
{
    bXRayMoveBackward = true;
    UpdateXRayMoveAxis();
}

void AEMRPlayerCharacter::HandleXRayMoveBackwardCompleted(const FInputActionValue& InputActionValue)
{
    bXRayMoveBackward = false;
    UpdateXRayMoveAxis();
}

void AEMRPlayerCharacter::UpdateXRayMoveAxis()
{
    if (!ActiveXRayMachine.IsValid())
    {
        XRayMoveAxis = FVector2D::ZeroVector;
        return;
    }

    const float InputX = (bXRayMoveRight ? 1.0f : 0.0f) - (bXRayMoveLeft ? 1.0f : 0.0f);
    const float InputY = (bXRayMoveForward ? 1.0f : 0.0f) - (bXRayMoveBackward ? 1.0f : 0.0f);
    const FVector2D NewAxis(InputX, InputY);

    if (!NewAxis.Equals(XRayMoveAxis, KINDA_SMALL_NUMBER))
    {
        XRayMoveAxis = NewAxis;
        Server_SetXRayMoveInput(ActiveXRayMachine.Get(), XRayMoveAxis.X, XRayMoveAxis.Y);
    }
}

void AEMRPlayerCharacter::ResetXRayMoveInput()
{
    bXRayMoveLeft = false;
    bXRayMoveRight = false;
    bXRayMoveForward = false;
    bXRayMoveBackward = false;

    if (!XRayMoveAxis.IsNearlyZero())
    {
        XRayMoveAxis = FVector2D::ZeroVector;

        if (ActiveXRayMachine.IsValid())
        {
            UE_LOG(LogTemp, Log, TEXT("[XRayInput] ResetMoveAxis"));
            Server_SetXRayMoveInput(ActiveXRayMachine.Get(), 0.0f, 0.0f);
        }
    }
}

void AEMRPlayerCharacter::HandleUltrasoundMoveLeftStarted(const FInputActionValue& InputActionValue)
{
    bUltrasoundMoveLeft = true;
    UpdateUltrasoundMoveAxis();
}

void AEMRPlayerCharacter::HandleUltrasoundMoveLeftCompleted(const FInputActionValue& InputActionValue)
{
    bUltrasoundMoveLeft = false;
    UpdateUltrasoundMoveAxis();
}

void AEMRPlayerCharacter::HandleUltrasoundMoveRightStarted(const FInputActionValue& InputActionValue)
{
    bUltrasoundMoveRight = true;
    UpdateUltrasoundMoveAxis();
}

void AEMRPlayerCharacter::HandleUltrasoundMoveRightCompleted(const FInputActionValue& InputActionValue)
{
    bUltrasoundMoveRight = false;
    UpdateUltrasoundMoveAxis();
}

void AEMRPlayerCharacter::HandleUltrasoundMoveForwardStarted(const FInputActionValue& InputActionValue)
{
    bUltrasoundMoveForward = true;
    UpdateUltrasoundMoveAxis();
}

void AEMRPlayerCharacter::HandleUltrasoundMoveForwardCompleted(const FInputActionValue& InputActionValue)
{
    bUltrasoundMoveForward = false;
    UpdateUltrasoundMoveAxis();
}

void AEMRPlayerCharacter::HandleUltrasoundMoveBackwardStarted(const FInputActionValue& InputActionValue)
{
    bUltrasoundMoveBackward = true;
    UpdateUltrasoundMoveAxis();
}

void AEMRPlayerCharacter::HandleUltrasoundMoveBackwardCompleted(const FInputActionValue& InputActionValue)
{
    bUltrasoundMoveBackward = false;
    UpdateUltrasoundMoveAxis();
}

void AEMRPlayerCharacter::UpdateUltrasoundMoveAxis()
{
    if (!ActiveUltrasoundMachine.IsValid())
    {
        UltrasoundMoveAxis = FVector2D::ZeroVector;
        return;
    }

    const float InputX = (bUltrasoundMoveRight ? 1.0f : 0.0f) - (bUltrasoundMoveLeft ? 1.0f : 0.0f);
    const float InputY = (bUltrasoundMoveForward ? 1.0f : 0.0f) - (bUltrasoundMoveBackward ? 1.0f : 0.0f);
    const FVector2D NewAxis(InputX, InputY);

    if (!NewAxis.Equals(UltrasoundMoveAxis, KINDA_SMALL_NUMBER))
    {
        UltrasoundMoveAxis = NewAxis;
        Server_SetUltrasoundMoveInput(ActiveUltrasoundMachine.Get(), UltrasoundMoveAxis.X, UltrasoundMoveAxis.Y);
    }
}

void AEMRPlayerCharacter::ResetUltrasoundMoveInput()
{
    bUltrasoundMoveLeft = false;
    bUltrasoundMoveRight = false;
    bUltrasoundMoveForward = false;
    bUltrasoundMoveBackward = false;

    if (!UltrasoundMoveAxis.IsNearlyZero())
    {
        UltrasoundMoveAxis = FVector2D::ZeroVector;
        if (ActiveUltrasoundMachine.IsValid())
        {
            Server_SetUltrasoundMoveInput(ActiveUltrasoundMachine.Get(), 0.0f, 0.0f);
        }
    }
}

void AEMRPlayerCharacter::HandleUltrasoundAdjustInputTriggered(const FInputActionValue& InputActionValue)
{
    if (!ActiveUltrasoundMachine.IsValid())
    {
        UltrasoundSliderAdjustAxis = 0.0f;
        return;
    }

    const float InputValue = FMath::Clamp(InputActionValue.Get<float>(), -1.0f, 1.0f);
    if (!FMath::IsNearlyEqual(InputValue, UltrasoundSliderAdjustAxis, KINDA_SMALL_NUMBER))
    {
        UltrasoundSliderAdjustAxis = InputValue;
        Server_SetUltrasoundSliderAdjust(ActiveUltrasoundMachine.Get(), UltrasoundSliderAdjustAxis);
    }
}

void AEMRPlayerCharacter::HandleUltrasoundAdjustInputCompleted(const FInputActionValue& InputActionValue)
{
    ResetUltrasoundAdjustInput();
}

void AEMRPlayerCharacter::ResetUltrasoundAdjustInput()
{
    if (!FMath::IsNearlyZero(UltrasoundSliderAdjustAxis))
    {
        UltrasoundSliderAdjustAxis = 0.0f;
        if (ActiveUltrasoundMachine.IsValid())
        {
            Server_SetUltrasoundSliderAdjust(ActiveUltrasoundMachine.Get(), 0.0f);
        }
    }
}

AEMRReceptionMachine* AEMRPlayerCharacter::FindSeatedReceptionMachine() const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    for (TActorIterator<AEMRReceptionMachine> It(World); It; ++It)
    {
        AEMRReceptionMachine* ReceptionMachine = *It;
        if (!ReceptionMachine)
        {
            continue;
        }

        if (ReceptionMachine->GetSeatedPlayer() == this)
        {
            return ReceptionMachine;
        }
    }

    return nullptr;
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

	if (FirstPersonCarriedItemWidget)
	{
		FirstPersonCarriedItemWidget->SetHiddenInGame(true);
		FirstPersonCarriedItemWidget->SetVisibility(false);
	}

    if (IsLocallyControlled())
    {
        StartCarriedItemRefreshTimer();
        RefreshFirstPersonCarriedItem();
    }
}

void AEMRPlayerCharacter::InitializeFirstPersonWatchProxy()
{
	if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] Init proxy start: Local=%d ProxyMesh=%s Widget=%s VisibleRoots=%d HiddenBones=%d ProxyTransform=%s"),
			IsLocallyControlled() ? 1 : 0,
			*GetNameSafe(FirstPersonWatchProxyMesh),
			*GetNameSafe(FirstPersonWatchWidget),
			WatchProxyVisibleBoneRoots.Num(),
			WatchProxyHiddenBones.Num(),
			*FirstPersonWatchProxyTransform.ToString());
	}

	if (FirstPersonWatchProxyMesh)
	{
		FirstPersonWatchProxyMesh->SetHiddenInGame(true);
		FirstPersonWatchProxyMesh->SetVisibility(false, true);
	}

	if (FirstPersonWatchWidget)
	{
		FirstPersonWatchWidget->SetHiddenInGame(true);
		FirstPersonWatchWidget->SetVisibility(false);
	}

	if (!IsLocallyControlled())
	{
		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] Init proxy aborted: not locally controlled."));
		}
		return;
	}

	USkeletalMeshComponent* SourceMesh = ResolvePlayerMeshComponent();
	if (!SourceMesh)
	{
		SourceMesh = GetMesh();
	}

	if (!SourceMesh || !SourceMesh->GetSkeletalMeshAsset())
	{
		if (!bHasWarnedMissingWatchMesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] Missing player mesh for watch proxy on %s."), *GetNameSafe(this));
			bHasWarnedMissingWatchMesh = true;
		}
		return;
	}

	if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] Source mesh resolved: %s SkeletalAsset=%s"),
			*GetNameSafe(SourceMesh),
			*GetNameSafe(SourceMesh ? SourceMesh->GetSkeletalMeshAsset() : nullptr));
	}

	bHasWarnedMissingWatchMesh = false;

	USkeletalMesh* ProxyMeshAsset = SourceMesh->GetSkeletalMeshAsset();
	if (FirstPersonWatchProxyMesh && ProxyMeshAsset)
	{
		FirstPersonWatchProxyMesh->SetSkeletalMesh(ProxyMeshAsset);
		const bool bWantsBoneFiltering = WatchProxyVisibleBoneRoots.Num() > 0 || WatchProxyHiddenBones.Num() > 0;
		if (bWantsBoneFiltering)
		{
			FirstPersonWatchProxyMesh->SetLeaderPoseComponent(nullptr);
			UClass* SourceAnimClass = SourceMesh->GetAnimClass();
			if (SourceAnimClass)
			{
				FirstPersonWatchProxyMesh->SetAnimationMode(EAnimationMode::Type::AnimationBlueprint);
				FirstPersonWatchProxyMesh->SetAnimInstanceClass(SourceAnimClass);
			}
			else if (bWatchProxyDebugLogs)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Watch] Bone filtering enabled but source AnimClass is null; proxy will stay in ref pose."));
			}

			if (bWatchProxyDebugLogs)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Watch] Leader pose disabled for bone filtering. AnimClass=%s"),
					*GetNameSafe(SourceAnimClass));
			}
		}
		else
		{
			FirstPersonWatchProxyMesh->SetLeaderPoseComponent(SourceMesh, true, false);
			if (bWatchProxyDebugLogs)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Watch] Leader pose enabled (no bone filtering)."));
			}
		}
		FirstPersonWatchProxyMesh->SetRelativeTransform(FirstPersonWatchProxyTransform);

		const int32 MaterialCount = SourceMesh->GetNumMaterials();
		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] Proxy mesh set: %s Materials=%d"), *GetNameSafe(ProxyMeshAsset), MaterialCount);
		}
		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
		{
			FirstPersonWatchProxyMesh->SetMaterial(MaterialIndex, SourceMesh->GetMaterial(MaterialIndex));
		}

		if (WatchProxyVisibleBoneRoots.Num() > 0)
		{
			const FReferenceSkeleton& RefSkeleton = ProxyMeshAsset->GetRefSkeleton();
			const int32 BoneCount = RefSkeleton.GetNum();
			TSet<int32> RootIndexSet;
			TSet<int32> AncestorIndexSet;

			if (bWatchProxyDebugLogs)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Watch] Visible roots requested (%d). BoneCount=%d"), WatchProxyVisibleBoneRoots.Num(), BoneCount);
			}

			for (const FName& RootName : WatchProxyVisibleBoneRoots)
			{
				if (RootName.IsNone())
				{
					continue;
				}

				const int32 RootIndex = RefSkeleton.FindBoneIndex(RootName);
				if (RootIndex != INDEX_NONE)
				{
					if (bWatchProxyDebugLogs)
					{
						UE_LOG(LogTemp, Warning, TEXT("[Watch] Visible root '%s' resolved to index %d."), *RootName.ToString(), RootIndex);
					}
					RootIndexSet.Add(RootIndex);
					int32 AncestorIndex = RootIndex;
					while (AncestorIndex != INDEX_NONE)
					{
						AncestorIndexSet.Add(AncestorIndex);
						AncestorIndex = RefSkeleton.GetParentIndex(AncestorIndex);
					}
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("[Watch] Visible root bone '%s' not found on %s."), *RootName.ToString(), *GetNameSafe(ProxyMeshAsset));
				}
			}

			if (RootIndexSet.Num() > 0)
			{
				int32 HiddenCount = 0;
				int32 KeptCount = 0;
				for (int32 BoneIndex = 0; BoneIndex < BoneCount; ++BoneIndex)
				{
					bool bKeepBone = AncestorIndexSet.Contains(BoneIndex);
					if (!bKeepBone)
					{
						int32 ParentIndex = BoneIndex;
						while (ParentIndex != INDEX_NONE)
						{
							if (RootIndexSet.Contains(ParentIndex))
							{
								bKeepBone = true;
								break;
							}
							ParentIndex = RefSkeleton.GetParentIndex(ParentIndex);
						}
					}

					if (!bKeepBone)
					{
						FirstPersonWatchProxyMesh->HideBoneByName(RefSkeleton.GetBoneName(BoneIndex), EPhysBodyOp::PBO_None);
						++HiddenCount;
					}
					else
					{
						++KeptCount;
					}
				}
				if (bWatchProxyDebugLogs)
				{
					UE_LOG(LogTemp, Warning, TEXT("[Watch] Bone filtering complete: Kept=%d Hidden=%d"), KeptCount, HiddenCount);
				}
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("[Watch] No valid visible root bones provided on %s. Falling back to WatchProxyHiddenBones."), *GetNameSafe(this));
				for (const FName& BoneName : WatchProxyHiddenBones)
				{
					if (!BoneName.IsNone())
					{
						if (bWatchProxyDebugLogs)
						{
							UE_LOG(LogTemp, Warning, TEXT("[Watch] Hiding bone '%s' (fallback list)."), *BoneName.ToString());
						}
						FirstPersonWatchProxyMesh->HideBoneByName(BoneName, EPhysBodyOp::PBO_None);
					}
				}
			}
		}
		else
		{
			for (const FName& BoneName : WatchProxyHiddenBones)
			{
				if (!BoneName.IsNone())
				{
					if (bWatchProxyDebugLogs)
					{
						UE_LOG(LogTemp, Warning, TEXT("[Watch] Hiding bone '%s'."), *BoneName.ToString());
					}
					FirstPersonWatchProxyMesh->HideBoneByName(BoneName, EPhysBodyOp::PBO_None);
				}
			}
		}
	}
	else if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] Proxy mesh not set. FirstPersonWatchProxyMesh=%s ProxyMeshAsset=%s"),
			*GetNameSafe(FirstPersonWatchProxyMesh),
			*GetNameSafe(ProxyMeshAsset));
	}

	if (FirstPersonWatchWidget)
	{
		if (FirstPersonWatchWidgetClass)
		{
			FirstPersonWatchWidget->SetWidgetClass(FirstPersonWatchWidgetClass);
			FirstPersonWatchWidget->InitWidget();
		}
		else if (!FirstPersonWatchWidget->GetUserWidgetObject())
		{
			FirstPersonWatchWidget->InitWidget();
		}

		if (FirstPersonWatchProxyMesh && !WatchWidgetSocketName.IsNone()
			&& FirstPersonWatchProxyMesh->DoesSocketExist(WatchWidgetSocketName))
		{
			if (bWatchProxyDebugLogs)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Watch] Widget attached to socket '%s' with transform %s."),
					*WatchWidgetSocketName.ToString(),
					*FirstPersonWatchWidgetTransform.ToString());
			}
			FirstPersonWatchWidget->AttachToComponent(
				FirstPersonWatchProxyMesh,
				FAttachmentTransformRules::SnapToTargetIncludingScale,
				WatchWidgetSocketName);
			FirstPersonWatchWidget->SetRelativeTransform(FirstPersonWatchWidgetTransform);
		}
		else if (FirstPersonWatchProxyMesh)
		{
			if (bWatchProxyDebugLogs)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Watch] Widget attached to proxy mesh (no socket). Transform %s."),
					*FirstPersonWatchWidgetTransform.ToString());
			}
			FirstPersonWatchWidget->AttachToComponent(
				FirstPersonWatchProxyMesh,
				FAttachmentTransformRules::KeepRelativeTransform);
			FirstPersonWatchWidget->SetRelativeTransform(FirstPersonWatchWidgetTransform);
		}
	}
	else if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] Widget component missing; cannot attach."));
	}

	InitializeFirstPersonWatchMesh();
}

void AEMRPlayerCharacter::InitializeFirstPersonWatchMesh()
{
	if (!FirstPersonWatchMesh)
	{
		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] First-person watch mesh component missing; skipping init."));
		}
		return;
	}

	if (bCopyThirdPersonWatchMeshToProxy && !FirstPersonWatchMesh->GetStaticMesh() && ThirdPersonWatchMesh)
	{
		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] Copying third-person watch mesh asset to first-person proxy. ThirdPersonMesh=%s"),
				*GetNameSafe(ThirdPersonWatchMesh->GetStaticMesh()));
		}
		FirstPersonWatchMesh->SetStaticMesh(ThirdPersonWatchMesh->GetStaticMesh());
	}

	if (!FirstPersonWatchMesh->GetStaticMesh())
	{
		if (!bHasWarnedMissingFirstPersonWatchMesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] First-person watch mesh missing on %s."), *GetNameSafe(this));
			bHasWarnedMissingFirstPersonWatchMesh = true;
		}
		return;
	}

	bHasWarnedMissingFirstPersonWatchMesh = false;

	if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] First-person watch mesh init. Mesh=%s Socket=%s Transform=%s"),
			*GetNameSafe(FirstPersonWatchMesh->GetStaticMesh()),
			*FirstPersonWatchMeshSocketName.ToString(),
			*FirstPersonWatchMeshTransform.ToString());
	}

	if (FirstPersonWatchProxyMesh && !FirstPersonWatchMeshSocketName.IsNone()
		&& FirstPersonWatchProxyMesh->DoesSocketExist(FirstPersonWatchMeshSocketName))
	{
		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] First-person watch mesh attached to socket '%s' on proxy mesh."),
				*FirstPersonWatchMeshSocketName.ToString());
		}
		FirstPersonWatchMesh->AttachToComponent(
			FirstPersonWatchProxyMesh,
			FAttachmentTransformRules::SnapToTargetIncludingScale,
			FirstPersonWatchMeshSocketName);
		FirstPersonWatchMesh->SetRelativeTransform(FirstPersonWatchMeshTransform);
	}
	else if (FirstPersonWatchProxyMesh)
	{
		if (!FirstPersonWatchMeshSocketName.IsNone() && !bHasWarnedMissingWatchSocket)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] First-person watch socket '%s' missing on %s."),
				*FirstPersonWatchMeshSocketName.ToString(),
				*GetNameSafe(FirstPersonWatchProxyMesh));
			bHasWarnedMissingWatchSocket = true;
		}

		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] First-person watch mesh attached to proxy mesh without socket. Transform=%s"),
				*FirstPersonWatchMeshTransform.ToString());
		}
		FirstPersonWatchMesh->AttachToComponent(
			FirstPersonWatchProxyMesh,
			FAttachmentTransformRules::KeepRelativeTransform);
		FirstPersonWatchMesh->SetRelativeTransform(FirstPersonWatchMeshTransform);
	}
}

void AEMRPlayerCharacter::InitializeThirdPersonWatchMesh()
{
	if (!ThirdPersonWatchMesh)
	{
		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] Third-person watch mesh component missing; skipping init."));
		}
		return;
	}

	USkeletalMeshComponent* SourceMesh = ResolvePlayerMeshComponent();
	if (!SourceMesh)
	{
		SourceMesh = GetMesh();
	}

	if (!SourceMesh)
	{
		if (!bHasWarnedMissingThirdPersonWatchMesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] Missing player mesh for third-person watch on %s."), *GetNameSafe(this));
			bHasWarnedMissingThirdPersonWatchMesh = true;
		}
		return;
	}

	bHasWarnedMissingThirdPersonWatchMesh = false;

	const bool bHasSocket = !ThirdPersonWatchSocketName.IsNone() && SourceMesh->DoesSocketExist(ThirdPersonWatchSocketName);
	if (!ThirdPersonWatchSocketName.IsNone() && !bHasSocket && !bHasWarnedMissingThirdPersonWatchSocket)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] Third-person watch socket '%s' missing on %s."),
			*ThirdPersonWatchSocketName.ToString(),
			*GetNameSafe(SourceMesh));
		bHasWarnedMissingThirdPersonWatchSocket = true;
	}

	if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] Third-person watch mesh init. SourceMesh=%s Socket=%s HasSocket=%d Transform=%s"),
			*GetNameSafe(SourceMesh),
			*ThirdPersonWatchSocketName.ToString(),
			bHasSocket ? 1 : 0,
			*ThirdPersonWatchMeshTransform.ToString());
	}

	ThirdPersonWatchMesh->AttachToComponent(
		SourceMesh,
		bHasSocket ? FAttachmentTransformRules::SnapToTargetIncludingScale : FAttachmentTransformRules::KeepRelativeTransform,
		bHasSocket ? ThirdPersonWatchSocketName : NAME_None);
	ThirdPersonWatchMesh->SetRelativeTransform(ThirdPersonWatchMeshTransform);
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
		if (FirstPersonCarriedItemWidget)
		{
			FirstPersonCarriedItemWidget->SetHiddenInGame(true);
			FirstPersonCarriedItemWidget->SetVisibility(false);
		}
        CachedCarriedActor = nullptr;
		CachedFirstPersonWidgetActor = nullptr;
		bPlacementPreviewActive = false;
		SetPlacementPreviewVisible(false);
        StopCarriedItemRefreshTimer();
        return;
    }
	

    AActor* CarriedActor = FindCarriedActor();
    CachedCarriedActor = CarriedActor;

	const bool bWantsPlacementPreview = IsLocallyControlled() && Cast<AEMRItemActor>(CarriedActor) != nullptr;
	if (bPlacementPreviewActive != bWantsPlacementPreview)
	{
		bPlacementPreviewActive = bWantsPlacementPreview;
		UpdateTickState();
		if (!bPlacementPreviewActive)
		{
			SetPlacementPreviewVisible(false);
		}
		else
		{
			UpdatePlacementPreview();
		}
	}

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

	RefreshFirstPersonCarriedItemWidget(CarriedActor);

    if (AEMRLabAnalyzerTube* Tube = Cast<AEMRLabAnalyzerTube>(CarriedActor))
    {
        RefreshFirstPersonTubeDecals(Tube);
    }
    else
    {
        ClearFirstPersonTubeDecals();
    }
}

void AEMRPlayerCharacter::RefreshFirstPersonCarriedItemWidget(AActor* CarriedActor)
{
	if (!FirstPersonCarriedItemWidget)
	{
		return;
	}

	AActor* PreviousActor = CachedFirstPersonWidgetActor.Get();
	if (PreviousActor && PreviousActor != CarriedActor && PreviousActor->GetClass()->ImplementsInterface(UEMRFirstPersonCarryViewInterface::StaticClass()))
	{
		UUserWidget* PrevWidget = FirstPersonCarriedItemWidget->GetUserWidgetObject();
		IEMRFirstPersonCarryViewInterface::Execute_ResetFirstPersonCarryWidget(PreviousActor, PrevWidget);
	}

	CachedFirstPersonWidgetActor = CarriedActor;

	if (!CarriedActor || !CarriedActor->GetClass()->ImplementsInterface(UEMRFirstPersonCarryViewInterface::StaticClass()))
	{
		FirstPersonCarriedItemWidget->SetHiddenInGame(true);
		FirstPersonCarriedItemWidget->SetVisibility(false);
		return;
	}

	FEMRFirstPersonCarryWidgetSettings Settings;
	if (!IEMRFirstPersonCarryViewInterface::Execute_GetFirstPersonCarryWidgetSettings(CarriedActor, Settings) || !Settings.WidgetClass)
	{
		FirstPersonCarriedItemWidget->SetHiddenInGame(true);
		FirstPersonCarriedItemWidget->SetVisibility(false);
		return;
	}

	if (FirstPersonCarriedItemWidget->GetWidgetClass() != Settings.WidgetClass)
	{
		FirstPersonCarriedItemWidget->SetWidgetClass(Settings.WidgetClass);
		FirstPersonCarriedItemWidget->InitWidget();
	}
	else if (!FirstPersonCarriedItemWidget->GetUserWidgetObject())
	{
		FirstPersonCarriedItemWidget->InitWidget();
	}

	FirstPersonCarriedItemWidget->SetDrawAtDesiredSize(Settings.bDrawAtDesiredSize);
	FirstPersonCarriedItemWidget->SetRelativeTransform(Settings.RelativeTransform);

	const bool bShouldShow = Settings.bShouldShow;
	FirstPersonCarriedItemWidget->SetHiddenInGame(!bShouldShow);
	FirstPersonCarriedItemWidget->SetVisibility(bShouldShow);

	if (UUserWidget* Widget = FirstPersonCarriedItemWidget->GetUserWidgetObject())
	{
		IEMRFirstPersonCarryViewInterface::Execute_UpdateFirstPersonCarryWidget(CarriedActor, Widget);
	}
}

void AEMRPlayerCharacter::RefreshFirstPersonTubeDecals(AEMRLabAnalyzerTube* Tube)
{
    if (!Tube || !FirstPersonCarriedItemMesh)
    {
        ClearFirstPersonTubeDecals();
        return;
    }

    if (!FirstPersonCarriedItemMesh->GetStaticMesh())
    {
        ClearFirstPersonTubeDecals();
        return;
    }

    TArray<UDecalComponent*> TubeDecals;
    Tube->GetTestDecalComponents(TubeDecals);
    if (TubeDecals.IsEmpty())
    {
        ClearFirstPersonTubeDecals();
        return;
    }

    if (CachedPreviewTube.Get() != Tube || FirstPersonTubeDecals.Num() != TubeDecals.Num())
    {
        BuildFirstPersonTubeDecals(Tube);
    }

    Tube->UpdateDecalMarkersForComponents(FirstPersonTubeDecals, FirstPersonTubeDecalMIDs);
}

void AEMRPlayerCharacter::BuildFirstPersonTubeDecals(AEMRLabAnalyzerTube* Tube)
{
    ClearFirstPersonTubeDecals();

    if (!Tube || !FirstPersonCarriedItemMesh)
    {
        return;
    }

    TArray<UDecalComponent*> TubeDecals;
    Tube->GetTestDecalComponents(TubeDecals);
    if (TubeDecals.IsEmpty())
    {
        return;
    }

    const UStaticMeshComponent* TubeMesh = Tube->FindComponentByClass<UStaticMeshComponent>();
    const FTransform TubeMeshTransform = TubeMesh ? TubeMesh->GetComponentTransform() : Tube->GetActorTransform();

    FirstPersonTubeDecals.Reserve(TubeDecals.Num());
    FirstPersonTubeDecalMIDs.SetNumZeroed(TubeDecals.Num());

    for (UDecalComponent* SourceDecal : TubeDecals)
    {
        if (!SourceDecal)
        {
            FirstPersonTubeDecals.Add(nullptr);
            continue;
        }

        UDecalComponent* PreviewDecal = NewObject<UDecalComponent>(this);
        if (!PreviewDecal)
        {
            FirstPersonTubeDecals.Add(nullptr);
            continue;
        }

        PreviewDecal->RegisterComponent();
        PreviewDecal->AttachToComponent(FirstPersonCarriedItemMesh, FAttachmentTransformRules::KeepRelativeTransform);
        PreviewDecal->DecalSize = SourceDecal->DecalSize;
        PreviewDecal->FadeScreenSize = SourceDecal->FadeScreenSize;
        PreviewDecal->SortOrder = SourceDecal->SortOrder;
        PreviewDecal->SetDecalMaterial(SourceDecal->GetDecalMaterial());

        const FTransform RelativeTransform = SourceDecal->GetComponentTransform().GetRelativeTransform(TubeMeshTransform);
        PreviewDecal->SetRelativeTransform(RelativeTransform);

        PreviewDecal->SetHiddenInGame(true);
        PreviewDecal->SetVisibility(false);

        FirstPersonTubeDecals.Add(PreviewDecal);
    }

    CachedPreviewTube = Tube;
}

void AEMRPlayerCharacter::ClearFirstPersonTubeDecals()
{
    for (UDecalComponent* Decal : FirstPersonTubeDecals)
    {
        if (Decal)
        {
            Decal->DestroyComponent();
        }
    }

    FirstPersonTubeDecals.Reset();
    FirstPersonTubeDecalMIDs.Reset();
    CachedPreviewTube = nullptr;
}

void AEMRPlayerCharacter::UpdatePlacementPreview()
{
	if (!PlacementPreviewMesh || !ItemPlacementComponent)
	{
		SetPlacementPreviewVisible(false);
		return;
	}

	AActor* CarriedActor = CachedCarriedActor.Get();
	if (!CarriedActor)
	{
		CarriedActor = FindCarriedActor();
	}

	AEMRItemActor* CarriedItem = Cast<AEMRItemActor>(CarriedActor);
	if (!CarriedItem)
	{
		SetPlacementPreviewVisible(false);
		return;
	}

	FVector ViewLocation = Camera ? Camera->GetComponentLocation() : GetPawnViewLocation();
	FRotator ViewRotation = Camera ? Camera->GetComponentRotation() : GetViewRotation();
	if (APlayerController* PlayerController = CachedPlayerController.Get())
	{
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	const FVector ViewDirection = ViewRotation.Vector();

	FHitResult UsableTargetHit;
	if (FindBestUsableTargetHit(ViewLocation, ViewDirection, CarriedActor, UsableTargetHit))
	{
		SetPlacementPreviewVisible(false);
		return;
	}

	FEMRItemPlacementResult PlacementResult;
	const bool bQuerySucceeded = ItemPlacementComponent->QueryPlacement(*this, *CarriedItem, ViewLocation, ViewDirection, PlacementResult);
	if (!bQuerySucceeded || !PlacementResult.bHasHit)
	{
		SetPlacementPreviewVisible(false);
		return;
	}

	UStaticMesh* DesiredMesh = nullptr;
	const UStaticMeshComponent* SourceMeshComponent = nullptr;
	if (const UEMRItemData* ItemData = CarriedItem->GetItemData())
	{
		DesiredMesh = ItemData->GetWorldItemMesh();
	}
	if (!DesiredMesh)
	{
		if (const UStaticMeshComponent* StaticMeshComponent = CarriedItem->FindComponentByClass<UStaticMeshComponent>())
		{
			SourceMeshComponent = StaticMeshComponent;
			DesiredMesh = StaticMeshComponent->GetStaticMesh();
		}
	}
	else
	{
		SourceMeshComponent = CarriedItem->FindComponentByClass<UStaticMeshComponent>();
	}

	if (!DesiredMesh)
	{
		SetPlacementPreviewVisible(false);
		return;
	}

	if (PlacementPreviewMesh->GetStaticMesh() != DesiredMesh)
	{
		PlacementPreviewMesh->SetStaticMesh(DesiredMesh);
		PlacementPreviewMID = nullptr;
	}

	if (PlacementPreviewMaterial && !PlacementPreviewMID)
	{
		PlacementPreviewMID = UMaterialInstanceDynamic::Create(PlacementPreviewMaterial, this);
		if (PlacementPreviewMID)
		{
			const int32 MaterialCount = PlacementPreviewMesh->GetNumMaterials();
			for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
			{
				PlacementPreviewMesh->SetMaterial(MaterialIndex, PlacementPreviewMID);
			}
		}
	}

	if (PlacementPreviewMID)
	{
		const FLinearColor TargetColor = PlacementResult.bIsValid ? PlacementPreviewValidColor : PlacementPreviewInvalidColor;
		PlacementPreviewMID->SetVectorParameterValue(PlacementPreviewColorParam, TargetColor);
	}

	FTransform PreviewTransform = PlacementResult.Transform;
	if (SourceMeshComponent)
	{
		const FTransform MeshRelative = SourceMeshComponent->GetRelativeTransform();
		PreviewTransform = MeshRelative * PlacementResult.Transform;
	}
	else
	{
		PreviewTransform.SetScale3D(CarriedItem->GetActorScale3D());
	}

	PlacementPreviewMesh->SetWorldTransform(PreviewTransform);
	SetPlacementPreviewVisible(true);
}

void AEMRPlayerCharacter::SetPlacementPreviewVisible(bool bVisible)
{
	if (PlacementPreviewMesh)
	{
		PlacementPreviewMesh->SetHiddenInGame(!bVisible);
	}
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

                if (WorldWidgetInteraction)
                {
                        WorldWidgetInteraction->AttachToComponent(MeshComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
                }
        }

	if (WorldWidgetInteraction)
	{
		WorldWidgetInteraction->InteractionSource = EWidgetInteractionSource::CenterScreen;
		WorldWidgetInteraction->TraceChannel = WorldWidgetInteractionTraceChannel;
			WorldWidgetInteraction->InteractionDistance = WorldWidgetInteractionDistance;
		WorldWidgetInteraction->bEnableHitTesting = false;
		WorldWidgetInteraction->SetActive(false);

		if (!IsLocallyControlled())
		{
			WorldWidgetInteraction->SetActive(false);
			WorldWidgetInteraction->bEnableHitTesting = false;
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

		if (!WatchOvertimeHandle.IsValid())
		{
			WatchOvertimeHandle = RunGS->OnNightShiftOvertimeStarted().AddUObject(this, &ThisClass::HandleWatchOvertimeStarted);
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

		if (WatchOvertimeHandle.IsValid())
		{
			RunGS->OnNightShiftOvertimeStarted().Remove(WatchOvertimeHandle);
			WatchOvertimeHandle.Reset();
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

	UpdateWatchAvailability(RunGS);

        if (WorldWidgetInteraction)
        {
                const bool bEnableInteraction = IsLocallyControlled() && bShouldShowTablet && !bSelectionCommitted;
                WorldWidgetInteraction->SetActive(bEnableInteraction);
                WorldWidgetInteraction->bEnableHitTesting = false;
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

bool AEMRPlayerCharacter::CanUseWatch() const
{
	if (!IsLocallyControlled())
	{
		return false;
	}

	const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
	if (!RunGS && GetWorld())
	{
		RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>();
	}

	return RunGS && RunGS->GetRunPhase() == EER_RunPhase::InNightShift;
}

void AEMRPlayerCharacter::ToggleWatchView()
{
	if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] ToggleWatchView called. CanUse=%d Active=%d"),
			CanUseWatch() ? 1 : 0,
			bIsWatchViewActive ? 1 : 0);
	}

	if (!CanUseWatch())
	{
		SetWatchViewEnabled(false);
		return;
	}

	SetWatchViewEnabled(!bIsWatchViewActive);
}

void AEMRPlayerCharacter::SetWatchViewEnabled(bool bEnabled)
{
	if (!IsLocallyControlled())
	{
		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] SetWatchViewEnabled(%d) ignored: not locally controlled."), bEnabled ? 1 : 0);
		}
		return;
	}

	if (bIsWatchViewActive == bEnabled)
	{
		if (bWatchProxyDebugLogs)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Watch] SetWatchViewEnabled(%d) ignored: already in that state."), bEnabled ? 1 : 0);
		}
		return;
	}

	bIsWatchViewActive = bEnabled;

	if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] SetWatchViewEnabled -> %d"), bEnabled ? 1 : 0);
	}

	if (bEnabled)
	{
		InitializeFirstPersonWatchProxy();
	}

	if (FirstPersonWatchProxyMesh)
	{
		FirstPersonWatchProxyMesh->SetHiddenInGame(!bEnabled);
		FirstPersonWatchProxyMesh->SetVisibility(bEnabled, true);
	}

	if (FirstPersonWatchMesh)
	{
		FirstPersonWatchMesh->SetHiddenInGame(!bEnabled);
		FirstPersonWatchMesh->SetVisibility(bEnabled, true);
	}

	if (FirstPersonWatchWidget)
	{
		FirstPersonWatchWidget->SetHiddenInGame(!bEnabled);
		FirstPersonWatchWidget->SetVisibility(bEnabled);
	}
}

void AEMRPlayerCharacter::UpdateWatchAvailability(const AEMRNightShiftGameState* RunGS)
{
	const bool bAllowed = RunGS && RunGS->GetRunPhase() == EER_RunPhase::InNightShift;
	if (bWatchProxyDebugLogs)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Watch] UpdateWatchAvailability: Allowed=%d Active=%d Phase=%s"),
			bAllowed ? 1 : 0,
			bIsWatchViewActive ? 1 : 0,
			RunGS ? *FString::FromInt(static_cast<int32>(RunGS->GetRunPhase())) : TEXT("None"));
	}
	if (!bAllowed && bIsWatchViewActive)
	{
		SetWatchViewEnabled(false);
	}
}

void AEMRPlayerCharacter::HandleWatchOvertimeStarted()
{
	if (!IsLocallyControlled() || !bIsWatchViewActive)
	{
		return;
	}

	PlayWatchOvertimeCue();
}

void AEMRPlayerCharacter::PlayWatchOvertimeCue()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC)
	{
		return;
	}

	FGameplayCueParameters CueParams;
	CueParams.Location = FirstPersonWatchProxyMesh
		? FirstPersonWatchProxyMesh->GetComponentLocation()
		: GetActorLocation();
	CueParams.SourceObject = this;
	CueParams.EffectCauser = this;

	ASC->ExecuteGameplayCue(EMRTags::GameplayCue::Watch::Overtime, CueParams);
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

bool AEMRPlayerCharacter::TryHandleUltrasoundSliderSelect(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Confirm)
    {
        return false;
    }

    if (!GetWorld() || !Camera)
    {
        return false;
    }

    AEMRUltrasoundMachine* Machine = ActiveUltrasoundMachine.Get();
    if (!Machine)
    {
        return false;
    }

    const FVector TraceStart = Camera->GetComponentLocation();
    const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * WorldWidgetInteractionDistance);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(UltrasoundSliderSelectTrace), false, this);
    QueryParams.AddIgnoredActor(this);

    TArray<FHitResult> HitResults;
    const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, WorldWidgetInteractionTraceChannel, QueryParams);
    if (!bHit || HitResults.IsEmpty())
    {
        return false;
    }

    for (const FHitResult& Hit : HitResults)
    {
        const UPrimitiveComponent* HitComponent = Hit.GetComponent();
        const int32 SliderIndex = Machine->GetSliderKnobIndexForComponent(HitComponent);
        UE_LOG(LogTemp, Log, TEXT("[UltrasoundSliderSelect] Hit component=%s actor=%s sliderIndex=%d dist=%.1f"),
            *GetNameSafe(HitComponent),
            *GetNameSafe(Hit.GetActor()),
            SliderIndex,
            Hit.Distance);
        if (SliderIndex != INDEX_NONE)
        {
            UE_LOG(LogTemp, Log, TEXT("[UltrasoundSliderSelect] Sending slider select to server player=%s machine=%s sliderIndex=%d"),
                *GetNameSafe(this),
                *GetNameSafe(Machine),
                SliderIndex);
            Server_SetUltrasoundActiveSlider(Machine, SliderIndex);
            return true;
        }
    }

    return false;
}

bool AEMRPlayerCharacter::TryHandleCTScanButtonSelect(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Confirm)
    {
        return false;
    }

    if (!GetWorld() || !Camera)
    {
        return false;
    }

    AEMRCTScanMachine* Machine = ActiveCTScanMachine.Get();
    if (!Machine)
    {
        return false;
    }

    const FVector TraceStart = Camera->GetComponentLocation();
    const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * WorldWidgetInteractionDistance);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CTScanButtonSelectTrace), false, this);
    QueryParams.AddIgnoredActor(this);

    TArray<FHitResult> HitResults;
    const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, WorldWidgetInteractionTraceChannel, QueryParams);
    if (!bHit || HitResults.IsEmpty())
    {
        return false;
    }

    for (const FHitResult& Hit : HitResults)
    {
        const UPrimitiveComponent* HitComponent = Hit.GetComponent();
        const int32 ButtonIndex = Machine->GetButtonIndexForComponent(HitComponent);
        if (ButtonIndex != INDEX_NONE)
        {
            Server_HandleCTScanButtonPressed(Machine, ButtonIndex);
            return true;
        }
    }

    return false;
}

bool AEMRPlayerCharacter::TryHandleIVStandConfirm(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Confirm)
    {
        return false;
    }

    if (!ActiveIVStand.IsValid())
    {
        return false;
    }

    Server_HandleIVStandConfirm(ActiveIVStand.Get());
    return true;
}

bool AEMRPlayerCharacter::TryHandleOxygenMaskCancelInput(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Cancel)
    {
        return false;
    }

    AActor* CarriedActor = FindCarriedActor();
    AEMROxygenMask* Mask = CarriedActor ? Cast<AEMROxygenMask>(CarriedActor) : nullptr;
    if (!Mask || Mask->IsMaskAttached())
    {
        return false;
    }

    Server_RequestOxygenMaskReturn(Mask);
    return true;
}

bool AEMRPlayerCharacter::TryHandleItemDispenserButtonSelect(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Confirm)
    {
        return false;
    }

    if (!GetWorld() || !Camera)
    {
        return false;
    }

    const FVector TraceStart = Camera->GetComponentLocation();
    const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * WorldWidgetInteractionDistance);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ItemDispenserButtonSelectTrace), false, this);
    QueryParams.AddIgnoredActor(this);

    TArray<FHitResult> HitResults;
    const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, WorldWidgetInteractionTraceChannel, QueryParams);
    if (!bHit || HitResults.IsEmpty())
    {
        return false;
    }

    for (const FHitResult& Hit : HitResults)
    {
        const UPrimitiveComponent* HitComponent = Hit.GetComponent();
        if (!HitComponent)
        {
            continue;
        }

        AEMRItemDispenser* Dispenser = Cast<AEMRItemDispenser>(HitComponent->GetOwner());
        if (!Dispenser)
        {
            continue;
        }

        int32 Digit = 0;
        if (Dispenser->GetDigitForComponent(HitComponent, Digit))
        {
            Server_HandleItemDispenserButtonPressed(Dispenser, EEMRItemDispenserButtonType::Digit, Digit);
            return true;
        }

        if (Dispenser->IsConfirmButtonComponent(HitComponent))
        {
            Server_HandleItemDispenserButtonPressed(Dispenser, EEMRItemDispenserButtonType::Confirm, 0);
            return true;
        }

        if (Dispenser->IsResetButtonComponent(HitComponent))
        {
            Server_HandleItemDispenserButtonPressed(Dispenser, EEMRItemDispenserButtonType::Reset, 0);
            return true;
        }

        if (Dispenser->IsIncreaseButtonComponent(HitComponent))
        {
            Server_HandleItemDispenserButtonPressed(Dispenser, EEMRItemDispenserButtonType::Increase, 0);
            return true;
        }

        if (Dispenser->IsDecreaseButtonComponent(HitComponent))
        {
            Server_HandleItemDispenserButtonPressed(Dispenser, EEMRItemDispenserButtonType::Decrease, 0);
            return true;
        }
    }

    return false;
}

bool AEMRPlayerCharacter::TryHandleLabAnalyzerButtonSelect(EAbilityInputID AbilityInputID)
{
    if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Confirm)
    {
        return false;
    }

    if (!ActiveLabAnalyzerMachine.IsValid())
    {
        return false;
    }

    if (!GetWorld() || !Camera)
    {
        return false;
    }

    EMR_LAB_LOG(Log, "LabAnalyzer confirm input trace");
    const FVector TraceStart = Camera->GetComponentLocation();
    const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * WorldWidgetInteractionDistance);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LabAnalyzerButtonSelectTrace), false, this);
    QueryParams.AddIgnoredActor(this);

    TArray<FHitResult> HitResults;
    const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, WorldWidgetInteractionTraceChannel, QueryParams);
    if (!bHit || HitResults.IsEmpty())
    {
        EMR_LAB_LOG(Log, "LabAnalyzer trace miss");
        return false;
    }

    for (const FHitResult& Hit : HitResults)
    {
        const UPrimitiveComponent* HitComponent = Hit.GetComponent();
        if (!HitComponent)
        {
            continue;
        }

        AEMRLabAnalyzerMachine* Machine = ResolveLabAnalyzerFromHit(HitComponent);
        if (!Machine)
        {
            continue;
        }

        if (Machine != ActiveLabAnalyzerMachine.Get())
        {
            continue;
        }

        EMR_LAB_LOG(Log, "LabAnalyzer trace hit %s", *GetNameSafe(HitComponent));

        if (Machine->IsStartButtonComponent(HitComponent))
        {
            Server_HandleLabAnalyzerStartPressed(Machine);
            return true;
        }

        if (Machine->IsLidComponent(HitComponent))
        {
            Server_HandleLabAnalyzerLidPressed(Machine);
            return true;
        }

        FGameplayTag TestTag;
        if (Machine->GetTestTagForComponent(HitComponent, TestTag))
        {
            Server_HandleLabAnalyzerTestButtonPressed(Machine, TestTag);
            return true;
        }
    }

    return false;
}

bool AEMRPlayerCharacter::TryHandleWorldWidgetClick(EAbilityInputID AbilityInputID)
{
        const UEnum* ChannelEnum = StaticEnum<ECollisionChannel>();
        const FString ChannelName = ChannelEnum
                ? ChannelEnum->GetNameStringByValue(static_cast<int64>(WorldWidgetInteractionTraceChannel))
                : FString::Printf(TEXT("%d"), static_cast<int32>(WorldWidgetInteractionTraceChannel));
        UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] Enter player=%s local=%d input=%d channel=%s distance=%.1f"),
                *GetNameSafe(this),
                IsLocallyControlled(),
                static_cast<int32>(AbilityInputID),
                *ChannelName,
                WorldWidgetInteractionDistance);
        if (!IsLocallyControlled() || AbilityInputID != EAbilityInputID::Confirm)
        {
                UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] Early-out: local=%d input=%d"),
                        IsLocallyControlled(), static_cast<int32>(AbilityInputID));
                return false;
        }

        if (!GetWorld() || !Camera || !WorldWidgetInteraction)
        {
                UE_LOG(LogTemp, Warning, TEXT("[WorldWidgetClick] Early-out: world=%s camera=%s widgetInteraction=%s"),
                        GetWorld() ? TEXT("ok") : TEXT("null"),
                        *GetNameSafe(Camera),
                        *GetNameSafe(WorldWidgetInteraction));
                return false;
        }

        const FVector TraceStart = Camera->GetComponentLocation();
        const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * WorldWidgetInteractionDistance);
        UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] Trace start=%s end=%s"),
                *TraceStart.ToCompactString(), *TraceEnd.ToCompactString());
        FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WorldWidgetInteractTrace), false, this);
        QueryParams.AddIgnoredActor(this);

        TArray<FHitResult> HitResults;
        const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, WorldWidgetInteractionTraceChannel, QueryParams);
        UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] Trace result hit=%d count=%d"),
                bHit, HitResults.Num());
        if (!bHit || HitResults.Num() == 0)
        {
                UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] Trace miss"));
                return false;
        }

        for (const FHitResult& Hit : HitResults)
        {
                UPrimitiveComponent* HitComponent = Hit.GetComponent();
                const UWidgetComponent* HitWidget = Cast<UWidgetComponent>(HitComponent);
                const ECollisionEnabled::Type CollisionEnabled = HitComponent ? HitComponent->GetCollisionEnabled() : ECollisionEnabled::NoCollision;
                const ECollisionResponse Response = HitComponent
                        ? HitComponent->GetCollisionResponseToChannel(WorldWidgetInteractionTraceChannel)
                        : ECR_Ignore;
                UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] Hit component=%s actor=%s dist=%.1f widget=%d collision=%d response=%d visible=%d hidden=%d"),
                        *GetNameSafe(HitComponent),
                        *GetNameSafe(Hit.GetActor()),
                        Hit.Distance,
                        HitWidget != nullptr,
                        static_cast<int32>(CollisionEnabled),
                        static_cast<int32>(Response),
                        HitComponent ? HitComponent->IsVisible() : 0,
                        HitComponent ? HitComponent->bHiddenInGame : 0);
                if (HitWidget)
                {
                        UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] Widget class=%s owner=%s"),
                                *GetNameSafe(HitWidget->GetWidgetClass()),
                                *GetNameSafe(HitWidget->GetOwner()));
                }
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
                UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] No widget component found in hits"));
                return false;
        }

        UE_LOG(LogTemp, Log, TEXT("[WorldWidgetClick] Best widget hit component=%s dist=%.1f"),
                *GetNameSafe(BestWidgetHit->GetComponent()), BestWidgetHit->Distance);

        const bool bWasActive = WorldWidgetInteraction->IsActive();
        const bool bWasHitTesting = WorldWidgetInteraction->bEnableHitTesting;
        const EWidgetInteractionSource PreviousSource = WorldWidgetInteraction->InteractionSource;
        WorldWidgetInteraction->SetActive(true);
        WorldWidgetInteraction->bEnableHitTesting = true;
        WorldWidgetInteraction->InteractionSource = EWidgetInteractionSource::Custom;
        WorldWidgetInteraction->SetCustomHitResult(*BestWidgetHit);
        WorldWidgetInteraction->PressPointerKey(EKeys::LeftMouseButton);
        WorldWidgetInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
        WorldWidgetInteraction->InteractionSource = PreviousSource;
        WorldWidgetInteraction->bEnableHitTesting = bWasHitTesting;
        WorldWidgetInteraction->SetActive(bWasActive);
        UE_LOG(LogTemp, Warning, TEXT("[WorldWidgetClick] Clicked widget component %s (%s)"),
                *GetNameSafe(BestWidgetHit->GetComponent()), *GetName());
        return true;
}

bool AEMRPlayerCharacter::HasWorldWidgetUnderCrosshair(FHitResult& OutHit) const
{
    OutHit = FHitResult();

    if (!IsLocallyControlled() || !GetWorld() || !Camera || !WorldWidgetInteraction)
    {
        return false;
    }

    const FVector TraceStart = Camera->GetComponentLocation();
    const FVector TraceEnd = TraceStart + (Camera->GetForwardVector() * WorldWidgetInteractionDistance);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WorldWidgetDetectTrace), false, this);
    QueryParams.AddIgnoredActor(this);

    TArray<FHitResult> HitResults;
    const bool bHit = GetWorld()->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, WorldWidgetInteractionTraceChannel, QueryParams);
    if (!bHit || HitResults.IsEmpty())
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

    OutHit = *BestWidgetHit;
    return true;
}

bool AEMRPlayerCharacter::FindBestItemHit(const FVector& ViewLocation, const FVector& ViewDirection, FHitResult& OutBestHit) const
{
    OutBestHit = FHitResult();

    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    float TraceRadius = 30.f;
    float TraceDistance = 900.f;
    float MaxInteractAngle = 25.f;
    if (InteractableDetectionComponent)
    {
        TraceRadius = InteractableDetectionComponent->TraceRadius;
        TraceDistance = InteractableDetectionComponent->TraceDistance;
        MaxInteractAngle = InteractableDetectionComponent->MaxInteractAngle;
    }

    const FVector SafeViewDirection = ViewDirection.GetSafeNormal();
    if (SafeViewDirection.IsNearlyZero())
    {
        return false;
    }

    const FVector TraceEnd = ViewLocation + (SafeViewDirection * TraceDistance);
    FCollisionShape SphereShape = FCollisionShape::MakeSphere(TraceRadius);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ConfirmItemTrace), false, this);
    QueryParams.AddIgnoredActor(this);

    TArray<FHitResult> HitResults;
    const bool bHit = World->SweepMultiByChannel(HitResults, ViewLocation, TraceEnd, FQuat::Identity, ECC_Visibility, SphereShape, QueryParams);
    if (!bHit)
    {
        return false;
    }

    float BestScore = -1.f;
    AActor* ClosestHitActor = nullptr;
    float ClosestHitDistance = TNumericLimits<float>::Max();
    for (const FHitResult& Hit : HitResults)
    {
        AActor* HitActor = Hit.GetActor();
        if (!HitActor || !IsItemActor(HitActor))
        {
            if (HitActor && Hit.Distance < ClosestHitDistance)
            {
                ClosestHitDistance = Hit.Distance;
                ClosestHitActor = HitActor;
            }
            continue;
        }

        UEMRCarryableComponent* Carryable = HitActor->FindComponentByClass<UEMRCarryableComponent>();
        if (!Carryable || Carryable->IsCarried())
        {
            continue;
        }

          const bool bIsPatient = HitActor->IsA(AEMRPatient::StaticClass());
          if (!bIsPatient)
          {
              if (!HitActor->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
              {
                  continue;
              }

              if (!IEMRInteractableInterface::Execute_IsInteractableEnabled(HitActor))
              {
                  continue;
              }
          }

        const FVector DirectionToHit = (Hit.ImpactPoint - ViewLocation).GetSafeNormal();
        const float Dot = FVector::DotProduct(DirectionToHit, SafeViewDirection);
        const float ClampedDot = FMath::Clamp(Dot, -1.f, 1.f);
        const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(ClampedDot));

        if (AngleDegrees > MaxInteractAngle)
        {
            continue;
        }

        const float Distance = Hit.Distance;
        const float Score = (1.f - (AngleDegrees / MaxInteractAngle)) + (TraceDistance - Distance);
        if (Score > BestScore)
        {
            BestScore = Score;
            OutBestHit = Hit;
        }
    }

    if (BestScore >= 0.f)
    {
        return true;
    }

    if (ClosestHitActor)
    {
        TArray<AActor*> AttachedActors;
        ClosestHitActor->GetAttachedActors(AttachedActors);

        float BestAttachedScore = -1.f;
        FHitResult BestAttachedHit;

        for (AActor* Attached : AttachedActors)
        {
            if (!Attached || !IsItemActor(Attached))
            {
                continue;
            }

            UEMRCarryableComponent* Carryable = Attached->FindComponentByClass<UEMRCarryableComponent>();
            if (!Carryable || Carryable->IsCarried())
            {
                continue;
            }

            if (!Attached->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
            {
                continue;
            }

            if (!IEMRInteractableInterface::Execute_IsInteractableEnabled(Attached))
            {
                continue;
            }

            const FVector ItemLocation = Attached->GetActorLocation();
            const FVector DirectionToHit = (ItemLocation - ViewLocation).GetSafeNormal();
            const float Dot = FVector::DotProduct(DirectionToHit, SafeViewDirection);
            const float ClampedDot = FMath::Clamp(Dot, -1.f, 1.f);
            const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(ClampedDot));
            if (AngleDegrees > MaxInteractAngle)
            {
                continue;
            }

            const float Distance = FVector::Dist(ViewLocation, ItemLocation);
            const float Score = (1.f - (AngleDegrees / MaxInteractAngle)) + (TraceDistance - Distance);
            if (Score > BestAttachedScore)
            {
                BestAttachedScore = Score;
                UPrimitiveComponent* RootPrimitive = Cast<UPrimitiveComponent>(Attached->GetRootComponent());
                BestAttachedHit = FHitResult(Attached, RootPrimitive, ItemLocation, FVector::ZeroVector);
                BestAttachedHit.Distance = Distance;
                BestAttachedHit.Location = ItemLocation;
                BestAttachedHit.ImpactPoint = ItemLocation;
                BestAttachedHit.bBlockingHit = true;
            }
        }

        if (BestAttachedScore >= 0.f)
        {
            OutBestHit = BestAttachedHit;
            return true;
        }
    }

    return false;
}

bool AEMRPlayerCharacter::FindBestUsableTargetHit(const FVector& ViewLocation, const FVector& ViewDirection, const AActor* CarriedActor, FHitResult& OutBestHit) const
{
    OutBestHit = FHitResult();

    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    float TraceRadius = 30.f;
    float TraceDistance = 900.f;
    float MaxInteractAngle = 25.f;
    if (InteractableDetectionComponent)
    {
        TraceRadius = InteractableDetectionComponent->TraceRadius;
        TraceDistance = InteractableDetectionComponent->TraceDistance;
        MaxInteractAngle = InteractableDetectionComponent->MaxInteractAngle;
    }

    const FVector SafeViewDirection = ViewDirection.GetSafeNormal();
    if (SafeViewDirection.IsNearlyZero())
    {
        return false;
    }

    FHitResult PatientHit;
    bool bHasPatientHit = false;
    {
        const FVector TraceStart = ViewLocation;
        const FVector TraceEnd = TraceStart + (SafeViewDirection * TraceDistance);
        FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ConfirmUseTargetTracePatient), false, this);
        QueryParams.AddIgnoredActor(this);
        if (CarriedActor)
        {
            QueryParams.AddIgnoredActor(CarriedActor);
        }

        if (World->LineTraceSingleByChannel(PatientHit, TraceStart, TraceEnd, ECC_Patient, QueryParams))
        {
            if (AActor* HitActor = PatientHit.GetActor())
            {
                if (HitActor->IsA(AEMRPatient::StaticClass()))
                {
                    const FVector DirectionToHit = (PatientHit.ImpactPoint - ViewLocation).GetSafeNormal();
                    const float Dot = FVector::DotProduct(DirectionToHit, SafeViewDirection);
                    const float ClampedDot = FMath::Clamp(Dot, -1.f, 1.f);
                    const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(ClampedDot));
                    if (AngleDegrees <= MaxInteractAngle)
                    {
                        bHasPatientHit = true;
                    }
                }
            }
        }
    }

    const FVector TraceEnd = ViewLocation + (SafeViewDirection * TraceDistance);
    FCollisionShape SphereShape = FCollisionShape::MakeSphere(TraceRadius);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ConfirmUseTargetTrace), false, this);
    QueryParams.AddIgnoredActor(this);
    if (CarriedActor)
    {
        QueryParams.AddIgnoredActor(CarriedActor);
    }
    if (Cast<AEMRLabAnalyzerTube>(CarriedActor))
    {
        // When carrying a lab tube, ignore other tubes so we can hit the machine behind them.
        for (TActorIterator<AEMRLabAnalyzerTube> It(World); It; ++It)
        {
            QueryParams.AddIgnoredActor(*It);
        }
    }

    TArray<FHitResult> HitResults;
    const bool bHit = World->SweepMultiByChannel(HitResults, ViewLocation, TraceEnd, FQuat::Identity, ECC_Visibility, SphereShape, QueryParams);
    if (!bHit)
    {
        return false;
    }

    float BestScore = -1.f;
    for (const FHitResult& Hit : HitResults)
    {
        AActor* HitActor = Hit.GetActor();
        if (!HitActor || IsItemActor(HitActor))
        {
            continue;
        }

        if (!HitActor->GetClass()->ImplementsInterface(UEMRInteractableInterface::StaticClass()))
        {
            continue;
        }

        if (!IEMRInteractableInterface::Execute_IsInteractableEnabled(HitActor))
        {
            continue;
        }

        const FVector DirectionToHit = (Hit.ImpactPoint - ViewLocation).GetSafeNormal();
        const float Dot = FVector::DotProduct(DirectionToHit, SafeViewDirection);
        const float ClampedDot = FMath::Clamp(Dot, -1.f, 1.f);
        const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(ClampedDot));

        if (AngleDegrees > MaxInteractAngle)
        {
            continue;
        }

        const float Distance = Hit.Distance;
        const float Score = (1.f - (AngleDegrees / MaxInteractAngle)) + (TraceDistance - Distance);
      if (Score > BestScore)
      {
          BestScore = Score;
          OutBestHit = Hit;
      }
    }

      if (bHasPatientHit)
      {
          if (BestScore < 0.f || PatientHit.Distance <= OutBestHit.Distance)
          {
              OutBestHit = PatientHit;
              return true;
          }
      }

      return BestScore >= 0.f;
}

bool AEMRPlayerCharacter::IsItemActor(const AActor* Actor) const
{
    return Actor && Actor->FindComponentByClass<UEMRCarryableComponent>() != nullptr;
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

    const TArray<FGameplayAbilitySpec>& GrantedAbilities = ASC->GetActivatableAbilities();
    UE_LOG(LogTemp, Log, TEXT("[XRayFlow] AbilityList ServerGrant player=%s count=%d netmode=%s"),
        *GetNameSafe(this), GrantedAbilities.Num(), GetNetModeLabel(GetNetMode()));
    for (int32 i = 0; i < GrantedAbilities.Num(); ++i)
    {
        const FGameplayAbilitySpec& Spec = GrantedAbilities[i];
        if (Spec.Ability)
        {
            UE_LOG(LogTemp, Log, TEXT("[XRayFlow] AbilityList ServerGrant [%d] %s (Handle=%ls Active=%s)"),
                i,
                *Spec.Ability->GetName(),
                *Spec.Handle.ToString(),
                Spec.IsActive() ? TEXT("YES") : TEXT("NO"));

            if (const UEMRGameplayAbility_PerformXRay* XRayAbility = Cast<UEMRGameplayAbility_PerformXRay>(Spec.Ability))
            {
                XRayAbility->LogAbilityTriggers(TEXT("ServerGrant"));
            }
        }
    }
}
