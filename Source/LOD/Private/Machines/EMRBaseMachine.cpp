// Fill out your copyright notice in the Description page of Project Settings.


#include "EMRBaseMachine.h"

#include "AI/EMRPatient.h"
#include "Components/SphereComponent.h"
#include "LOD/EMRCollisionChannels.h"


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


