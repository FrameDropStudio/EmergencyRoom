
#include "EMRTreatmentBed.h"

#include "Framework/EMRTreatmentSubsystem.h"
#include "AI/EMRPatient.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Net/UnrealNetwork.h"
#include "Widgets/EMRTreatmentScreenWidget.h"
#include "Widgets/Patient/EMRPatientUIController.h"


AEMRTreatmentBed::AEMRTreatmentBed()
{
    PrimaryActorTick.bCanEverTick = false;
    bReplicates = true;
	
    BedRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BedRoot"));
    SetRootComponent(BedRoot);
	
    BedMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BedMesh"));
    BedMesh->SetupAttachment(GetRootComponent());

    // Patient position marker (offset above bed)
    PatientPositionMarker = CreateDefaultSubobject<UArrowComponent>(TEXT("PatientPositionMarker"));
    PatientPositionMarker->SetupAttachment(GetRootComponent());

	TreatmentScreenComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("TreatmentScreen"));
	TreatmentScreenComponent->SetupAttachment(GetRootComponent());
	TreatmentScreenComponent->SetWidgetSpace(EWidgetSpace::World);
	TreatmentScreenComponent->SetDrawSize(FVector2D(1920.0f, 1080.0f));
}


void AEMRTreatmentBed::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AEMRTreatmentBed, CurrentPatient);
}


void AEMRTreatmentBed::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        TreatmentSubsystem = GetGameInstance()->GetSubsystem<UEMRTreatmentSubsystem>();
        if (TreatmentSubsystem)
        {
            TreatmentSubsystem->RegisterTreatmentBed(this);
        }
    }
}


void AEMRTreatmentBed::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (HasAuthority() && TreatmentSubsystem)
    {
        TreatmentSubsystem->UnregisterTreatmentBed(this);
    }

    Super::EndPlay(EndPlayReason);
}


void AEMRTreatmentBed::AssignPatient(AEMRPatient* Patient)
{
    if (!Patient || CurrentPatient)
    {
        return;
    }

    CurrentPatient = Patient;
    UE_LOG(LogTemp, Log, TEXT("[TreatmentBed] Patient %s assigned to bed"), *Patient->GetName());

	if (!PatientUIController)
	{
		PatientUIController = NewObject<UEMRPatientUIController>(this);
	}

	PatientUIController->BindToPatient(Patient);
	PatientUIController->StartMonitoring();

	UpdateScreenDisplay();
}


void AEMRTreatmentBed::ReleasePatient()
{
    if (!CurrentPatient)
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[TreatmentBed] Patient %s released from bed"), *CurrentPatient->GetName());
    CurrentPatient = nullptr;

    // Notify subsystem
    if (TreatmentSubsystem)
    {
        TreatmentSubsystem->OnBedFreed(this);
    }
}


FVector AEMRTreatmentBed::GetPatientWaitPointLocation() const
{
	return PatientPositionMarker->GetComponentLocation();
}


FRotator AEMRTreatmentBed::GetPatientWaitPointRotation() const
{
	return PatientPositionMarker->GetComponentRotation();
}


void AEMRTreatmentBed::UpdateScreenDisplay()
{
	if (!TreatmentScreenComponent || !PatientUIController) return;

	UEMRTreatmentScreenWidget* ScreenWidget = Cast<UEMRTreatmentScreenWidget>(TreatmentScreenComponent->GetWidget());

	if (!ScreenWidget && TreatmentScreenWidgetClass)
	{
		TreatmentScreenComponent->SetWidgetClass(TreatmentScreenWidgetClass);
		ScreenWidget = Cast<UEMRTreatmentScreenWidget>(TreatmentScreenComponent->GetWidget());
	}

	if (ScreenWidget)
	{
		ScreenWidget->BindToPatient(PatientUIController);
	}
}


void AEMRTreatmentBed::OnRep_CurrentPatient()
{
	if (CurrentPatient)
	{
		if (!PatientUIController)
		{
			PatientUIController = NewObject<UEMRPatientUIController>(this);
		}

		PatientUIController->BindToPatient(CurrentPatient);
		PatientUIController->StartMonitoring();

		UpdateScreenDisplay();

		UE_LOG(LogTemp, Log, TEXT("[TreatmentBed] CLIENT: Patient replicated, updating screen"));
	}
}
