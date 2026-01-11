#include "Interaction/EMRTriageComputerActor.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "UI/Machines/Triage/EMRCommonTriageMainWidget.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

AEMRTriageComputerActor::AEMRTriageComputerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	ComputerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ComputerMesh"));
	ComputerMesh->SetupAttachment(Root);
	ComputerMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ComputerMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	ComputerMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	SeatPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("SeatPoint"));
	SeatPoint->SetupAttachment(Root);
	SeatPoint->SetArrowColor(FLinearColor::Blue);
	SeatPoint->bIsScreenSizeScaled = true;

	ExitPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("ExitPoint"));
	ExitPoint->SetupAttachment(Root);
	ExitPoint->SetArrowColor(FLinearColor::Green);
	ExitPoint->bIsScreenSizeScaled = true;
	ExitPoint->SetRelativeLocation(FVector(0.0f, 75.0f, 0.0f));

	InteractableComponent = CreateDefaultSubobject<UEMRInteractableComponent>(TEXT("InteractableComponent"));
	if (InteractableComponent)
	{
		InteractableComponent->SetDisplayName(FText::FromString(TEXT("Triage Computer")));
		InteractableComponent->SetInteractionEventTag(EMRTags::Abilities::TriageComputerInteract);
	}

	TriageWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("TriageWidget"));
	TriageWidgetComponent->SetupAttachment(ComputerMesh);
	TriageWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	TriageWidgetComponent->SetDrawAtDesiredSize(true);
	TriageWidgetComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriageWidgetComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriageWidgetComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	TriageWidgetComponent->SetGenerateOverlapEvents(false);
}

void AEMRTriageComputerActor::BeginPlay()
{
	Super::BeginPlay();

	InitializeWidgetComponent();
	RefreshWidgetOwner();
	BindWidgetExitHandler();
	BindToRunPhase();
	UpdateInteractionState();
}

void AEMRTriageComputerActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindFromRunPhase();

	if (HasAuthority() && SeatedPlayerState)
	{
		if (AEMRPlayerCharacter* PlayerCharacter = Cast<AEMRPlayerCharacter>(SeatedPlayerState->GetPawn()))
		{
			UnseatPlayer(PlayerCharacter);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AEMRTriageComputerActor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AEMRTriageComputerActor, SeatedPlayerState);
}

bool AEMRTriageComputerActor::IsOccupied() const
{
	return SeatedPlayerState != nullptr;
}

USceneComponent* AEMRTriageComputerActor::GetSeatPointComponent() const
{
	return SeatPoint;
}

FTransform AEMRTriageComputerActor::GetExitTransform() const
{
	return ExitPoint ? ExitPoint->GetComponentTransform() : GetActorTransform();
}

FGameplayEventData AEMRTriageComputerActor::GetInteractionEventData_Implementation(AActor* InterActor) const
{
	return InteractableComponent ? InteractableComponent->BuildInteractionEventData(InterActor) : FGameplayEventData();
}

FText AEMRTriageComputerActor::GetInteractableDisplayName_Implementation() const
{
	return InteractableComponent ? InteractableComponent->GetDisplayName() : FText::FromString(GetName());
}

bool AEMRTriageComputerActor::IsInteractableEnabled_Implementation() const
{
	return InteractableComponent ? InteractableComponent->IsEnabled() : true;
}

void AEMRTriageComputerActor::Server_RequestSeat_Implementation(AEMRPlayerCharacter* PlayerCharacter)
{
	if (!HasAuthority() || !PlayerCharacter)
	{
		return;
	}

	const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
	if (!RunGS && GetWorld())
	{
		RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>();
	}

	if (!RunGS || RunGS->GetRunPhase() != EER_RunPhase::InNightShift)
	{
		return;
	}

	AEMRPlayerState* PlayerState = PlayerCharacter->GetPlayerState<AEMRPlayerState>();
	if (!PlayerState)
	{
		return;
	}

	if (SeatedPlayerState && SeatedPlayerState != PlayerState)
	{
		return;
	}

	if (SeatedPlayerState == PlayerState)
	{
		return;
	}

	SeatPlayer(PlayerCharacter);
}

void AEMRTriageComputerActor::Server_RequestUnseat_Implementation(AEMRPlayerCharacter* PlayerCharacter)
{
	if (!HasAuthority() || !PlayerCharacter)
	{
		return;
	}

	AEMRPlayerState* PlayerState = PlayerCharacter->GetPlayerState<AEMRPlayerState>();
	if (!PlayerState || SeatedPlayerState != PlayerState)
	{
		return;
	}

	UnseatPlayer(PlayerCharacter);
}

void AEMRTriageComputerActor::InitializeWidgetComponent()
{
	if (!TriageWidgetComponent)
	{
		return;
	}
	
	if (bOverrideTriageWidgetTransform)
	{
		TriageWidgetComponent->SetRelativeTransform(TriageWidgetRelativeTransform);
	}

	TriageWidgetComponent->InitWidget();
}


void AEMRTriageComputerActor::RefreshWidgetOwner()
{
	if (!TriageWidgetComponent)
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	TriageWidgetComponent->SetOwnerPlayer(PlayerController->GetLocalPlayer());
	TriageWidgetComponent->InitWidget();
}

void AEMRTriageComputerActor::BindWidgetExitHandler()
{
	if (!TriageWidgetComponent)
	{
		return;
	}

	UEMRCommonTriageMainWidget* TriageWidget = Cast<UEMRCommonTriageMainWidget>(TriageWidgetComponent->GetWidget());
	if (!TriageWidget)
	{
		return;
	}

	TriageWidget->OnTriageExitRequested.RemoveAll(this);
	TriageWidget->OnTriageExitRequested.AddUObject(this, &ThisClass::HandleExitRequested);
}

void AEMRTriageComputerActor::HandleExitRequested()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	AEMRPlayerCharacter* PlayerCharacter = Cast<AEMRPlayerCharacter>(PlayerController->GetPawn());
	if (!PlayerCharacter)
	{
		return;
	}

	AEMRPlayerState* PlayerState = PlayerCharacter->GetPlayerState<AEMRPlayerState>();
	if (!PlayerState || SeatedPlayerState != PlayerState)
	{
		return;
	}

	Server_RequestUnseat(PlayerCharacter);
}

void AEMRTriageComputerActor::SeatPlayer(AEMRPlayerCharacter* PlayerCharacter)
{
	if (!HasAuthority() || !PlayerCharacter)
	{
		return;
	}

	AEMRPlayerState* PlayerState = PlayerCharacter->GetPlayerState<AEMRPlayerState>();
	if (!PlayerState)
	{
		return;
	}

	USceneComponent* AttachComponent = SeatPoint ? SeatPoint : Root;
	USceneComponent* SeatTransformComponent = SeatPoint ? SeatPoint : AttachComponent;
	if (!AttachComponent || !SeatTransformComponent)
	{
		return;
	}

	const FTransform SeatTransform = SeatTransformComponent->GetComponentTransform();
	PlayerCharacter->SetActorTransform(SeatTransform, false, nullptr, ETeleportType::TeleportPhysics);
	PlayerCharacter->AttachToComponent(AttachComponent, FAttachmentTransformRules::KeepWorldTransform);

	if (AController* Controller = PlayerCharacter->GetController())
	{
		const FRotator SeatRotation = SeatTransform.GetRotation().Rotator();
		Controller->SetControlRotation(SeatRotation);

		if (APlayerController* PC = Cast<APlayerController>(Controller))
		{
			PC->ClientSetRotation(SeatRotation, true);
		}
	}

	if (UCharacterMovementComponent* MovementComponent = PlayerCharacter->GetCharacterMovement())
	{
		MovementComponent->DisableMovement();
	}

	PlayerCharacter->SetIsSeated(true);
	SeatedPlayerState = PlayerState;
	UpdateInteractionState();
}

void AEMRTriageComputerActor::UnseatPlayer(AEMRPlayerCharacter* PlayerCharacter)
{
	if (!HasAuthority() || !PlayerCharacter)
	{
		return;
	}

	PlayerCharacter->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	if (UCharacterMovementComponent* MovementComponent = PlayerCharacter->GetCharacterMovement())
	{
		MovementComponent->SetMovementMode(MOVE_Walking);
	}

	PlayerCharacter->SetIsSeated(false);
	PlayerCharacter->SetActorTransform(GetExitTransform(), false, nullptr, ETeleportType::TeleportPhysics);

	SeatedPlayerState = nullptr;
	UpdateInteractionState();
}

void AEMRTriageComputerActor::UpdateInteractionState()
{
        const AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get();
        if (!RunGS && GetWorld())
        {
                RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>();
        }

        if (HasAuthority() && SeatedPlayerState && !SeatedPlayerState->GetPawn())
        {
                SeatedPlayerState = nullptr;
        }

        const bool bInNightShift = RunGS && RunGS->GetRunPhase() == EER_RunPhase::InNightShift;

	if (InteractableComponent)
	{
		InteractableComponent->SetEnabled(bInNightShift);
	}

	if (TriageWidgetComponent)
	{
		TriageWidgetComponent->SetCollisionEnabled(bInNightShift ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}
}

void AEMRTriageComputerActor::BindToRunPhase()
{
	if (!GetWorld())
	{
		return;
	}

	if (AEMRNightShiftGameState* RunGS = GetWorld()->GetGameState<AEMRNightShiftGameState>())
	{
		CachedNightShiftGameState = RunGS;
		if (!RunPhaseHandle.IsValid())
		{
			RunPhaseHandle = RunGS->OnRunPhaseChanged().AddUObject(this, &ThisClass::HandleRunPhaseChanged);
		}

		UpdateInteractionState();
		return;
	}

	GetWorld()->GetTimerManager().ClearTimer(RunPhaseBindRetryHandle);
	GetWorld()->GetTimerManager().SetTimer(RunPhaseBindRetryHandle, this, &ThisClass::BindToRunPhase, 0.2f, false);
}

void AEMRTriageComputerActor::UnbindFromRunPhase()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RunPhaseBindRetryHandle);
	}

	if (AEMRNightShiftGameState* RunGS = CachedNightShiftGameState.Get())
	{
		if (RunPhaseHandle.IsValid())
		{
			RunGS->OnRunPhaseChanged().Remove(RunPhaseHandle);
			RunPhaseHandle.Reset();
		}
	}

	CachedNightShiftGameState.Reset();
}

void AEMRTriageComputerActor::HandleRunPhaseChanged(EER_RunPhase NewPhase, EER_RunPhase PreviousPhase)
{
	UpdateInteractionState();

	if (!HasAuthority())
	{
		return;
	}

	if (NewPhase != EER_RunPhase::InNightShift && SeatedPlayerState)
	{
		if (AEMRPlayerCharacter* PlayerCharacter = Cast<AEMRPlayerCharacter>(SeatedPlayerState->GetPawn()))
		{
			UnseatPlayer(PlayerCharacter);
		}
	}
}

void AEMRTriageComputerActor::OnRep_SeatedPlayerState()
{
	UpdateInteractionState();
}
