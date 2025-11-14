
#include "EMRTreatmentBed.h"

#include "Framework/EMRTreatmentSubsystem.h"
#include "AI/EMRPatient.h"
#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"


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
