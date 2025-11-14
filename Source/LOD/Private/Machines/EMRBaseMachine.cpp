// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRBaseMachine.h"

#include "AI/EMRAIController.h"
#include "AI/EMRPatient.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/SphereComponent.h"
#include "Framework/EMRExamQueueSubsystem.h"
#include "LOD/EMRCollisionChannels.h"
#include "Net/UnrealNetwork.h"


AEMRBaseMachine::AEMRBaseMachine()
{
	PrimaryActorTick.bCanEverTick = true;

	MachineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MachineMesh"));
	SetRootComponent(MachineMesh);
	MachineMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MachineMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	MachineMesh->SetCollisionResponseToChannel(ECC_Interactable, ECR_Block);
	
	DetectionRadius = CreateDefaultSubobject<USphereComponent>(TEXT("DetectionRadius"));
	DetectionRadius->SetupAttachment(GetRootComponent());
	DetectionRadius->SetSphereRadius(1000.0f);
	DetectionRadius->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DetectionRadius->SetCollisionResponseToAllChannels(ECR_Ignore);
	DetectionRadius->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	PatientWaitPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("PatientWaitPoint"));
	PatientWaitPoint->SetupAttachment(GetRootComponent());
	PatientWaitPoint->SetArrowColor(FLinearColor::Green);
	PatientWaitPoint->bIsScreenSizeScaled = true;
}


void AEMRBaseMachine::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AEMRBaseMachine, bOccupied);
	DOREPLIFETIME(AEMRBaseMachine, CurrentPatient);
}


void AEMRBaseMachine::BeginPlay()
{
	Super::BeginPlay();

	if (!MachineTypeTag.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Machine] %s has no MachineTypeTag set!"), *GetName());
		return;
	}

	UEMRExamQueueSubsystem* QueueSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UEMRExamQueueSubsystem>();
	if (QueueSubsystem)
	{
		QueueSubsystem->OnPatientAddedToExamQueue.AddDynamic(this, &AEMRBaseMachine::OnPatientAddedToQueue);
		TryAssignNextPatient();
	}
}


FGameplayEventData AEMRBaseMachine::GetInteractionEventData_Implementation(AActor* InterActor) const
{
	FGameplayEventData EventData;
	EventData.EventTag = MachineTypeTag;
	EventData.Instigator = InterActor;
	EventData.Target = Cast<AActor>(FindNearestPatient());
	EventData.OptionalObject = this;
	
	return EventData;
}


FVector AEMRBaseMachine::GetPatientWaitPointLocation() const
{
	return PatientWaitPoint->GetComponentLocation();
}


FRotator AEMRBaseMachine::GetPatientWaitPointRotation() const
{
	return PatientWaitPoint->GetComponentRotation();
}


void AEMRBaseMachine::OnPatientAddedToQueue(FGameplayTag ExamTag)
{
	UE_LOG(LogTemp, Warning, TEXT("[Machine %s] OnPatientAddedToQueue called with tag %s on %s"), 
	*GetName(), 
	*ExamTag.ToString(),
	HasAuthority() ? TEXT("SERVER") : TEXT("CLIENT"));
	
	if (!ExamTag.MatchesTag(MachineTypeTag))
	{
		UE_LOG(LogTemp, Log, TEXT("[Machine %s] Exam type mismatch (expected %s, got %s)"), 
			*GetName(), *MachineTypeTag.ToString(), *ExamTag.ToString());
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[Machine %s] Exam type matches! Calling TryAssignNextPatient"), 
	 *GetName());
	
	if (!bOccupied)
	{
		TryAssignNextPatient();
	}
}


void AEMRBaseMachine::TryAssignNextPatient()
{
	if (bOccupied)
	{
		return;
	}

	UEMRExamQueueSubsystem* QueueSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UEMRExamQueueSubsystem>();
	if (!QueueSubsystem)
	{
		return;
	}

	AEMRPatient* NextPatientInQueue = QueueSubsystem->GetNextPatientFromExamQueue(MachineTypeTag);
	if (NextPatientInQueue)
	{
		AssignPatient(NextPatientInQueue);
	}
}


void AEMRBaseMachine::AssignPatient(AEMRPatient* NextPatientInQueue)
{
	if (!NextPatientInQueue)
	{
		return;
	}

	CurrentPatient = NextPatientInQueue;
	bOccupied = true;
	
	AEMRAIController* AIController = Cast<AEMRAIController>(NextPatientInQueue->GetController());
	if (AIController)
	{
		UBlackboardComponent* BB = AIController->GetBlackboardComponent();
		if (BB)
		{
			BB->SetValueAsObject("CurrentMachine", this);
			BB->SetValueAsVector("PatientWaitPointLocation", GetPatientWaitPointLocation());
			BB->SetValueAsRotator("PatientWaitPointRotation", GetPatientWaitPointRotation());
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[Machine] %s assigned patient %s"),*GetName(), *NextPatientInQueue->GetName());
}


void AEMRBaseMachine::ReleasePatient()
{
	if (CurrentPatient)
	{
		AEMRAIController* AIController = Cast<AEMRAIController>(CurrentPatient->GetController());
		if (AIController)
		{
			UBlackboardComponent* BB = AIController->GetBlackboardComponent();
			if (BB)
			{
				BB->ClearValue("CurrentMachine");
			}
		}
	}

	CurrentPatient = nullptr;
	bOccupied = false;

	UE_LOG(LogTemp, Log, TEXT("[Machine] %s released, checking for next patient"), *GetName());
	TryAssignNextPatient();
}


AEMRPatient* AEMRBaseMachine::FindNearestPatient() const
{
	TArray<AActor*> OverlappingActors;
	DetectionRadius->GetOverlappingActors(OverlappingActors, AEMRPatient::StaticClass());

	if (OverlappingActors.IsEmpty())
	{
		return nullptr;
	}


	return Cast<AEMRPatient>(OverlappingActors[0]);
}


