
#include "AI/EMRAIController.h"

#include "BehaviorTree/BlackboardComponent.h"


AEMRAIController::AEMRAIController()
{
}


void AEMRAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	GetPawnBlackboardComponent();
}


void AEMRAIController::BeginPlay()
{
	Super::BeginPlay();
}


void AEMRAIController::GetPawnBlackboardComponent()
{
	if (!BehaviorTree)
	{
		return;
	}
	RunBehaviorTree(BehaviorTree);
	
	if (!GetBlackboardComponent())
	{
		return;
	}
	BlackboardComponent = GetBlackboardComponent();	
}