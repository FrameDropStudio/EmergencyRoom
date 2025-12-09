#pragma once

#include "BehaviorTree/BTTaskNode.h"
#include "EMRBTTask_SnapToTarget.generated.h"

/**
 * Snaps the controlled patient to the desired navigation target once MoveTo succeeds
 * and clears navigation-related Blackboard entries so the AI waits for the next intent.
 */
UCLASS()
class LOD_API UEMRBTTask_SnapToTarget : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UEMRBTTask_SnapToTarget();

    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
    /** Blackboard entry holding the navigation target actor (e.g., waiting seat or machine). */
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector TargetActorKey;

    /** Blackboard entry holding the target location provided by the navigation intent. */
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector TargetLocationKey;

    /** Blackboard entry holding the rotation the patient should adopt at the destination. */
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector TargetRotationKey;
};
