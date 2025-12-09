#include "Behavior/Tasks/EMRBTTask_SnapToTarget.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Characters/Patient/EMRAIController.h"
#include "GameFramework/Actor.h"

UEMRBTTask_SnapToTarget::UEMRBTTask_SnapToTarget()
{
    NodeName = TEXT("Snap To Target");

    TargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UEMRBTTask_SnapToTarget, TargetActorKey), AActor::StaticClass());
    TargetLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UEMRBTTask_SnapToTarget, TargetLocationKey));
    TargetRotationKey.AddRotatorFilter(this, GET_MEMBER_NAME_CHECKED(UEMRBTTask_SnapToTarget, TargetRotationKey));

    TargetActorKey.SelectedKeyName = TEXT("Target");
    TargetLocationKey.SelectedKeyName = TEXT("PatientWaitPointLocation");
    TargetRotationKey.SelectedKeyName = TEXT("PatientWaitPointRotation");
}

EBTNodeResult::Type UEMRBTTask_SnapToTarget::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    Super::ExecuteTask(OwnerComp, NodeMemory);

    UBlackboardComponent* BlackboardComponent = OwnerComp.GetBlackboardComponent();
    AAIController* AIController = OwnerComp.GetAIOwner();

    if (!BlackboardComponent || !AIController)
    {
        return EBTNodeResult::Failed;
    }

    APawn* ControlledPawn = AIController->GetPawn();
    if (!ControlledPawn)
    {
        return EBTNodeResult::Failed;
    }

    const AActor* TargetActor = Cast<AActor>(BlackboardComponent->GetValueAsObject(TargetActorKey.SelectedKeyName));
    FVector TargetLocation = BlackboardComponent->GetValueAsVector(TargetLocationKey.SelectedKeyName);
    FRotator TargetRotation = BlackboardComponent->GetValueAsRotator(TargetRotationKey.SelectedKeyName);

    if (TargetLocation.IsNearlyZero() && TargetActor)
    {
        TargetLocation = TargetActor->GetActorLocation();
    }

    if (TargetRotation.IsNearlyZero() && TargetActor)
    {
        TargetRotation = TargetActor->GetActorRotation();
    }

    AIController->StopMovement();

    const bool bTeleported = ControlledPawn->TeleportTo(TargetLocation, TargetRotation, false, true);
    if (!bTeleported)
    {
        return EBTNodeResult::Failed;
    }

    if (AEMRAIController* EMRAI = Cast<AEMRAIController>(AIController))
    {
        EMRAI->ResetBlackboardState();
    }
    else
    {
        BlackboardComponent->ClearValue(TargetActorKey.SelectedKeyName);
        BlackboardComponent->ClearValue(TargetLocationKey.SelectedKeyName);
        BlackboardComponent->ClearValue(TargetRotationKey.SelectedKeyName);
    }

    return EBTNodeResult::Succeeded;
}
