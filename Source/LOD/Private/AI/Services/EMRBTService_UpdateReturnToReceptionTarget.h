#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_BlackboardBase.h"
#include "EMRBTService_UpdateReturnToReceptionTarget.generated.h"

class AEMRBaseMachine;
class AEMRPatient;
class UBlackboardComponent;

/**
 * Routes patients back to reception when they carry the ReturnToReception gameplay tag.
 */
UCLASS()
class LOD_API UEMRBTService_UpdateReturnToReceptionTarget : public UBTService_BlackboardBase
{
        GENERATED_BODY()

public:
        UEMRBTService_UpdateReturnToReceptionTarget();

protected:
        virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

        /** Clear the blackboard key if the patient no longer has the return-to-reception tag. */
        UPROPERTY(EditAnywhere, Category = "EMR")
        bool bClearKeyWhenTagMissing = true;

private:
        AEMRBaseMachine* FindClosestReceptionMachine(const AActor* OriginActor) const;
        void UpdateBlackboardWithMachine(UBlackboardComponent* BlackboardComp, AEMRBaseMachine* Machine) const;
};

