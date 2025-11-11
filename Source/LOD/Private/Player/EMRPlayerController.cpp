
#include "Player/EMRPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GenericTeamAgentInterface.h"
#include "EMRPlayerCharacter.h"
#include "Blueprint/UserWidget.h"
#include "Net/UnrealNetwork.h"
#include "Widgets/EMRGameplayWidget.h"
#include "Widgets/Patient/EMRPatientFolderWidget.h"
#include "Widgets/Patient/EMRPatientUIController.h"


void AEMRPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	PlayerCharacter = Cast<AEMRPlayerCharacter>(InPawn);
	if (PlayerCharacter)
	{
		PlayerCharacter->InitializeAbilitySystemComponent_Server();
		PlayerCharacter->SetGenericTeamId(TeamID);
		PlayerCharacter->GrantStartupAbilities();
		PlayerCharacter->GrantStartupEffects();
	}
}




void AEMRPlayerController::AcknowledgePossession(class APawn* InPawn)
{
	Super::AcknowledgePossession(InPawn);
	
	PlayerCharacter = Cast<AEMRPlayerCharacter>(InPawn);
	if (PlayerCharacter)
	{
		PlayerCharacter->InitializeAbilitySystemComponent_Client();
		SpawnGameplayWidget();
	}
}




void AEMRPlayerController::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	IGenericTeamAgentInterface::SetGenericTeamId(NewTeamID);
	TeamID = NewTeamID;
}




FGenericTeamId AEMRPlayerController::GetGenericTeamId() const
{
	return TeamID;
}


void AEMRPlayerController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, TeamID)
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, bWonMatch, COND_OwnerOnly, REPNOTIFY_Always)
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
	EnhancedInputComponent->BindAction(ToggleGameplayMenuInputAction, ETriggerEvent::Started, this, &AEMRPlayerController::ToggleGameplayMenu);
}


void AEMRPlayerController::MatchFinished(AActor* ViewTarget, EEMRTeam WinningTeam)
{
	if (!HasAuthority()) { return; }
	
	if (PlayerCharacter)
	{
		PlayerCharacter->DisableInput(this);	
	}

	SetViewTargetWithBlend(ViewTarget, MatchFinishedBlendTimeDuration);

	const EEMRTeam PlayerTeam = static_cast<EEMRTeam>(GetGenericTeamId().GetId());
	if (PlayerTeam == WinningTeam)
	{
		bWonMatch = true;
	}
	else
	{
		bWonMatch = false;
	}

	// To make it work on the ListenServer;
	FTimerHandle DelayHandle;
	GetWorldTimerManager().SetTimer(DelayHandle, this, &ThisClass::OnRep_bHasWonMatch, 0.1f, false);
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


void AEMRPlayerController::ShowWinLoseState()
{
	if (GameplayWidget)
	{
		GameplayWidget->ShowGameplayMenu();
	}
}


void AEMRPlayerController::ToggleShopVisibility()
{
	if (GameplayWidget)
	{
		GameplayWidget->ToggleShopVisibility();
	}
}


void AEMRPlayerController::ToggleGameplayMenu()
{
	if (GameplayWidget)
	{
		GameplayWidget->ToggleGameplayMenu();
	}
}


void AEMRPlayerController::OnRep_bHasWonMatch()
{
	UE_LOG(LogTemp, Warning, TEXT("OnRep_bHasWonMatch"))
	FString WinLoseMessage = TEXT("");
	WinLoseMessage = bWonMatch ? TEXT("You Win!") : TEXT("You Lose!");

	if (GameplayWidget)
	{
		GameplayWidget->SetGameplayMenuTitle(WinLoseMessage);	
	}

	FTimerHandle ShowWinLoseStateTimeHandle;
	GetWorldTimerManager().SetTimer(ShowWinLoseStateTimeHandle, this, &ThisClass::ShowWinLoseState, MatchFinishedBlendTimeDuration);
}


void AEMRPlayerController::OpenReceptionUI(const AEMRPatient* Patient)
{
	if (!Patient) return;

	if (CurrentPatientWidget && CurrentPatientWidget->IsInViewport())
	{
		return;
	}
	
	if (!PatientUIController)
	{
		PatientUIController = NewObject<UEMRPatientUIController>(this);
	}
	if (!PatientUIController) return;
	
	PatientUIController->BindToPatient(Patient);
	PatientUIController->StartMonitoring();

	if (!PatientFolderWidgetClass) return;
	
	CurrentPatientWidget = CreateWidget<UEMRPatientFolderWidget>(this, PatientFolderWidgetClass);
	if (CurrentPatientWidget)
	{
		CurrentPatientWidget->AddToViewport();
		CurrentPatientWidget->InitializePatientFolder(PatientUIController);
	}
}


void AEMRPlayerController::CloseReceptionUI()
{
	if (PatientUIController)
	{
		PatientUIController->StopMonitoring();
		PatientUIController = nullptr;
	}

	if (CurrentPatientWidget)
	{
		CurrentPatientWidget->RemoveFromParent();
		CurrentPatientWidget = nullptr;
	}
}
