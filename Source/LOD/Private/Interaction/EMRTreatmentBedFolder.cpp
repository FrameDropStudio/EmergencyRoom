#include "Interaction/EMRTreatmentBedFolder.h"

#include "Components/WidgetComponent.h"
#include "Blueprint/UserWidget.h"
#include "Net/UnrealNetwork.h"
#include "UI/Machines/Triage/EMRTriagePatientCard.h"
#include "UI/Patient/EMRPatientUIController.h"
#include "Interaction/EMRFixedPlacementComponent.h"
#include "Interaction/EMRInteractableComponent.h"
#include "Interaction/EMRCarryableComponent.h"
#include "GAS/EMRTags.h"
#include "Components/StaticMeshComponent.h"

AEMRTreatmentBedFolder::AEMRTreatmentBedFolder()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	PatientCardWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("PatientCardWidget"));
	PatientCardWidgetComponent->SetupAttachment(GetRootComponent());
	PatientCardWidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	PatientCardWidgetComponent->SetDrawAtDesiredSize(true);
	PatientCardWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PatientCardWidgetComponent->SetVisibility(false);
	PatientCardWidgetComponent->SetHiddenInGame(true);

	FixedPlacementComponent = CreateDefaultSubobject<UEMRFixedPlacementComponent>(TEXT("FixedPlacementComponent"));
}

void AEMRTreatmentBedFolder::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AEMRTreatmentBedFolder, AssignedPatient);
}

void AEMRTreatmentBedFolder::BeginPlay()
{
	Super::BeginPlay();

	if (UEMRInteractableComponent* Interactable = FindComponentByClass<UEMRInteractableComponent>())
	{
		Interactable->SetInteractionEventTag(EMRTags::Event::Item::Pick);
	}

	if (UEMRCarryableComponent* Carryable = GetCarryableComponent())
	{
		Carryable->SetPlaceObjectEventTag(EMRTags::Event::Item::Place);
		Carryable->SetLockedInPlace(true);
	}

	RefreshPatientCardWidget();
}

void AEMRTreatmentBedFolder::SetAssignedPatient(AEMRPatient* Patient)
{
	if (!HasAuthority())
	{
		return;
	}

	AssignedPatient = Patient;
	RefreshPatientCardWidget();
}

void AEMRTreatmentBedFolder::ClearAssignedPatient()
{
	if (!HasAuthority())
	{
		return;
	}

	AssignedPatient = nullptr;
	RefreshPatientCardWidget();
}

void AEMRTreatmentBedFolder::SetAnchorTransform(const FTransform& InTransform)
{
	if (!HasAuthority())
	{
		return;
	}

	if (FixedPlacementComponent)
	{
		FixedPlacementComponent->SetAnchorTransform(InTransform);
	}
}

void AEMRTreatmentBedFolder::ReturnToAnchor()
{
	if (!HasAuthority())
	{
		return;
	}

	if (!FixedPlacementComponent || !FixedPlacementComponent->HasAnchor())
	{
		return;
	}

	const FTransform AnchorTransform = FixedPlacementComponent->GetAnchorTransform();

	if (UEMRCarryableComponent* Carryable = GetCarryableComponent())
	{
		Carryable->DropAtLocation(AnchorTransform.GetLocation());
		Carryable->SetLockedInPlace(true);
	}

	SetActorRotation(AnchorTransform.GetRotation());
}

void AEMRTreatmentBedFolder::OnRep_AssignedPatient()
{
	RefreshPatientCardWidget();
}

void AEMRTreatmentBedFolder::RefreshPatientCardWidget()
{
	if (!PatientCardWidgetComponent)
	{
		return;
	}

	const bool bHasPatient = (AssignedPatient != nullptr);
	SetFolderEnabled(bHasPatient);

	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (!bHasPatient)
	{
		if (PatientCardUIController)
		{
			PatientCardUIController->StopMonitoring();
			PatientCardUIController = nullptr;
		}

		if (UEMRTriagePatientCard* CardWidget = ResolvePatientCardWidget())
		{
			CardWidget->ResetCard();
		}

		CachedPatientCardPatient.Reset();
		return;
	}

	UEMRTriagePatientCard* CardWidget = ResolvePatientCardWidget();
	if (!CardWidget)
	{
		return;
	}

	if (CachedPatientCardPatient.Get() == AssignedPatient && PatientCardUIController)
	{
		return;
	}

	if (PatientCardUIController)
	{
		PatientCardUIController->StopMonitoring();
	}

	PatientCardUIController = NewObject<UEMRPatientUIController>(this);
	if (!PatientCardUIController)
	{
		return;
	}

	PatientCardUIController->BindToPatient(AssignedPatient);
	CardWidget->InitializeCard(AssignedPatient, PatientCardUIController);
	CachedPatientCardPatient = AssignedPatient;
}

UEMRTriagePatientCard* AEMRTreatmentBedFolder::ResolvePatientCardWidget()
{
	if (CachedPatientCardWidget.IsValid())
	{
		return CachedPatientCardWidget.Get();
	}

	if (!PatientCardWidgetComponent)
	{
		return nullptr;
	}

	if (PatientCardWidgetClass && PatientCardWidgetComponent->GetWidgetClass() != PatientCardWidgetClass)
	{
		PatientCardWidgetComponent->SetWidgetClass(PatientCardWidgetClass);
	}

	if (!PatientCardWidgetComponent->GetUserWidgetObject())
	{
		PatientCardWidgetComponent->InitWidget();
	}

	UUserWidget* UserWidget = PatientCardWidgetComponent->GetUserWidgetObject();
	if (!UserWidget)
	{
		return nullptr;
	}

	UEMRTriagePatientCard* CardWidget = Cast<UEMRTriagePatientCard>(UserWidget);
	if (!CardWidget)
	{
		return nullptr;
	}

	CachedPatientCardWidget = CardWidget;
	return CardWidget;
}

void AEMRTreatmentBedFolder::SetFolderEnabled(bool bEnabled)
{
	if (PatientCardWidgetComponent)
	{
		PatientCardWidgetComponent->SetHiddenInGame(!bEnabled);
		PatientCardWidgetComponent->SetVisibility(bEnabled);
	}

	if (UEMRInteractableComponent* Interactable = FindComponentByClass<UEMRInteractableComponent>())
	{
		Interactable->SetEnabled(bEnabled);
	}
}

bool AEMRTreatmentBedFolder::GetFirstPersonCarryWidgetSettings_Implementation(FEMRFirstPersonCarryWidgetSettings& OutSettings) const
{
	TSubclassOf<UUserWidget> WidgetClass = PatientCardWidgetClass;
	if (!WidgetClass && PatientCardWidgetComponent)
	{
		WidgetClass = PatientCardWidgetComponent->GetWidgetClass();
	}

	if (!WidgetClass)
	{
		return false;
	}

	OutSettings.WidgetClass = WidgetClass;
	OutSettings.bDrawAtDesiredSize = true;
	OutSettings.bShouldShow = AssignedPatient != nullptr;

	const UStaticMeshComponent* MeshComponent = FindComponentByClass<UStaticMeshComponent>();
	const FTransform BaseTransform = MeshComponent ? MeshComponent->GetComponentTransform() : GetActorTransform();
	OutSettings.RelativeTransform = PatientCardWidgetComponent
		? PatientCardWidgetComponent->GetComponentTransform().GetRelativeTransform(BaseTransform)
		: FTransform::Identity;

	return true;
}

void AEMRTreatmentBedFolder::UpdateFirstPersonCarryWidget_Implementation(UUserWidget* Widget)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	UEMRTriagePatientCard* CardWidget = Cast<UEMRTriagePatientCard>(Widget);
	if (!CardWidget)
	{
		return;
	}

	const bool bHasPatient = AssignedPatient != nullptr;
	if (!bHasPatient)
	{
		CardWidget->ResetCard();
		if (FirstPersonPatientCardUIController)
		{
			FirstPersonPatientCardUIController->StopMonitoring();
			FirstPersonPatientCardUIController = nullptr;
		}
		FirstPersonCachedPatient.Reset();
		return;
	}

	if (FirstPersonCachedPatient.Get() == AssignedPatient && FirstPersonPatientCardUIController)
	{
		return;
	}

	if (FirstPersonPatientCardUIController)
	{
		FirstPersonPatientCardUIController->StopMonitoring();
	}

	FirstPersonPatientCardUIController = NewObject<UEMRPatientUIController>(this);
	if (!FirstPersonPatientCardUIController)
	{
		return;
	}

	FirstPersonPatientCardUIController->BindToPatient(AssignedPatient);
	CardWidget->InitializeCard(AssignedPatient, FirstPersonPatientCardUIController);
	FirstPersonCachedPatient = AssignedPatient;
}

void AEMRTreatmentBedFolder::ResetFirstPersonCarryWidget_Implementation(UUserWidget* Widget)
{
	if (UEMRTriagePatientCard* CardWidget = Cast<UEMRTriagePatientCard>(Widget))
	{
		CardWidget->ResetCard();
	}

	if (FirstPersonPatientCardUIController)
	{
		FirstPersonPatientCardUIController->StopMonitoring();
		FirstPersonPatientCardUIController = nullptr;
	}

	FirstPersonCachedPatient.Reset();
}
