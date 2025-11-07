
#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "GAS/Abilities/EMRGameplayTypes.h"
#include "EMRBTTask_SendInputToASC.generated.h"

UCLASS()
class UEMRBTTask_SendInputToASC : public UBTTaskNode
{
	GENERATED_BODY()

public:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:
	UPROPERTY(EditAnywhere, Category = "EMR|Ability")
	EAbilityInputID InputID;
};
